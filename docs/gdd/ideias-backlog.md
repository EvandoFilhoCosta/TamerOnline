# Design ideas backlog (ideias)

Design ideas recorded on 2026-10-01. **None of this is M2 scope.** Each entry has the milestone it would belong to, the
foundations and docs it touches, and its open questions. When an idea is picked up, it moves into its own GDD page (or
an existing one) and leaves this list.

**Principle for every entry: power comes only from gameplay.** Gear, sets and bonuses that change combat numbers are
earned by playing. Anything sold for real money gives no power: at most a light non-power bonus such as trainer
MoveSpeed (#10), never stats for creatures or combat. Eggs, Essences and enhancement items are never sold (Vol. 0;
Vol. 2 ch. 15). Paid content ships disabled behind entitlements (F16).

**Legal note:** charging money with criaturas IP is the project's biggest risk. Any paid model (#10, premium toys in #7,
paid outfits in #1) requires original creature designs first.

| # | Idea | Milestone | Status |
|---|---|---|---|
| 1 | Trainer gear with small buffs | M3 (items), M5 (entitlements) | idea |
| 2 | Move pools that grow with evolution, skill points | M4 | idea |
| 3 | Dungeon gear sets | M7 at the earliest, likely E1 | idea |
| 4 | Area attacks never hit a covered trainer | M4 (rule), M9 (bosses) | decided 2026-10-01 |
| 5 | Souls-like bosses, one Criatura 006 boss first | M9 | idea |
| 6 | Idle animations (idle breaks) | M2 (slot only), content later | creature slot built in M2 S2 |
| 7 | Creature care: food, play, toys | E1 or later | idea |
| 8 | Trainer level gates species and scales creatures | M4 (M2 S5 hook) | already designed |
| 9 | Direct-control mode (play as the creature) | prototype after the M2 S7 demo point | exploratory |
| 10 | Monetization: light outfit bonuses, subscriber dungeons | after original creature designs | open, for playtesters |

---

## 1. Trainer gear with small buffs
**What:** accessories (ring, earring...) and outfits that give the trainer small bonuses while worn:
- trainer MoveSpeed;
- trainer XP gain;
- small boosts to the player's creatures.

