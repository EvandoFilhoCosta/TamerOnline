# ADR-017: The wild brain, zones that sleep, and the animation checkpoint

- **Status:** Accepted
- **Date:** 2026-10-02
- **Milestone / chapter:** M2 · S7 (Vol. 2 ch. 8)

## Context
- Wild creatures stood still until S7 (ADR-013). The book asks for a simple server brain with a temperament, a
  targeting rule, a leash, and spawn zones that cost nothing where no player is (ch. 8.1–8.2).
- Only an attack provokes a wild creature; selecting never does (ADR-013, the user's condition, 2026-10-01).
- A trainer whose creature is out is never a target (`combate.md` §8, `UPTHostility::CanTarget`).
- The partner's StateTree was built in C++ and works (ADR-015, plan A).
- The S5 capture had 3 rows over budget, attributed to the placeholder skeletons and their animation.

## Decision
- **The brain:** `APTWildAIController` (server only) runs `ST_PT_Wild`, built in C++ by
  `UPTPartnerStateTreeBuilder::BuildWildStateTree` (`Tools/unreal/m2s7_wild_assets.py`).
  - States **Idle → Fight → Return → Idle**, one C++ task each (`FPTStateTreeWild*Task`); each task succeeds to hand
    over. The tasks only call the controller (`AcquireTarget`, `TickFight`, `TickReturn`), every `WildThinkInterval`.
  - **Plan B:** `UPTWildBrainComponent`, a timer that calls the same three functions. It runs when
    `bWildUsesStateTree` is off or the tree fails to start.
- **Temperament** (species data): Passive reacts only when attacked; Territorial attacks within `TerritorialRadius`;
  Aggressive within `AggroRadius`.
  - **Provocation:** the `Damaged` event with an attacker (not a miss) makes that attacker the provoker. World damage
    has no attacker, so it never provokes (staff cleanup and level hazards stay neutral).
- **Choosing a target:** `PTWild::PickTarget` (pure, tested): only `CanTarget`, within the radius, height delta within
  `MaxTargetHeightDelta`; creatures before trainers, then the nearest. The candidates come from an overlap sphere on
  pawns, never a world scan.
- **Leash:** `PTWild::ShouldLeash`: farther than `LeashRadius` from home, or `LeashSeconds` without using a move on its target.
  It then walks home and restores its vitals there.
- **Moves:** wild creatures get their species' starting moves as the same server-only abilities (ADR-016) and use the
  first one that is ready, affordable and in range (`UseMoveOn`).
- **Zones that sleep:** `UPTSpawnTable` gains `WakeDistance` and `SleepDelay`. A zone with no player within
  `WakeDistance` for `SleepDelay` removes its creatures; it refills when a player comes back.
- **Calm spawns (staff and tests):** `PTSpawnCreature <Species> [Count] [Calm]`; `Calm` = 1 forces Passive.
- **Animation checkpoint:** Update Rate Optimization on creature meshes and `OnlyTickPoseWhenRendered`.
- All radii and times are **provisional** (`UPTCreatureSettings`, `DefaultGame.ini`).

## Consequences
- The battery gains 2.6 Wild; 2.5 checks that a hit calm creature fights back.
- The capture point moves outside the dev zone's aggro radius.
- Open for M4: groups that help each other, fleeing, variant chances in the spawn table.

## Alternatives considered
- **Behavior Tree:** the book and ADR-015 use StateTree; one AI system is simpler.
- **Provoking on selection:** refused by the user (ADR-013).
- **Ticking the AI every frame:** not needed at this pace; the think interval is cheaper and enough.
