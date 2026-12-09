# ADR-003: Server-RPC validation, per-player rate limit, and the emote example

- **Status:** Accepted
- **Date:** 2026-09-29
- **Milestone / chapter:** M1 · Vol. 1 ch. 10

## Context
Rule 1 of CLAUDE.md says the server is the only truth: every player action is a Server RPC with validation and a rate
limit. Before real actions exist (skills, items, trade), the project needs one way to write that, so that every later RPC
looks the same and gets its limit from data. The tests have to hold with a dedicated server, 3 clients, 150 ms latency
and 1–2% packet loss. Ch. 10 asks for a full example: `IA_Emote` → validated Server RPC → emote replicated to everyone,
with spam cut by the limiter.

Verified in 5.8: a `WithValidation` RPC whose `_Validate` returns false **disconnects the client**. Reliable and
unreliable traffic on the same connection is not ordered relative to each other (the emote RPC is reliable;
`ServerMove` is unreliable).

## Decision
**Guard on the controller.** `UPTServerRpcGuardComponent` (PTCore) sits on `APTPlayerController`. It runs on the server
only and isn't replicated. Every Server RPC implementation:
1. starts with `RpcGuard->CheckRateLimit(<its Net.Action.* tag>)` and returns if that fails;
2. runs its own checks (ownership, distance, state, cooldown);
3. calls `RpcGuard->Reject(Tag, Reason)` for a check that fails, then returns.

**Token bucket per player, per action tag.** `FPTTokenBucket`: it starts full, refills lazily, is clamped to `Burst`, and
ignores time going backwards. The clock is the world's **real** time, so pause and time dilation don't count.
Rules are data: `UPTNetSettings` (`DefaultGame.ini [/Script/PTCore.PTNetSettings]`) holds `DefaultRule` plus
`ActionRules` keyed by native `Net.Action.*` tags (`PTNetTags`). An action without a rule uses `DefaultRule` and logs one
warning.

**Two kinds of rejection, counted apart.**
- `RateLimited`: the player called too often. Mashing a key is **honest behavior**. It is logged at `Log` level.
- `Invalid`: the call failed validation, e.g. bad index, impossible state, target not owned. An honest client doesn't
  send these. They are logged as a `Warning`.
- **The M10 kick/ban logic must weigh these differently. Rate-limited hits alone must never lead to a kick.** Only
  `Invalid` may feed a kick or ban decision (with thresholds and a log for staff). Rate limiting just drops the extra
  calls.
- Honest races are **neither** kind: the trainer is falling, the pawn is gone between death and respawn, or the player
  died on the same frame. They are dropped with a `Verbose` log. `UPTEmoteComponent::ServerStartEmote` returns
  `EPTEmoteStartResult`, so the caller can tell `InvalidEmote` from `NotAllowedNow`.
- Log lines are throttled per action and kind: at most one per `ViolationLogInterval` (1 s). Each line carries the number
  it held back and the running totals, so spam can't flood the log.

**Drop and log, never `WithValidation`.** A rejected call is dropped. Disconnecting is a later decision (M10) that uses
the `Invalid` counter. It is never a side effect of one bad packet or one burst of lag.

**Reliable player-action RPCs.** With 1–2% loss, an unreliable RPC would sometimes lose a legitimate press. A client that
floods reliable RPCs only fills its own reliable buffer. The limiter drops the extra calls on the server.

**The emote (the worked example).**
- `IA_Emote` → `APTPlayerController::HandleEmote` → `ServerRequestEmote(uint8 Index)`, tag `Net.Action.Emote`, rule
  Burst 2 / refill 0.5 per second → `UPTEmoteComponent::ServerStartEmote` on the trainer.
- The component replicates `FPTEmoteState { Index, Sequence }` (RepNotify). Every machine plays or stops the montage from
  it. The montage is a soft reference in `UPTEmoteSet` (`DA_PT_Emotes`), loaded on first use.
- The server ends the state when the montage is over, so a client that becomes relevant later doesn't replay an old emote.
- **The start is not predicted.** The owner sees the emote one round trip after pressing (about 150 ms). The server
  decides.
- **Movement always wins, and the emote never locks movement.**
  - Pressing Emote cancels a click-to-move (the player means "stop and emote").
  - Holding move input (keys, stick, joystick) means the press is ignored on the client, and no RPC is sent.
  - Any movement input during the emote ends it. While emoting, a 0.1 s timer on the server and on the owner checks the
    CMC acceleration, which is movement input, not braking. The server then clears the state for everyone. The owner
    blends out at once, as a predicted stop.
  - The server ignores movement for `MovementCancelGrace` (0.25 s) after the start. A `ServerMove` sent while the trainer
    was still click-moving can arrive after the reliable emote RPC.
- **No client-side throttle** yet, so spam reaches the server and the limiter can be seen working. UI cooldowns come
  with the combat UI.

## Alternatives considered
| Alternative | Why not |
|---|---|
| `WithValidation` / `_Validate` for every check | False disconnects the player. That is too harsh for lag bursts or honest races, and it can't tell mashing from cheating. |
| One counter for all rejections | A player who mashes a cosmetic would look like a cheater to the future kick logic. |
| Rate limit in each RPC, hand-written | Numbers in code (rule 4), inconsistent logs, no single place to tune or audit. |
| Guard as a world subsystem keyed by controller | Works, but needs cleanup on logout. A component dies with its controller for free. |
| Game time instead of real time | Pause or slow motion would freeze or skew the buckets. |
| Multicast RPC for the emote | Lost for players who become relevant during it; no state to stop it by. A replicated state with RepNotify covers start, stop and relevancy. |
| Emote locks movement until it ends | Needs a server movement state that the client must predict, or every lock and unlock is a correction at 150 ms. It would put a CMC state machine behind a cosmetic, and in an MMO the player must never be stuck in an animation. It also breaks ADR-002's "WASD/stick always win". |
| Emote plays while walking (ignore movement) | `DefaultSlot` is full body, so the pose would slide. An upper-body slot needs an AnimBP layer, which is out of scope for a placeholder. |
| Predict the emote start on the owner | Rejected presses (rate limit, state) would show a flash of animation that then stops. 150 ms is fine for a cosmetic. |

## Consequences
- **Positive:** every future RPC follows a three-line recipe. Limits are data. Logs are uniform and throttled. The kick
  logic in M10 starts from counters that already separate honest behavior from invalid calls.
- **Negative / costs:**
  - One `Net.Action.*` tag and one ini rule per new action. A forgotten rule falls back to the permissive `DefaultRule`,
    with one warning.
  - The owner sees its emote one RTT late.
  - The emote placeholder is `MM_Attack_01`, since the mannequin has no emote animation. It has root motion (a lunge),
    so the montage plays an in-place copy, `AS_PT_Emote_Cheer_InPlace` (root motion off, root locked to the reference
    pose). **Emotes always play in place.** Montages aren't played on the dedicated server, so a root-motion emote moved
    the body only on clients, and they then snapped back. `UPTEmoteSet` data validation rejects a montage with root
    motion, and the component logs a warning when it loads one.
- **Follow-ups:**
  - M10: kick/ban policy on the `Invalid` counter (thresholds, staff log). Rate-limited hits are never enough on their
    own.
  - Stage 3: "not allowed now" also covers `State.Dead`. Cosmetics triggered by abilities go through GameplayCues.
  - Emote wheel UI: display names from a String Table; `QuickEmoteIndex` stays as the key binding.
  - A real emote animation and, if wanted, an upper-body slot so emotes can play while walking.