**Principle:** only gear obtained through gameplay gives stats (XP gain and creature boosts included). A paid outfit
gives at most a light non-power bonus such as trainer MoveSpeed (#10).

**Belongs to:** M3 (the single item model, F3, with binding) for the gear itself; M5 (entitlements, F16) for paid cosmetics.
It extends the outfit bonuses already decided in `aparencia.md` §8.

**Touches:** F3, F6 (which attribute layer; ADR-005 open item), F16, `aparencia.md` §8.

**Open:**
- New accessory slots (Ring, Earring, Necklace?) on top of Hat/Accessory, and whether they have a visible mesh.
- Which F6 layer the bonuses use: the "equipped item" layer, or a dedicated "Outfit" layer (ADR-005 open item).
- Caps and stacking: is there a total cap on trainer MoveSpeed and creature boosts from gear?
- "XP": creatures have no level or XP (their power comes from the trainer), so this means trainer XP. Confirm.
- An outfit that exists both as a gameplay reward (with stats) and as a paid cosmetic: two items, or one look with a
  stat-less paid version?
- Binding of stat gear (tradable, character, account).

## 2. Move pools that grow with evolution, and skill points
**Status (2026-10-06): decided and built.** See `docs/gdd/golpes.md` and ADR-024; the open questions below are answered
there (points from the trainer's level and quests, kept on the creature; five upgrades; a choice at the third and the
fifth; a paid refund out of combat; upgrades travel with the creature).

**What:**
- Each species has a move pool. Evolving adds the new species' moves and **keeps the earlier ones**.
- A creature still equips **6** moves (F5 `EquippedMoves[6]`).
- **Skill points** upgrade individual moves. There are **no unique per-species skill trees**: one generic upgrade rule
  for every move.

**Belongs to:** M4 (Vol. 2 ch. 12: party, evolution, moves).

**Touches:** F5 (the record), `UPTMoveData`, the trainer-level lock (§8), evolution (same instance, new species id).

**Open:**
- **The F5 record (decided in M2 S2, ADR-012):** `FPTCreatureInstance::MoveProgress` (move id + upgrade level) is
  reserved and empty until the system exists.
- Where skill points come from (trainer level-ups, per creature, items) and whether they belong to the creature or the
  trainer.
- Refunds: can points be reset, and at what cost?
- What an upgrade changes (power, MP cost, cooldown, status chance) and the cap per move.
- Do upgrades travel with the creature in a trade? (Probably yes: they are part of the instance.)
- An evolution that changes a move into a stronger version: does the upgrade carry over?

## 3. Dungeon gear sets (Genshin-like)
**What:** gear that drops in dungeons and comes in sets:
- **set bonuses** for wearing 2 or 4 pieces of one set;
- **elemental sets** (boosting one type);
- **rarity tiers**;
- **substats** rolled per piece.

**Belongs to:** M7 at the earliest (the first dungeon), likely E1 (dungeons at scale).

**Touches:** F3 (items, binding), F6 (layer order), F15 (every roll on the server, logged), M4 drop tables.

**Open:**
- **Who wears it:** the trainer, the creatures, or both? A creature has one `HeldItemId` today (F5).
- **Daily dungeon energy** (a stamina that limits runs per day): yes or no, and how it meets F14 resets.
- Upgrading pieces (with what), and whether substats can be rerolled.
- How far sets push power, compared with potential and enhancement (Vol. 2 ch. 15), so PvP stays readable.
- Binding of set pieces and whether they can be traded.

## 4. Area attacks never hit a covered trainer (decided 2026-10-01)
**Decision:** an area attack **never hits a trainer whose creature is out**. A trainer is hit only with no creature in
the field: its creature fainted (none left to release), or the release timing failed (it was caught between creatures).
This **replaces** the earlier idea that boss and dungeon areas could hit a covered trainer.

So the danger for the trainer is the gap between creatures: swapping at the wrong moment, or running out of conscious
creatures. Direct dodging belongs to the direct-control mode (#9), not to the trainer.

**Belongs to:** M4 for the rule (it answers the open question in `combate.md` §8); M9 for the bosses.

**Touches:** F9 (`UPTHostility`: `CanDamage` and `CanTarget` both treat a covered trainer as untouchable by attackers),
ADR-006, the swap rules (`equipe.md` §2).

**Open:**
- World damage with no attacker (traps, lava, a GM) still hits a covered trainer today (`combate.md` §1a). Keep it, or
  shield the trainer from that too?
- The release gap: how long a trainer is exposed between recall and release, and whether it is the same everywhere.
- What a creature that is being recalled counts as (still `combate.md` §8).
- What the trainer's death costs in a dungeon or boss fight.

## 5. Souls-like bosses
**What:** bosses with phases, telegraphed area attacks, flying sections and roars. **Make one excellent boss vertical
slice first (Criatura 006)** before building more.

**Belongs to:** M9 (mini-bosses, Gigante, Shadow Captain).

**Touches:** #4 (areas hit creatures, never a covered trainer), #9 (dodging in direct control), the variant data
(Vol. 2 ch. 9), the area templates and ground markers, custom movement modes (fly).

**Open:**
- Phases as data (HP thresholds, move sets per phase), not a class per boss.
- Flying: a custom movement mode on the CharacterMovementComponent, and how the top-down camera frames it.
- What a roar does (a stagger? an interrupt?) and how the server times it against telegraphs (server clock).
- Scaling with the number of players and kill credit (F10).
- The Criatura 006 model: placeholder vs our own art, and its budget (Gigante: always LOD0).
- Server-only move activation (ADR for M2 S6) is revisited for bosses: telegraphs must line up on every client.

## 6. Idle animations (idle breaks)
**What:** trainers and creatures play idle variations after standing still for a while (stretch, look around, a
per-species idle).

**Belongs to:** M2 S2 adds the **"idle break" animation slot** to the archetype (decided 2026-10-01).
- **Built:** `UPTCreatureArchetype::IdleBreaks` (`criaturas.md` §8).
- **The trainer's equivalent** belongs to its body entry in the appearance catalog, once the real trainer has idle
  clips.
- **Content comes later:** trainer idles with the real trainer (before M10), per-species idles with each creature's art.

**Touches:** the archetype animation slots, the emote system (`emotes.md`), `PTAnimation::WarnIfRootMotion`.

**Open:**
- Local and cosmetic (each client picks its own) or replicated so everyone sees the same one? Local costs no bandwidth.
- Timing: how long before the first break, and the random spread.
- Per species, or per archetype with per-species overrides?
- An idle break never interrupts an emote, and movement cancels it.

## 7. Creature care: food, play and toys
**What:** creatures have food and play needs. Toys exist (free and premium). Caring is rewarded with **bonuses**,
never punished with heavy penalties.

**Belongs to:** E1 or later. It fits with housing (M8) and the creature center (M6).

**Touches:** F5 (the record: care values), F14 (time and resets), F16 (premium toys), F3 (toys and food as items).

**Open:**
- **Premium toys and the stats principle:** if caring gives a gameplay bonus, a paid toy must not give more of it than
  a free one. Premium toys are cosmetic variants (look, animation), with the same effect as a free toy.
- What the bonus is (small, temporary? a friendship value?) and which F6 layer it uses.
- Does a need decay while offline, and how far (never below a neutral floor, so nothing is lost by not playing)?
- Where it happens (the house, the creature center, anywhere) and the UI.

## 8. Trainer level gates species and scales creatures (already designed)
**What:** the trainer's level sets which species they can use (a minimum trainer level per species, Vol. 2 ch. 4) and
scales their creatures' power (creatures have no level).

**Belongs to:** M4 (the level gate on release and on moves; Vol. 2 ch. 6 and 12). The scaling hook goes live in M2 S5
(the partner's trainer-level layer, F6).

**Touches:** `combate.md` §7, ADR-005, `Tools/unreal/data/trainer_level.csv`, the species data (M2 S2).

**Open:**
- A traded or gifted creature above the trainer's level: can't be released, or released but weaker?
- Moves above the trainer level show a lock (Vol. 2 ch. 7): confirm the same rule for species.

## 9. Direct-control mode: play as the creature (exploratory)
**What:** in specific places (e.g. dungeons) the player controls **the creature itself** instead of commanding it:
- the creature moves with the stick/WASD and has a **dodge**;
- the trainer is hidden while the mode is on;
- swapping creatures works **Genshin-style** (instant swap to another team member, on its own cooldown).

**Belongs to:** prototype only **after the M2 S7 demo point**; a real milestone only if the prototype is fun.

**Touches:**
- **Its own camera and input scheme:** a separate mapping context on every device (ADR-002 rule: KBM, gamepad and
  touch, including the dodge), and its own camera framing.
- **Client prediction:** a creature the player steers needs predicted movement and predicted move activation. This
  **revisits decision 4 of M2** (server-only moves, the ADR from S6) for this mode only.
- Possession or a "driven by its trainer" path for an `ACharacter` creature (movement still only through the
  CharacterMovementComponent); the team and swap rules (`equipe.md`); #4 (the hidden trainer can't be hit).

**Open:**
- Where it is allowed (zone rules, F12) and how a player enters and leaves it.
- Whether commanded mode and direct mode share the six moves and cooldowns.
- Networking cost: a steered creature at the player rate (30) instead of the creature rate (10).
- Mobile: dodge plus six moves plus swap on a touch layout.

## 10. Monetization: light outfit bonuses and subscriber dungeons (open, for playtesters)
**What:**
- **Paid outfits** give only **light, non-power bonuses** (e.g. trainer MoveSpeed). Never creature stats or combat numbers.
- **Subscribers** get access to **better, exclusive dungeons**. Free players reach the **same power** through the
  normal dungeons, over more time.

**Belongs to:** after original creature designs exist (see the legal note at the top); entitlements and switches are
F16 (M5).

**Touches:** F16 (entitlements; paid content ships disabled), #1 (outfit bonuses), #3 (dungeon gear), F14 (resets).

**Legal:** charging money with criaturas IP is the project's biggest risk. **No paid model before the creatures are
original designs.**

**Open (for playtesters):**
- Does a subscriber-only dungeon feel like pay-to-win even if the power ceiling is the same?
- How much faster subscribers may progress before free players feel left behind.
- Whether a light MoveSpeed bonus on paid outfits is acceptable, or paid outfits should be purely cosmetic.
