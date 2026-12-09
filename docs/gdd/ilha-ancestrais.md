# The Ancient bosses and the islands they open (design, 2026-10-19, corrected by the owner the same night)

> The owner's idea (name provisional: "Ilha dos Ancestrais", the Ancient bosses). It shapes the backend (a server-wide
> list of steps), the map (islands that appear) and how new content reaches the players.

## 1. The idea in one line
**The next update only arrives when the players, together, kill the Ancient boss of the moment.** Each kill makes a new
island appear on the map, for everyone, with its quests, creatures and new things.

## 2. The bosses
- **12 Ancient bosses** to start with, **one after the other**, in a fixed order.
- Each one is **born once, ever**, on the server. It stays until it is killed.
- When it dies, **7 days later** the next one is born (the date is data, per boss).
- They are **very strong**: made for many players from many guilds to fight together. It is **not** a world boss to
  hunt for loot, and there is **no ranking**: it is simply for the good of everyone in the game.
- An Ancient boss is never captured.
- Where it stands: the Ancestors' Island (an old place, ruins), reached by sea.

## 3. What a kill opens
- Each boss line says which island its death opens. The island **appears on the map** (its zone, its ferry or portal,
  its spawns, its NPCs and quests start to work) for every player, also for characters made later.
- The order of the islands is the order of the updates: the team adds an island and the boss that opens it.

## 4. Data and server (to build)
- A server-wide record in the backend (never a game server alone, so every game server agrees): which bosses died
  and when, which islands are open, and when the next boss is born. Read by every game server at start and on change.
- `[/Script/PTGameplay.PTAncientSettings]` (provisional name): the 12 boss lines (species, numbers, the island they
  open, the days until the next one).
- A boss fight for many players: a big health pool by data, phases, the damage shared fairly
  (`UPTKillCreditSubsystem`), the health kept server-wide between fights.

## 5. Open (questions in the README)
| Question | Provisional answer |
|---|---|
| The reward of those who helped | A title and a keepsake look for everyone who damaged it; nothing that ranks players |

## 6. What it needs before it can be played
- The backend's server-wide state (night item 20) and the first test boss (item 21).
- A map with sea and more than one island; surf or a ferry to reach it.

## Phases of the fight (2026-10-20, night item 21, PROVISIONAL)
At 66 % and 33 % of its health (`PhaseHealthFractions`) an Ancient boss grows angrier: its Attack and SpAttack
x1.25 per phase reached (`PhaseOffenseMultiplier`; effects `UPTGE_AncientRage` / `UPTGE_AncientRageSpecial`, so its own
move buffs stay). `UPTAncientSubsystem` hears the Damaged event (`PTAncient::PhaseOf`, `PhaseMultiplier`). Who gets what
from a kill waits for the owner's decision on the reward; until then the kill credit is the usual one (F10).

## The helpers' reward (2026-10-20, the owner's answer: exclusive to those who helped, plus bonuses)
- Every side whose share of the damage reaches `MinShare` (1 %) gets the title flag `title.ancient.<Step>` (a
  PROVISIONAL title, "Ancient Slayer"; its look comes with the titles' screen), `HelperXp` and `HelperItems`
  (`[/Script/PTGameplay.PTAncientSettings]`; today a gold megaphone and five Ultra Orbs), and a notice. Nothing ranks players.
- The shares are the kill credit's (F10), copied by `UPTAncientSubsystem` at every hit (the loot forgets the ledger
  at the defeat). Staff damage on a target counts as that staff player's share (to try it).
- Not yet: the island itself (its zone, its ferry or portal, its spawns) waits for a map with it.
- Guards: `PT.Gameplay.World.AncientReward`, battery `AncientReward` (6.6, two bots; the battery's server lowers
  the Ancient's pool, `BatteryAncientHealthMultiplier`).
