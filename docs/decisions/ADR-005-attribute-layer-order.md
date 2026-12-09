# ADR-005: Attribute layer order (F6) with GAS modifier channels

- **Status:** Accepted (trainer base data and the scaled list amended by ADR-011, 2026-10-01)
- **Date:** 2026-09-30
- **Milestone / chapter:** M1 · Vol. 1 ch. 11 (Stage 3a) · Vol. 0 ch. 2 (F6)

## Context
Foundation F6 fixes the order in which attribute bonuses stack:

**species base → variant → trainer level → potential → enhancement → held item → form → collection bonus → temporary
effects**

Order matters. "+50 then ×2" is not "×2 then +50". A Shiny's HP bonus must be scaled by the trainer level, and a buff
must apply on top of everything. Only base, trainer level and temporary effects have data now, but the order must be
enforced from day one. If it isn't, the data written in M2–E1 bakes in the wrong numbers.

Variant comes from the design: Shiny (e.g. ×3 HP, ×1.5 damage), Leader, and the Shadow captain (a stronger mini-boss
that can't be captured). The values are data (M2/M4).

A plain GAS aggregator adds up every Add, then every Multiply, and so on, across **all** active effects. It has no idea
of layers. Verified in 5.8: GAS has **modifier evaluation channels** (up to 10). When
`bAllowGameplayModEvaluationChannels` is on, each channel computes
`((In + AddBase) × MultiplyAdditive ÷ DivideAdditive × MultiplyCompound) + AddFinal` (then Override) on the result of
the channel before it. A channel is valid only if it has an alias. The settings live in
`UGameplayAbilitiesDeveloperSettings`, ini section `[/Script/GameplayAbilities.AbilitySystemGlobals]`.

## Decision
**One GAS channel per layer, in F6 order.** The species base is the attribute's base value. Every other layer is a
channel.

| Layer (`EPTAttributeLayer`) | Channel |
|---|---|
| base (species / trainer base data) | base value |
| Variant | 0 |
| TrainerLevel | 1 |
| Potential | 2 |
| Enhancement | 3 |
| HeldItem | 4 |
| Form | 5 |
| CollectionBonus | 6 |
| Temporary (buffs, debuffs, status) | 7 |

- `DefaultGame.ini` turns channels on and names channels 0–7. Channels 8 and 9 are spare.
- `EPTAttributeLayer` (PTCore) and `PTAttributeLayers::ToChannelIndex` are the only mapping.
- **Enforcement:** every project effect derives from `UPTGameplayEffect`, which has a `Layer` property (default
  `Temporary`). The class writes the layer's channel into **every** modifier on load, on edit, on BP compile and on save.
  `IsDataValid` reports any modifier with another channel. Designers choose a layer, never a channel.
  - The write goes through reflection. `FGameplayModEvaluationChannelSettings::SetEvaluationChannel` would initialize
    the ability system globals, and native effects set their channel in a class default object constructor, which runs
    at module load.
- **Base layer:** `UPTTrainerBaseData` (`FPTTrainerBaseAttributes`) for the trainer and `UPTAttributeBaseData`
  (`FPTBaseAttributes`) for creatures until species data (M2 S2): one `EditAnywhere` field per attribute of the body
  (ADR-011). The server writes it as base values at init. Health (and a creature's Mana) then start full.
- **Trainer level layer:** `UPTGE_Layer_TrainerLevel`, a native infinite effect.
  - It has one `MultiplyAdditive` modifier per scaled attribute: the trainer's own (MaxHealth, Defense, SpDefense,
    Evasion, MoveSpeed; ADR-011). The partner's trainer-level layer comes in M2 S5.
  - Each modifier's magnitude is a SetByCaller named after the attribute.
  - The server fills the magnitudes from `CT_PT_TrainerLevel` (CurveTable; row = attribute name, x = level, linear, a
    missing row is ×1), imported from `Tools/unreal/data/trainer_level.csv`.
  - `APTPlayerState::SetTrainerLevel` replaces the active layer effect.
  - It is native, not an asset, because its modifiers follow the code-defined attribute list and need no content
    reference. Python also can't safely edit GE modifier structs on a Blueprint CDO (Stage 2 lesson).
- **Trainer level** is `APTPlayerState::TrainerLevel`: replicated to everyone, clamped to
  `UPTProgressionSettings::MaxTrainerLevel` (100). Creatures have no level.
- **Temporary layer:** any `UPTGameplayEffect` left on the default layer. Stage 3b's debug evasion buff and the mana
  regen effect use it.

**The proof.** `PT.Gameplay.GAS.LayerOrderMath` applies these effects in reverse order to Attack = 100:
- Variant +50;
- TrainerLevel ×2;
- Temporary +10.

It expects **310**. Other orders give 260 or 320. `PT.Gameplay.GAS.LayerChannels` checks the mapping, that every
channel is valid, and that the trainer level effect's modifiers are in its channel.

## Alternatives considered
| Alternative | Why not |
|---|---|
| Compute layers 1–7 outside GAS into the base value ("stat pipeline"), GAS only for temporary effects | Works and is cheap, but every permanent change (item equipped, form change) needs a recompute path. The layers can't be seen in `showdebug abilitysystem`. And a held item or form that also grants tags or cues would be split across two systems. |
| One custom `UGameplayModMagnitudeCalculation` per attribute that reads every layer | A second aggregator, written by hand, that must stay in sync with every source. It is recomputed only when captured attributes change. |
| Effect priorities / application order | GAS aggregation does not depend on the order effects are applied. Order can't express "(base + variant) × level". |
| Designers choose the channel per modifier | Easy to get wrong and invisible in review. The layer on the effect, stamped and validated, can't be wrong. |

## Consequences
- **Positive:**
  - The order is enforced by the engine and visible in the debugger.
  - Adding a layer's data later means adding effects, not code.
  - Tests pin the order.
- **Negative / costs:**
  - Only 2 spare channels.
  - Each non-empty permanent layer is an active effect on the body. A wild creature has at most its base value, a
    variant effect and temporary effects. Partners and trainers add the trainer level layer and, later, the others.
  - A periodic effect (mana regen) changes the **base** value like an instant effect, so its layer is only a label.
- **Follow-ups:**
  - M2: species base data replaces the creature test asset. Variant effects (Shiny/Leader/Shadow) get their data.
  - M4: potential, held item, partner scaling from the owner's trainer level.
  - E1: enhancement, form, collection bonus.
  - An editor validator can later list every project effect's layer for review.
- **Open: outfit bonuses** (`aparencia.md` §8, decided 2026-09-30). Some outfits grant trainer MoveSpeed and small stat
  boosts to the player's creatures. Their layer is still to decide:
  - possibly a dedicated "Outfit" layer in a spare channel (8 or 9), which would also fix its place in the F6 order
    relative to HeldItem and CollectionBonus;
  - decide before the first bonus outfit is built (M4 partner boosts or M5 entitlements).
