# ADR-006: The combat pipeline (damage, hostility, in-combat, events, death, regen)

- **Status:** Accepted (amended 2026-10-01: the attacker is the instigator's body, see "Amendment: attack or level hazard")
- **Date:** 2026-09-30
- **Milestone / chapter:** M1 · Vol. 1 ch. 11 (Stage 3b) · Vol. 0 ch. 2 (F7, F8, F9, F11)

## Context
Chapter 11 asks for the day-one combat foundations on top of GAS (ADR-004, ADR-005):
- a damage effect with an execution: accuracy vs evasion first, then power × attack/defense × type effectiveness ×
  same-type bonus × crit × variance;
- a type chart in data that already fits all 18 types;
- F8: an "in combat" state for whoever deals or takes damage, with one query;
- F9: one hostility rule that the damage always asks;
- F11: a typed event bus;
- trainer death and respawn;
- F7: mana regen.

Every step must be the server's decision, work for 3 clients at 150 ms, keep design numbers in data, and show hits and
misses on every screen. Verified in 5.8:
- The cue manager calls `IGameplayCueInterface::HandleGameplayCue` on the target actor even when no cue notify asset
  exists.
- The ability system routes cues to the **avatar**.
- Config classes load their config when their default object is built.
- `UGameplayEffect::SetStackingType` is editor-only and not exported, and direct `StackingType` access is deprecated
  since 5.7.

## Decision
**One order, one place.**
- `UPTGE_Damage` (native, Instant) has one execution, `UPTDamageExecution`, which runs on the server:
  1. **`UPTHostility::CanDamage(attacker, victim)`, always first.** The attacker is the body behind the
     context's instigator (`PTCombat::GetAttacker`); none means a level hazard, the world (amendment below).
  2. A dead victim takes nothing.
  3. **`PTDamageMath::Resolve`**, a pure function. For a creature's attack it rolls the hit (clamp(Base × Accuracy ÷
     Evasion, Min, Max)), then computes the damage: max(MinDamage, Power × Atk ÷ Def × Scale × Effectiveness × SameType
     × Crit × Variance). An immune target takes 0.
     - **Environmental damage never rolls (amended 2026-09-30).** Only a spec tagged `Damage.Attack` (creature moves,
       from M2) is an attack. Anything else (traps, poison and burn ticks, lava, staff debug) always hits for
       max(MinDamage, Power × Effectiveness × Variance), with no attacker stats, no crit and no same-type bonus.
       `PTCombat::MakeWorldDamageSpec` builds it. See "Amendment" below.
     - The stream is seeded on the server, and every roll is logged at Verbose.
     - Physical moves use Attack/Defense; `Damage.Special` switches to SpAttack/SpDefense.
     - The move type is a `Type.*` dynamic asset tag on the spec. Power is `SetByCaller.Damage.Power`.
  4. A hit outputs the **meta attribute `IncomingDamage`**. `UPTVitalSet::PostGameplayEffectExecute` turns it into lost
     Health (clamped), then reports it. A miss or an immune hit is reported directly by the execution.
- **Consequences in one function: `PTCombat::ResolveAttack`.**
  1. InCombat on the victim and on the attacker's ability system;
  2. the GameplayCue `GameplayCue.Combat.Hit` (damage in RawMagnitude) or `.Miss`;
  3. the `Damaged` event, then `Defeated` at 0 Health.

  Neither the execution nor the attribute set knows these steps.
- **Type chart:** `DT_PT_TypeChart` with `FPTTypeMatchupRow` (AttackType, DefenseType, Multiplier).
  - One row per **non-neutral** pair; a missing pair is ×1. The format covers all 18 types, and dual types multiply.
  - The source of truth is `Tools/unreal/data/type_chart.csv`.
  - `UPTCombatDataSubsystem` (game instance) builds the lookup once.
- **Same-type bonus:** the attacker's ability system has the move's `Type.*` tag (species grant it, replicated, since M2 S2: ADR-012).
- **F8:** `UPTGE_InCombat` is native, HasDuration (`SetByCaller.Duration` = `InCombatDuration`, 10 s), with one stack
  per target and the duration refreshed on each application.
  - It grants `State.InCombat` through a `UTargetTagsGameplayEffectComponent` created in the constructor.
  - A miss counts as combat.
  - `UPTCombatLibrary::IsInCombat` / `IsDead` are the only queries. They work on any machine, with a body or a
    PlayerState.
  - The native constructor sets the deprecated `StackingType` member inside `PRAGMA_DISABLE_DEPRECATION_WARNINGS`,
    because the setter can't be linked.
