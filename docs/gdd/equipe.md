# Creature team (equipe)

A trainer's team: up to 6 creatures it carries, at most one of them active in the field. Decided 2026-09-30.

- **Built in M2 S2:** the records, in `UPTCreatureTeamComponent` on the PlayerState (owner only; `criaturas.md` §6,
  ADR-012).
- **M2 S5:** the active creature.
- **Built 2026-10-02 (the user's block 7):** the party bar and swaps on keyboard+mouse and touch (§4).
- **Later:** the wheel for the gamepad (§1).

"Party" in the input actions (`IA_Party*`, `UPTInputConfig` "Actions|Party") means this team. The player group of M8
("party with two modes", F9/F10) is a different thing.

## 1. The party wheel
- **A radial menu opened by a button** lists the team's creatures to swap to:
  - **5 entries** when one creature is active (the other five);
  - **6 entries** when none is active.
- **Picking an entry** sends a server request. The server recalls the active creature, if there is one, and releases
  the chosen one.
- **Input (settled in the C13 input audit, `controles.md`):**
  - the wheel's keys are reserved: **C** on keyboard, **D-pad Right** on gamepad, and an on-screen button on touch. The
    action (`IA_PartyWheel`) and its three bindings come in the M4 stage that builds the wheel;
  - `IA_Party1`–`6` (F1–F6) stay as keyboard shortcuts; on gamepad and touch the wheel picks the slot;
  - `IA_PartyPrev`/`Next` (D-pad cycling) are retired and deleted.
- **UI:** a PTUI C++ base class with the layout in UMG. The emote wheel (`emotes.md`) is also radial, so the two could
  share a base; decide when the first one is built.

## 2. Swap rules (server)
- **Cooldown:** about **5 s** between swaps. It is a server-side rule, and the value lives in settings, never in code.
- **Exception:** when the active creature **has just fainted**, the player can release another one **immediately**,
  without waiting for the cooldown.
- **The request** follows ADR-003: a `Net.Action.*` tag with a rate-limit rule. The server validates it:
  - the creature is in the player's own team;
  - it isn't the active one;
  - the swap cooldown has passed, unless the active creature has fainted.

  A request during the cooldown is an honest "not now". It is rejected quietly, never counted as an invalid request.
- **Targeting (combate.md §8):** while no creature is active (none released yet, or the last one fainted), the
  trainer can be targeted.

## 3. Open (M4)
- Whether a fainted creature appears in the wheel (greyed out) or is left out. Either way it can't be released.
- The exact cooldown value, and whether "just fainted" has a time window.
- How recalling and releasing are animated, and how long the creature takes to appear.

## 4. The party bar (built 2026-10-02, the user's block 7; placeholder look)
- **`UPTPartyBarWidget`** (PTUI, built in code) on the left of the screen: one slot per record (up to 6), "F1 Criatura 004"
  over its state: its HP, "Out" (highlighted) or "Fainted" (dimmed, still shown).
- **Click or tap a slot, or press F1–F6** → `APTPlayerController::RequestSwapPartner(Slot)` →
  `Net.Action.SwapPartner`. The server checks the slot, that the record is conscious and not already out, then the swap
  rule (§2): `PTPartner::CanSwap` (cooldown `PartnerSwapCooldown` 5 s, provisional; none when the partner fainted since
  the last swap). Then it recalls the partner (vitals back into its record) and releases the chosen record
  (`PTPartner::Release` with its `InstanceId`).
- **During the cooldown** the request is ignored and logged, never Rejected (§2: an honest "not now").
- **Gamepad:** the wheel isn't built yet (pending): until then the Partner button releases the lead creature.
- **Not yet:** the cooldown shown on the bar, the HP as a bar, portraits (the UI chapter).
- Guards: `PT.Gameplay.Partner.SwapRule` and the battery step 2.7 Swap.

## 5. The creature depot, the "DP" (M4; 2026-10-06)
Source: Vol. 2 ch. 11.1 (the seventh capture goes to the DP) and Vol. 3 ch. 8.3 (depots are used at a depot point).
- **What it is:** the creatures a character owns beyond its team. A second record list on the PlayerState
  (`APTPlayerState::GetCreatureDepot`, the same `UPTCreatureTeamComponent` with another size: `CreatureDepotSize`
  120, PROVISIONAL), replicated to the owner only.
- **In:** a capture with a full team lands there by itself, anywhere, and the player is told (`captura.md`).
- **Store and withdraw:** `Net.Action.MoveCreature` (`ServerMoveCreature(CreatureInstanceId, bToDepot)`), checked by
  `PTCreatureDepot::Check`:

| Check | If it fails |
|---|---|
| The creature is in the list it would leave | **Invalid** (rejected) |
| The depot is open for this player and the trainer still stands at the depot point (the same point and reach as the item depot) | "Only at a depot." |
| Neither the trainer nor that creature is in combat | "Not during a fight." |
| Storing: the team has more than one creature | "You always keep one creature with you." |
| Storing: the depot has room / withdrawing: the team has fewer than six | "The creature depot is full." / "Your team is full." |

- **The team always has one to six creatures.**
- **The record moves whole:** added to the other list, then removed from this one; the same instance (id, potential,
  shiny, moves, upgrades, ball), nothing recreated. A creature that is out is recalled first.
- **In the game:** at a depot point the bag panel (the depot NPC opens it) gains a "Creature depot (n/120)" section:
  "> store <name>" for each creature of the team (none when it is the only one) and "> withdraw <name>" for each
  stored one. Mouse and touch click or tap the line; **on the gamepad (2026-10-07)** the bag panel takes the pad
  while open: the right stick up / down picks a line and Interact (D-pad Down) uses it (`controles.md`). Console,
  kept for tests: `PTStoreCreature <TeamSlot>`, `PTWithdrawCreature <DepotSlot>`.
- Not yet: boxes and sorting, the depot's own screen, swapping in one step, using a stone or upgrading a stored
  creature, persistence (M5).
- Guards: `PT.Gameplay.Creature.Depot`, `PT.UI.Bag.CreatureDepotRows`, battery step 4.9.

## 6. Honest answers and the automatic Attack (2026-10-08, ADR-025)
- **Notices, not rejections** (`EPTPartnerNotice`, `APTPlayerController::ClientPartnerNotice`, HUD text
  "Partner.<name>"): releasing or swapping to a creature whose species needs a higher trainer level ("Your trainer
  level is too low for that creature."), a fainted slot, every creature fainted, the swap cooldown ("Wait a moment
  before swapping again."). A swap checks the level **before** it recalls the partner that is out.
- **Gamepad:** D-pad up / down move a cursor on the party bar (`GetPartyCursor`; a fainted creature stays in the
  sequence, dimmed); RT releases or recalls, and with the cursor on another creature swaps to it.
- **The automatic Attack** (`APTPartnerAIController`): when a commanded move was used on a target, that target is
  engaged; every `AutoAttackInterval` the partner uses slot 1 on it (walking into reach like a command) while it is
  still the trainer's selected target and alive, no command is running and the Attack is ready. Another selection or
  none ends it. `bAutoBasicAttack` turns it off; the acceptance battery does so in its own process.
- Guard in the game: battery step 4.11 PartnerOrders turns `bAutoBasicAttack` on for that step only: one commanded
  Attack, the target's health keeps falling with no second command, and stops falling once the selection is dropped.
- Not yet: a HUD mark for the engaged target.

## 6b. Stay / Come back (2026-10-09, Vol. 2 ch. 6.3)
- **One button, two orders:** `IA_PartnerStay` (G; LT + RT on the gamepad; the "Stay" touch button) asks the server
  (`Net.Action.PartnerStay`, `APTPlayerController::ServerPartnerStay`) to toggle the partner that is out between
  staying and following. The answer is a notice on the HUD: "Your creature stays here." / "Your creature follows you
  again." With no creature out: "No creature is out." (an honest request, never a rejection).
- **Staying** (`APTPartnerAIController::IsStaying`, read by `PTPartnerFollow::Step`): it neither follows its trainer
  nor walks to the selected target, and the rescue teleports don't run. **A commanded move still goes** (it walks
  into reach like any command, and stays where the move left it); so does the automatic Attack after it.
- **Left too far behind** (`PartnerStayMaxDistance`, 2,500 cm, provisional; `PTPartnerFollow::StayEnds`): the order
  ends by itself, the player is told ("...follows you again.") and the follow brings it back.
- The order belongs to the body: a recall, a swap or a faint ends it (a new body follows).
- **Stay ends the automatic Attack** (a commanded move starts it again). **Come back keeps the trainer's selection**
  (2026-10-10) but calls the partner off that target: it returns to its trainer instead of walking to the selected
  creature, until a move is commanded or another target is selected (`ComeBack`, `GetCalledOffTarget`).
- **On the HUD (2026-10-10):** the party bar shows the creature that is out as "Staying" or "Attacking" (it keeps
  hitting by itself) instead of "Out" (`EPTPartnerOrder`, owner only). Not yet: a mark on the engaged target
  itself, an order per creature.
- Guards: `PT.Gameplay.Partner.Stay`, battery step 4.11.

## 7. A record's Health and the body's Health (2026-10-09)
- A record keeps Health **on its own scale**: its maximum is `PTCreatureStats::ComputeMaxVitals` (species x potential
  x enhancement). That is the number a healer, `MakeNewRecord` and an evolution write as "full".
- A body's MaxHealth may be larger: a partner has the trainer's level layer (x3 at level 50). So Health crosses
  between the two **as a fraction**: `ApplyRecordVitals` on the way out, `ToRecordHealth` on the way back (recall,
  faint). Never compare a record's Health with a body's MaxHealth.
- Guard: `PT.Gameplay.Partner.SwapKeepsHealth`.

## 8. The first creature (2026-10-13)
- **A new character has no creature.** It picks one of `UPTCreatureSettings::StarterSpecies` (Criatura 001, Criatura 004,
  Criatura 007: ids 1, 4, 7) at an NPC that offers them (`APTNpcActor::bOffersStarter`), once in its life.
- **The request** is `Net.Action.ChooseStarter` (`APTPlayerController::ServerChooseStarter(SpeciesId, Nickname)`), the
  rules are `PTStarter::Check`: offered species, the character flag `starter` not set, no creature in the team or the
  depot, within `StarterAccessDistance` of the NPC that offered, trainer level up to `StarterMaxTrainerLevel`, a
  nickname of up to 12 letters or none. "Already has one" is an honest notice; the rest is Invalid.
- **What it gets:** a record with origin `Starter`, the potential of each stat rolled on the server
  (`Starter.Potential`), the character as its original trainer. It is saved at once (a team change).
- **The rival** takes the next species of the list (the list is ordered so that each beats the one before it); kept as
  the flag `rival_<id>` for when the rival exists as a character.
- **Until then:** a trainer with no creature is turned back at a gate (`APTGateVolume`), and a town is a sanctuary
  (`FPTZoneRules::bSanctuary`), so nothing wild comes for it.
- **Who is not a stored character** (PIE, the battery): `StartingCreatureMode=DevStarter` gives `DevStarterSpecies`
  only on `DevStarterMaps` (`L_Dev`). On `L_Starter` everybody starts with none.

## 9. The rival (2026-10-14)
An NPC with `bRival` (in the lab of `L_Starter`). Asked (the conversation's `Rival` action), the server reads the
character's `rival_<id>` mark and tells the player: before the choice, that it waits; after, which creature it took.
The short fight with it is not built.
