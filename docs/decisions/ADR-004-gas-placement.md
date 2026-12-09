# ADR-004: Where the ability system lives, and how it replicates

- **Status:** Accepted (attribute sets and their replication amended by ADR-011, 2026-10-01)
- **Date:** 2026-09-30
- **Milestone / chapter:** M1 · Vol. 1 ch. 11 (Stage 3a)

## Context
Vol. 1 ch. 11 brings GAS in: every body that fights has an AbilitySystemComponent (ASC) and attribute sets (F7: HP, MP
with regen, evasion, accuracy, move speed). Where each ASC lives decides what survives a death, what the network costs,
and who receives what.
- A trainer dies and respawns (Stage 3b). Its level, buffs and attributes must not be lost with the pawn.
- There will be many wild creatures on screen. Their active effects don't matter to other clients; their HP bar does.
- A partner creature belongs to one trainer, and that trainer's client shows its buffs and cooldowns.
- Everything runs with a dedicated server and 3 clients at 150 ms.

GAS replication modes (5.8): **Full** replicates every active effect to everyone. **Mixed** replicates active effects
only to the owner, and tags, cues and attributes to everyone. **Minimal** replicates no active effects, only tags, cues
and attributes.

## Decision
**Trainer: the ASC lives on `APTPlayerState`, Mixed.**
- `APTPlayerState` owns the ASC and its attribute sets as default subobjects: `UPTVitalSet`, `UPTDefenseSet` and
  `UPTMovementSet` since ADR-011 (M1 had `UPTCombatSet`, now split). It implements `IAbilitySystemInterface`.
- The owner is the PlayerState, and the avatar is the current `APTTrainerCharacter`. `InitAbilityActorInfo` runs:
  - in `APTPlayerState::PostInitializeComponents` (owner = PS, avatar = the pawn if any);
  - on the server in `APTTrainerCharacter::PossessedBy`;
  - on clients in `OnRep_PlayerState`, plus once in `BeginPlay` in case the PlayerState arrived first.
  `APTCharacterBase::InitAbilitySystem` is idempotent, so repeated replication callbacks are harmless.
- When a body ends (`UnPossessed`, `EndPlay`), it clears the avatar only if the ASC still points at it. A new body may
  already have taken over.
- The PlayerState's net update frequency is **30** (the player budget), because the trainer's attributes (the health
  bar) replicate with it. The engine default for a PlayerState is much lower.
- The server initializes the attributes once per PlayerState: base values from `DA_PT_TrainerBaseStats`, then the trainer
  level layer (ADR-005).

**Creature: the ASC lives on `APTCreatureCharacter`.**
- It is **Minimal** by default (wild): clients get the attributes for health bars, plus tags and cues, and nothing else.
- It is **Mixed** when `bIsPartner`. Mixed sends the active effects to the actor's **owner connection**, so the party
  system (M4) must set the partner's owner to its trainer's player controller.
- It initializes in `BeginPlay` (game worlds only, before the first replication). The server applies the base values
  from `BaseStats` (`DA_PT_CreatureBaseStats_Test` until species data, M2).

**MoveSpeed drives movement on every machine.** `APTCharacterBase` listens to `MoveSpeed` on its ASC and writes
`MaxWalkSpeed` on the server, the owner and the simulated proxies. A MoveSpeed of 0 means "not initialized yet" and is
ignored. Rooting a body (freeze, sleep) will be a state tag, not MoveSpeed 0.

**Attribute rules** (the sets per body and their replication: **ADR-011**):
- Health stays in [0, MaxHealth] and Mana in [0, MaxMana], for both the base value and the current value. When
  MaxHealth or MaxMana changes, the server keeps the ratio (half health stays half health).
- The other attributes are never negative.
- All attributes replicate with `REPNOTIFY_Always` (the standard GAS pattern); Health, MaxHealth and MoveSpeed to
  everyone, the rest to the owner only (ADR-011).

## Alternatives considered
| Alternative | Why not |
|---|---|
| Trainer ASC on the character | Every respawn would destroy the ASC: level layer, buffs and cooldowns would have to be saved and re-applied by hand. |
| Full replication for trainers | Every client would receive every trainer's active effects. Mixed gives the owner what its UI needs and gives others only tags, cues and attributes. |
| Mixed for wild creatures | No client owns a wild creature, so it would only add overhead. Minimal is what the engine recommends for AI. |
| No ASC on the client for creatures (server only) | Health bars would need a parallel replicated health value. The attributes already replicate in Minimal. |
| Keep MaxWalkSpeed separate from GAS | Slows and speed buffs would need their own system. As an attribute they are ordinary effects in the Temporary layer. |

## Consequences
- **Positive:**
  - A trainer's state survives death.
  - Wild creatures stay cheap.
  - Partners get what their trainer's UI needs.
  - Movement speed is data.
- **Negative / costs:**
  - The PlayerState now replicates at 30 Hz.
  - A MoveSpeed change reaches the owner one round trip after the server applies it, so the owner can get one small
    position correction. Stage 3b checks this in PIE with a slow effect.
  - Because `APTCharacterBase` has an ASC, every body pays for the delegate binding.
- **Follow-ups:**
  - Stage 3b: death and respawn re-init the avatar on the new pawn; the damage, InCombat and regen effects.
  - M4: the party system sets a partner's owner and `bIsPartner`. Partner power scales with the owner's trainer level
    (creatures have no level).
  - M10: measure the PlayerState and creature bandwidth with Unreal Insights and many creatures.
