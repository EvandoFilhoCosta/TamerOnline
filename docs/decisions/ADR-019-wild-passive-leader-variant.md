# ADR-019: Wild creatures are passive; the Leader variant is the aggressive one

- **Status:** Accepted
- **Date:** 2026-10-02
- **Milestone / chapter:** M2, after S7 (the user's block 3); Vol. 2 ch. 8.2 and ch. 9

## Context
- S7 gave every species a temperament (Passive, Territorial, Aggressive) in `species.csv` (ADR-017). Criatura 006 was
  Aggressive, so the whole dev zone hunted every player who came near.
- The user (2026-10-02): normal wild creatures are peaceful and fight only when attacked. The **Leader** variant
  (`Variant.Leader`, the Variant layer of ADR-005) is aggressive when a player comes near, a little stronger, and shows
  "(Líder)" in its name. The chance or number of Leaders lives in the spawn table. This replaces the per-species
  temperament (keep the field only if it still has a use).
- The book (ch. 9) already lists the Leader: 1 per zone, bigger, a crown icon, the "Leader" title, a wider aggro range,
  a few levels above, better drops; it becomes a normal creature when captured.

## Decision
- **The variant decides the temperament** (`PTCreatureVariants::GetTemperament`): a wild Leader is Aggressive, every
  other wild creature is Passive, a partner is never either. The species field `Temperament` and the `temperament`
  CSV column are removed: nothing else used them.
- **`EPTCreatureVariant`** (`Normal`, `Leader`) on `APTCreatureCharacter`: set by the server before spawning finishes
  (`SetWildSpecies`), replicated once (`COND_InitialOnly`). Shiny, Shadow and Gigante join later.
- **The Variant layer:** `UPTGE_Layer_Variant` (F6, first after the species base) multiplies MaxHealth by
  `LeaderHealthMultiplier` (1.5) and Attack and SpAttack by `LeaderOffenseMultiplier` (1.25). The vital set keeps HP
  full as MaxHealth grows. The ASC also gets the loose tag `Variant.Leader` (replicated, tag only).
- **Look:** the body is drawn `LeaderVisualScale` (1.2) bigger, from the feet; the capsule doesn't change. The name
  with "(Líder)" comes with the nameplates (the user's block 4).
- **The spawn table:** `FPTSpawnEntry::LeaderChance` (0–1) per species and `UPTSpawnTable::MaxLeaders` per zone.
  `PTSpawn::RollLeader` rolls once per spawn on the server's logged stream, never above the cap. The dev zone: about one
  Criatura 006 in three, at most one Leader.
- **Staff:** `PTSpawnCreature <Species> [Count] [Leader]` (`Leader` = 1). The S7 `Calm` argument is gone: normal wild
  creatures are passive now.
- All numbers are provisional (`UPTCreatureSettings`, `DefaultGame.ini`).

## Consequences
- The dev zone is calm unless its Leader is up; walking near the Charizards is safe, the Leader isn't.
- The battery: 2.3 and 2.5 spawn normal (passive) creatures; 2.6 spawns a Leader and checks its tag and its MaxHealth.
- Open (M4): a Leader's group (`GroupId` in hostility), better drops, the crown icon, capture turns it normal.

## Alternatives considered
- **Keep the temperament per species and add the Leader on top:** two sources for one behavior; the user asked to
  replace it.
- **A boolean "aggressive" on the spawn entry:** loses the variant's stats, look and name; the book treats the Leader
  as a variant.