- **F9:** `UPTHostility::CanDamageInfo` over `FPTHostilityInfo` (body, faction Player/Wild, side = the owning
  player's PlayerState, group id). In order:
  1. world → yes;
  2. same body → no;
  3. same side → no;
  4. same group → no;
  5. exactly one side wild → yes;
  6. wild vs wild → no;
  7. player vs player → `ArePvPEnemies`, which is no until duels, arenas and ranked exist.

  Bodies describe themselves through `APTCharacterBase::GetHostilityInfo`.
- **F11:** `UPTGameplayEventSubsystem` (world subsystem), one multicast per typed event struct.
  - `Damaged` and `Defeated` are published now.
  - `Captured`, `Evolved`, `Looted` and `QuestCompleted` are declared.
  - Publishing on a client is an `ensure`.
- **Death:** `APTGameMode` subscribes to `Defeated`. A trainer gets a **replicated loose tag `State.Dead`**
  (`TagOnly`, so it reaches the owner and everyone else), and its emote stops.
  - Every machine reacts to the tag (`APTCharacterBase`): the body stops (`DisableMovement`), and the death montage
    plays and holds, except on the dedicated server.
  - The owner cancels click-to-move and ignores move, pointer and emote input.
  - The emote returns `NotAllowedNow`.
- **Respawn = a new body.** After `RespawnDelay` (3 s):
  1. the old body is destroyed;
  2. `State.Dead` and InCombat are removed;
  3. Health and Mana are refilled;
  4. `RestartPlayerAtPlayerStart(FindRespawnPoint())`.

  The PlayerState's ability system (level, regen, buffs) survives, and the new body becomes its avatar (ADR-004).
- **F7 mana regen:** `UPTGE_ManaRegen` is native, infinite and periodic.
  - The period is `RegenTickPeriod`, read in the constructor (restart required).
  - Each tick adds Mana equal to the target's **live** ManaRegen, so level and buffs count.
  - It is applied once per ability system: on the PlayerState (so it survives death) and on creatures.
  - A tick changes the base value, which the vital set clamps to MaxMana.
- **Presentation (no tick, `FText`).**
  - `APTCharacterBase` implements `IGameplayCueInterface`. The hit and miss cues spawn `APTCombatTextActor`: local,
    `UTextRenderComponent`, facing the camera, rising on a 30 Hz timer.
  - "Miss" comes from the code String Table `PTCombat`.
  - The HP/MP bar is a screen-space `UWidgetComponent` whose widget, `UPTVitalBarWidget` (PTUI), implements
    `IPTAbilitySystemView` (PTGameplay) and follows the attribute change delegates. The widget component itself ticks
    to place itself on screen; that is the engine's.
- **Staff debug commands** (the ADR-003 pattern, gated by F17):
  - `PTDamageSelf <Power> <Type> [Special]`: world damage; it always hits for Power × type × variance.
  - `PTHeal`: never revives.
  - `PTBuff <Evasion|MoveSpeed> <Mult> <Seconds>`: native `UPTGE_Debug_Buff`, Temporary layer.
  - Each has its own `Net.Action.Debug.*` tag and rule, and bad arguments are rejected as Invalid.

## Amendment (2026-09-30): environmental damage always hits
- **Found in PIE (C13):** `PTDamageSelf 500 Normal` showed "Miss" every time. GAS captures source attributes from the
  context's **instigator** ability system (`FGameplayEffectSpec::CaptureDataFromSource`, 5.8). A world context has no
  instigator, so Accuracy was captured as 0 and the hit chance clamped to `MinHitChance` (5%). Attack was 0 too, so a
  hit dealt only `MinDamage`. The old comment ("your own stats stand in") was wrong.
- **Decision:** damage with no attacker never rolls accuracy and always hits. Only creature attacks roll accuracy vs
  evasion.
- **How an attack is recognized:** the `Damage.Attack` asset tag, added by creature moves. Neither the causer nor the
  instigator can decide it: a poison tick keeps the poisoning creature as instigator (kill credit, F10) and still
  always hits.
- **Environmental amount:** max(MinDamage, Power × Effectiveness × Variance). Power is the designer's number. The type
  chart applies, immune takes 0, and nothing else scales it. Percent-of-max-HP ticks, if wanted, come with the
  status effects (M4).
- **Test:** `PT.Gameplay.Combat.WorldDamage`: the formula (100 rolls against huge evasion all hit), then a real trainer
  (game mode, controller, PlayerState, possession): three world hits all land, and a lethal one leaves Health at 0 and
  the trainer `State.Dead`.
- **Cost:** a creature move that forgets `Damage.Attack` never misses. The move ability base class (M4) adds it, so
  individual moves can't forget it.

## Alternatives considered
| Alternative | Why not |
|---|---|
| Health modified directly by the execution | Loses the clamp and the "Health is final" moment for Defeated; a meta attribute is the standard GAS pattern. |
| Consequences (InCombat, cue, events) in the execution and the attribute set | Two copies that drift. One function, called from both places, keeps the order. |
| A full 18×18 matrix in the table | 324 rows, almost all ×1. Only non-neutral pairs is shorter, reviewable, and still covers every type. |
| InCombat as a loose tag plus a server timer | Works, but needs its own replication, expiry and remaining-time bookkeeping. A stacking duration GE gives all three. |
| Death as a GE | Death has no duration and no attributes. A replicated loose tag is simpler, and removing it is explicit at respawn. |
| Respawn by teleporting the same body | Needs every per-body state (montage, movement mode, emote, click-to-move) reset by hand. A new body starts clean, and the record lives on the PlayerState. |
| GameplayCue notify assets for hit and miss | The dedicated server never loads them either way; for two text cues, handling them on the character avoids assets that only spawn a text actor. VFX cues will be assets. |
| Hit react animation now | The mannequin's hit reacts are rifle-pose. A full-body `DefaultSlot` montage slides while walking; it needs the upper-body slot that the emote follow-up already lists. |
| HP regen now | Its rules (out of combat only? by level? at the creature center?) aren't decided. |

## Consequences
- **Positive:**
  - Every attack follows one order, and hostility is always asked.
  - Design numbers are in `UPTCombatSettings` and the type chart CSV.
  - Hits and misses are visible on every screen through GAS replication.
  - Death and respawn reuse the ability system on the PlayerState.
  - 8 new tests cover the math, the chart, hostility, InCombat expiry, the whole pipeline, the event bus and regen.
- **Negative / costs:**
  - `StackingType` is written through a deprecated member; watch for 5.9 making it private (then use a setter or a GE
    component, if one ships).
  - Floating text is a placeholder `TextRender`, spawned per hit (pool it if hordes show a cost at M9).
  - The miss path applies InCombat inside the execution. The pipeline test covers it; if it misbehaves, defer it one
    frame.
  - A type chart missing at runtime makes every matchup ×1, with one error logged.
- **Follow-ups:**
  - M2: species grant their `Type.*` tags (same-type bonus, defender types); creature fainting (`State.Fainted`)
    subscribes to `Defeated`.
  - M4: moves as abilities that build `UPTGE_Damage` specs; kill credit (F10) and loot from `Damaged`/`Defeated`;
    wild pack groups; partner side.
  - M6: `FindRespawnPoint` → the registered creature center.
  - HP regen rules. Hit react on an upper-body slot. A proper damage number widget/Niagara.
  - E1/E2: `ArePvPEnemies` for duels, free arena and ranked.

## Amendment (2026-10-01, M2 S1): attack or level hazard, decided by the source
- **Context:** a trainer whose creature is out is never hit by an attack (`combate.md` §8). A fire field cast by a
  creature and a lava floor placed in the map can both be the actor that touches the trainer, so "who attacks" can't be
  the effect causer (the field, the lava). Until now the execution used the causer, and the pipeline test relied on
  causer-less attacks to skip hostility.
- **Decision:** the attacker is the body behind the spec's **instigator** (`PTCombat::GetAttacker`: the instigator
  ability system's avatar, else the instigator actor).
  - Instigator = a creature → an attack: hostility applies, so it never reaches a covered trainer, even through a field.
  - No instigator → a level hazard (lava, campfire, fire ground placed by design, `PTDamageSelf`): the world, it hits
    anyone, a covered trainer included.
  - The `Damaged`/`Defeated` events carry the same attacker (kill credit, F10).
  - Unchanged: whether a hit **rolls** is still the `Damage.Attack` tag (§1a above).
- **Consequences:** the pipeline test now attacks a real trainer with a wild test body (hostility applies to it).
  Guard: `PT.Gameplay.Combat.HazardSource`.
