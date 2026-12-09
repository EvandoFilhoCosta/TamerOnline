# Emotes

Cosmetic animations (dances, waves...). They never affect gameplay. Decided 2026-09-30; the system itself exists since
Stage 2 (`rede.md`, ADR-003).

## 1. Rules
- **Trainers and creatures:** one system for both. `UPTEmoteComponent` and a data asset `UPTEmoteSet` (one set per
  body kind) work on any `ACharacter`: the trainer (`DA_PT_Emotes`) and, since M2 S8, every creature
  (`DA_PT_Emotes_Creature`).
- **Always in place:** montages are in-place copies (root motion off, root locked). `UPTEmoteSet::IsDataValid` and
  `PTAnimation::WarnIfRootMotion` report any root motion. Any movement ends the emote (a partner that starts to
  follow its trainer stops emoting).
- **The server decides:** `Net.Action.Emote` is validated and rate limited, and a replicated `EmoteState` plays the
  emote on every screen. Emotes are refused while falling or dead.
- **Text:** emote names are `FText` from the PTUI String Table, `Emote.<Id>`.

## 2. The emote wheel (M2 S8, 2026-10-03)
- **Opened by holding** the emote button (`EmoteWheelHoldSeconds`, 0.25 s): **T on keyboard, R1 on gamepad, the
  "Emote" button on touch**. A **tap** still plays the quick emote (`QuickEmoteIndex`), now on release. `IA_Emote` has
  no Hold trigger: the controller times the hold itself, because it needs the release in both cases.
- **Two pages:** the trainer's emotes and the active creature's. The center button switches page; so does
  `IA_SwitchTarget` while the wheel is open (Tab, the gamepad and touch "switch" control). No creature out: the creature
  page is empty and says so.
- **Picking,** on every device (the wheel is `UPTEmoteWheelWidget`, built in code; the controller owns the open state):
  - **mouse:** point towards an entry and release T (the direction from the screen center counts, not the exact
    button), or click it;
  - **gamepad:** push the move stick towards it and release R1. While R1 is held with the wheel open the stick points,
    it doesn't walk;
  - **touch:** tap the entry.
  - Released with nothing pointed at, the wheel **stays open**: pick with a click or a tap, press the emote button
    again to confirm or close, or just walk (walking closes it).
- **The request:** `ServerRequestEmote(Index, Body)` with `EPTEmoteBody` (Trainer / Creature) under the same
  `Net.Action.Emote` rule. For a creature the server uses the player's own active partner; none out is an honest
  race, dropped quietly.
- **Creature emotes are clip emotes:** the set has an id and a duration per emote and no montage. The clip is the
  creature's own, found by id in its archetype (`UPTCreatureArchetype::Emotes`, or the local placeholder set), and the
  anim instance plays it once over the idle or the battle idle. The server loads no visuals: it only keeps the time
  (`ClipSeconds`). A body without that clip (a machine without the placeholders) just stands.
  - The set today: Wave, Happy, Sit, Hop, TailWag, Shake (`Tools/unreal/m2s8_emote_assets.py`). The index travels in
    the RPC: only add at the end.
- **The trainer has one emote** (Cheer) until there are more animations; the wheel shows what the set has (up to 8).
- Guards: `PT.UI.EmoteWheel.IndexFromDirection`, battery step 2.4 (the partner plays a commanded emote), steps 1.4
  (the tap, the rate limit, movement cancels).
