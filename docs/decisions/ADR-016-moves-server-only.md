# ADR-016: Moves are server-only GAS abilities, commanded through the partner

- **Status:** Accepted
- **Date:** 2026-10-02
- **Milestone / chapter:** M2 · S6 (Vol. 2 ch. 7; M2 decision 4)

## Context
- Skills 1–6 command the active creature's moves; the trainer never attacks (`combate.md` §7).
- The book builds moves as GAS abilities from a few templates ("moldes"), with costs, cooldowns and cues, and no
  replicated projectiles (ch. 3.4).
- M2 decision 4 (2026-10-01): moves run on the server only. Client-side GAS prediction is out until bosses or the
  direct-control idea need it.
- The server is the only truth (rule 1). Damage only through `UPTGE_Damage`, `CanDamage` and `ResolveAttack` (ADR-006).

## Decision
- **The request:** `Net.Action.UseMove(Slot)` → `APTPlayerController::ServerUseMove`.
  - The rate limit comes first, then `PTMoves::CheckUse`, which requires:
    - a living partner and a move in that slot;
    - a living selected target (ADR-013) that the partner may hurt (`UPTHostility::CanDamage`);
    - the MP;
    - the slot not cooling down.
  - A refusal is Rejected with the reason.
- **The partner carries it out:** `APTPartnerAIController::CommandMove` walks it into range (MoveTo) if needed, then
  triggers the ability; the follow waits meanwhile.
- **The abilities:** `UPTGA_Move` (server only, instanced per actor) with two templates:
  - `UPTGA_MoveMelee`: the hit lands `MeleeImpactDelay` into the clip;
  - `UPTGA_MoveProjectile`: the hit lands after distance / `ProjectileSpeed`;
  - a move's `AbilityTemplate` wins; otherwise the range decides (≤ `MeleeRangeMax` is melee).
- **Granting:** on release, one spec per equipped slot. The move data is the spec's source object and the slot is its
  InputID.
- **Cost and cooldown:**
  - cost: `UPTGE_MoveCost`, instant Mana minus the move's `ManaCost`;
  - cooldown: `UPTGE_MoveCooldown`, `SetByCaller` duration plus a dynamic granted tag `Cooldown.Move.Slot<N>`. One
    effect class covers the 6 slots, and no tag per move id needs registering.
- **Damage:** `PTCombat::MakeAttackSpec`. The partner is the instigator and causer; the spec is tagged `Damage.Attack`
  (it rolls accuracy vs evasion), with the type and `Damage.Special`.
- **What clients see:**
  - `GameplayCue.Move.Use` plays the move's clip;
  - `GameplayCue.Move.Projectile` draws a local cosmetic ball (`APTMoveProjectileFx`, `BP_PT_MoveProjectile`);
  - the HP change, through the replicated attributes and the hit cue.
  - Nothing travels on the network but the request, the attributes, the tags and the cues.
- **The move bar** (`UPTMoveBarWidget`) reads the owner's partner from replication (abilities, Mana, cooldown tags,
  through Mixed replication). It only displays; the server decides.

## Alternatives considered
| Alternative | Why not |
|---|---|
| Client-predicted abilities (LocalPredicted) | M2 decision 4: the responsiveness gain doesn't pay for the rollback complexity yet. Revisit for bosses and direct control. |
| A replicated projectile actor | The book's biggest bandwidth saving (ch. 3.4): the server keeps the hit on its own clock; clients draw a cosmetic ball. |
| Cooldown tags per move id (`Cooldown.Move.<Id>`) | Every move would need a registered tag; a slot holds one move, so per-slot tags are enough. |
| Moves activated by the trainer's ASC | The creature attacks, not the trainer (combate.md §7); its attributes, cooldowns and cues belong on its own ASC. |

## Consequences
- **Positive:**
  - one path from key to damage, all server-checked, all through ADR-006;
  - new moves are data (`moves.csv`), unless they need a new template.
- **Negative / costs:**
  - The owner sees a move start one round trip after pressing; acceptable at 150 ms (Vol. 2 decision).
  - Melee approach uses the engine's MoveTo toward the target, not the follow's sparse repath.
- **Follow-ups:**
  - S7: wild creatures fight back with the same abilities.
  - The cone, area and beam templates.
  - Status effects.
  - The Niagara VFX library replaces the placeholder ball.
  - Button icons come with the options chapter.
