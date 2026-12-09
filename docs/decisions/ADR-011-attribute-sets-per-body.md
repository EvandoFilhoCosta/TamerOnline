# ADR-011: Attribute sets per body, and who receives them

- **Status:** Accepted
- **Date:** 2026-10-01
- **Milestone / chapter:** M2 · S1 (M1 follow-ups: `combate.md` §7, the C14 replication audit)

## Context
- **The trainer never attacks** (decided 2026-09-30, `combate.md` §7). Only creatures deal damage, and moves cost **the
  creature's** MP. Yet in M1 the trainer carried the full combat set: MP, MP regen, Attack, SpAttack, Speed and
  Accuracy. Nothing used them, but every system that touched attributes had to pretend they meant something.
- **Every attribute replicated to every client** (`COND_None`). The C14 audit asked which ones other clients actually
  need:
  - the health bar over every body needs Health and MaxHealth;
  - `APTCharacterBase` drives `MaxWalkSpeed` from MoveSpeed on every machine, simulated proxies included (ADR-004).

  Nothing on a client reads another body's Defense, Evasion, Attack or MP: the damage execution runs on the server.
- **The engine facts we rely on:**
  - the ASC registers the attribute sets it finds among its owner's default subobjects, so each body can have its own
    list;
  - `HasAttributeSetForAttribute` tells a body without a set apart;
  - an attribute set is a subobject of its owner actor, so `COND_OwnerOnly` sends it to the owner's connection:
    - for the trainer, the PlayerState's player;
    - for a partner, its trainer's controller (ADR-004);
    - for a wild creature, nobody.

## Decision
**Five attribute sets; each body gets only the ones it uses.**

| Set | Attributes | Trainer (`APTPlayerState`) | Creature |
|---|---|---|---|
| `UPTVitalSet` | Health, MaxHealth, IncomingDamage (server-only meta) | ✔ | ✔ |
| `UPTManaSet` | Mana, MaxMana, ManaRegen | — | ✔ |
| `UPTDefenseSet` | Defense, SpDefense, Evasion | ✔ | ✔ |
| `UPTOffenseSet` | Attack, SpAttack, Speed, Accuracy | — | ✔ |
| `UPTMovementSet` | MoveSpeed | ✔ | ✔ |

- `UPTDefenseSet` and `UPTOffenseSet` replace M1's `UPTCombatSet`.
- **Clamping:** Health stays in [0, MaxHealth] and Mana in [0, MaxMana]. When a maximum changes, the current value keeps
  its ratio (`UPTAttributeSetBase::KeepRatio`). Nothing is negative.
- **Damage:** the execution captures offense from the attacker and defense from the victim. An attacker with no offense
  set (the world) captures 0, as before (ADR-006 §1a: world damage always hits).
- **Mana regen** (`PTCombat::ApplyPassiveEffects`) and the heal's Mana refill (`PTCombat::RestoreVitals`) apply only to a
  body with a mana set.
- **Base data:**
  - the trainer has its own `UPTTrainerBaseData` / `FPTTrainerBaseAttributes`: MaxHealth, Defense, SpDefense, Evasion,
    MoveSpeed (`DA_PT_TrainerBaseStats`, same path);
  - creatures keep `UPTAttributeBaseData` until species data replaces it (M2 S2).
- **The trainer level layer** (ADR-005) scales only the trainer's attributes. The curve's MaxMana/Attack/SpAttack rows
  wait for the partner's trainer-level layer (M2 S5).

**Replication: owner only, except what everyone sees.**

| Attribute | Condition | Why |
|---|---|---|
| Health, MaxHealth | `COND_None` | the health bar over every body |
| MoveSpeed | `COND_None` | drives `MaxWalkSpeed` on simulated proxies (ADR-004) |
| everything else | `COND_OwnerOnly` | only the owner's UI reads it; combat math runs on the server |

All attributes keep `REPNOTIFY_Always`. The HP/MP bar shows MP only when it reaches the machine, so on another player's
creature only the health bar shows.

## Alternatives considered
| Alternative | Why not |
|---|---|
| Keep one set and zero the trainer's offense and MP | The trainer would still regen MP, the HUD would show a dead MP bar, and every new system would have to know which zeros are meaningful. |
| Separate trainer and creature set classes (`UPTTrainerSet`, `UPTCreatureSet`) | Health, Defense and MoveSpeed would exist twice: the damage execution, the vital bar and the effects would need two attribute names for one idea. |
| Keep `COND_None` for everything | It sends bytes nobody reads. It would also show every wild creature's stats to every client, which an inspect screen should ask the server for instead. |
| Owner-only Health as well | The health bars over other players and creatures need it. |

## Consequences
- **Positive:**
  - The data says what the design says: trainers defend, creatures fight.
  - Fewer bytes per body; other clients learn only HP and speed.
- **Negative / costs:**
  - **A future inspect screen** (another player's creature "sheet", PvP in E1) needs a server request; it can't read
    replicated attributes.
  - Tests and tools that built an ASC with "the" combat set now pick the sets for the body they mean
    (`FPTTestWorld::SpawnAbilityActor` = a creature, `SpawnTrainerAbilityActor` = a trainer).
- **Follow-ups:**
  - **M2 S5:** the partner's trainer-level layer, and whether the trainer and the partner need separate curve rows.
  - **M2 S6:** the move bar reads the partner's MP through owner-only replication.
- **Guards:**
  - `PT.Gameplay.GAS.TrainerDefensiveSet`: the sets per body;
  - `PT.Gameplay.GAS.AttributeReplication`: the condition per attribute;
  - battery step 1.6: other clients see bot 1's MaxHealth but not its Defense, and the trainer has no MP.
