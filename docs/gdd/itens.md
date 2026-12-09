# Items and containers (M3)

Vol. 3 ch. 7–8, foundations F2 (wallet), F3 (one item and container model) and F4 (mail when the bag is full).
ADR-021. **State: M3 implemented (2026-10-05), waiting for the user's manual tests** (see §8). Persistence is M5:
until then everything lives in memory for the session and is gone when the game closes.

## 1. One item model
- **Definition** (`FPTItemDefinition`, the book's `UPTItemData`): `ItemId` (stable forever, never reused), `Key`,
  category, `MaxStack`, value (`int64`), rarity, default binding, `BackpackSlots`. All definitions are rows of one
  asset, `DA_PT_ItemCatalog`, **generated from `Tools/unreal/data/items.csv`** by `Tools/unreal/m3_item_data.py`
  (edit the CSV, never the asset). Names: `Content/Localization/StringTables/PTItems.csv`, `Item.<Key>`.
- **Code finds a definition by id** through `UPTItemSubsystem` (the catalog loads asynchronously at start). The code
  doesn't know what a potion is.
- **Categories:** consumable, ball, evolution stone, TM, equipment, material, furniture, outfit token, key item,
  backpack. Only the backpack has behavior today; the others come with their systems (use, capture, evolution...).
- **Rarity:** common, uncommon, rare, epic, legendary (the color of the icon outline and the loot filter, later).
- **Not in M3:** the 3D model, the generated icon, items on the ground, item use, shops.

## 2. Instances
- `FPTItemInstance`: `InstanceId` (a GUID, unique and stable: persistence keys on it), `ItemId`, `Count`, `Binding`,
  `Location`.
- **Stackable** (`MaxStack` > 1): a stack is a count. Splitting makes a new stack with a new id; merging empties one.
- **Not stackable** (`MaxStack` 1): every unit is its own instance and keeps its id for life.
- **Binding** (F3): Free (tradable), Account, Character.
  - `PTItems::CanTransfer(Binding, Recipient)` is the one rule every transfer asks: a Free item goes to anyone; an
    Account-bound one stays inside the account; a Character-bound one never leaves its character. Trade, player mail,
    the stall, the guild chest and the account storage will call it; inside one character's containers (bag,
    backpack, depot, system mail) every binding moves freely.
  - A binding only gets **stricter** (Free → Account → Character; `PTItems::CanRebind`): `BindItem` binds a stack
    (bound when picked up, when equipped...); a reward can be granted tighter than its definition
    (`GrantItemBound`, e.g. a quest reward bound to the character), never looser. Overflow to the mail keeps the binding.
  - Stacks only merge with the same binding. The bag shows "(bound)" or "(account)".

## 3. Containers: one place per item
- A character's items are **one array**; each item's `Location` says where it is: `Kind` (Bag, Backpack, Depot, Mail),
  `ParentId` (the backpack item, or the mail) and `Slot`. An item can't be in two places because it has one location.
- **Moving is one operation**, `PTInventory::Move`, validated on the server: it happens whole or returns why not
  (`EPTItemResult`) and changes nothing.
- **Bag:** `BagBaseSlots` (20) plus expansions (`BagExtraSlots`; the expansion item comes with item use).
- **Backpack:** an item (7 or 20 slots) that holds items **while it lies in the bag**. One level only: a backpack never
  goes into a backpack, so there are no cycles. A backpack with items in it stays in the bag (empty it to move it to
  the depot or destroy it).
- **New items** go to the bag first, then to the backpacks in the bag in slot order; existing stacks are topped up
  before a free slot is used.
- **Invariants** (`PTInventory::CheckInvariants`, run by the tests after every operation): unique instance ids, counts
  within `MaxStack`, one item per slot, slots inside their container, every container exists, backpacks one level.

## 4. Replication and authority
- `UPTInventoryComponent` on the PlayerState, a fast array, **`COND_OwnerOnly`** (private data). The server is the
  only writer; clients ask through RPCs on `APTPlayerController` (rate limit, validation, `Reject`).
- The pure rules (`PTInventory::*`) take the definitions as a function, so the tests run without a world.
- **Requests** (`Net.Action.MoveItem`, `APTPlayerController::ServerMoveItem(InstanceId, Destination, Count)`): the item
  is looked up in the caller's own items only (ownership), both ends must be containers the player can reach now, then
  `PTInventory::Move`. An honest "no" (full, slot taken, backpack not empty, nesting) goes back through
  `ClientItemResult` and is never a rejection; a request an honest client can't send (unknown instance, bad count,
  slot out of range, unreachable container) is `Rejected` as Invalid.
- **Staff commands:** `PTGiveItem <ItemId> [Count]` (up to `DebugMaxGiveCount`), `PTGiveMoney <Amount>`.

## 5. Wallet
- Money is an **`int64` balance** on `UPTWalletComponent` (PlayerState, owner only), never an item and never in the bag
  (F2). `Add` and `Spend` are server only, all or nothing, logged with a reason; `PTWallet::CanAdd` is written so a sum
  can never overflow, and the balance never passes `WalletMax`.
- Shown in the bag panel as a number. The "notes" display of the book, shops, taxes and the economy log table come
  with their systems. Premium currency is a separate ledger (later).

## 6. Depot
- A second container (`DepotSlots`, 60), **separate from the bag** and reachable **only at a depot point** (Vol. 3 ch.
  8.3: "only at the counter"). Using a depot point (`APTNpcActor::bOpensDepot`, through the normal interaction) calls
  `APTPlayerController::ServerOpenDepot`; the depot stays open while the trainer is within `DepotAccessDistance` (400
  cm) of that point. **Every depot move checks it again on the server** (`CanReachContainer`), so a request from far
  away is Invalid whatever the client shows.
- A backpack with items in it can't be stored (§3). The creature depot (the DP box) is another system (M4).
- Until the creature center exists (M6) the only depot point is the test NPC `Npc_TestDepot` in L_Dev.

## 7. System mail and overflow (F4)
- **One way for a reward to reach a character:** `UPTInventoryComponent::GrantItem`. The bag first (then its
  backpacks); **what doesn't fit goes to a system mail** (subject `Overflow`). Bag + mail always equals what was
  granted: nothing is dropped. The player is told ("Bag full: the rest went to your mail.").
- A mail is an `FPTMailMessage` (id, subject, money, date) plus the item instances located in it (`Kind` Mail,
  `ParentId` = the mail). `SendSystemMail` also serves rewards sent on purpose (subject `Reward`).
- **Claiming** (`Net.Action.ClaimMail`): the money goes to the wallet, the items to the bag as far as they fit; the
  rest stays in the mail and the answer is an honest "no room". An emptied mail disappears. An unknown mail is Invalid.
- Only the system writes a mail: a player can never move an item into one, and items leave only through the claim.
- **Not in M3:** mail between players, attachments with a fee, the 30-day return, a mailbox object in the world.
- Staff: `PTSendMail <ItemId> [Count] [Money]`.

## 8. State of M3
| Part | State |
|---|---|
| Item definitions, instances, the container rules, the replicated component, tests | done (2026-10-03) |
| Player requests (move), staff commands, the bag panel, the wallet | done (2026-10-03) |
| Depot (at a depot point), system mail, overflow | done (2026-10-05) |
| Binding rules (who an item may go to; only stricter; kept through mail and depot) | done (2026-10-05) |
| Persistence | M5 |
| Icons, ground items, item use, shops, trade, player mail | later milestones |

## 9. The bag panel (minimal)
- `UPTBagWidget` (PTUI, built in code), opened and closed by **`IA_Bag`**: B, the gamepad Menu button, the touch "Bag"
  button. It lists the wallet, the bag's items in slot order, and each backpack followed by its contents.
- **A click or tap on an item** asks the server to move it: from the bag into the first backpack with room for the
  stack; from a backpack back to the bag. A refusal shows a short text.
- **At a depot point** the panel opens by itself with a "Depot" section: a click on a bag or backpack item stores it, a
  click on a depot item brings it to the bag. Walking away drops the section.
- **Mails** are lines at the bottom ("Mail: your bag was full (5 items, 0 money) - take"); a click claims.
- **Gamepad (2026-10-07):** while the panel is open it takes the pad: the right stick up / down picks a line (drawn
  brighter) and Interact (D-pad Down) uses it, exactly like a click: moving items, using one, the depot, the creature
  depot, mails. Close the panel (Menu) to interact with the world again.
- **Not yet:** drag and drop, slots as a grid, icons, splitting a stack by hand. They come with the UI chapter; the
  request already supports slots and counts.

Numbers: `DefaultGame.ini [/Script/PTGameplay.PTItemSettings]`. Tests: `PT.Gameplay.Items.*`.

## 10. Drops and loot (M4, Vol. 2 ch. 10; 2026-10-05)
- **The drop sheet is data:** `Tools/unreal/data/drops.csv` → `DA_PT_DropCatalog` (`Tools/unreal/m4_drop_data.py`; edit
  the CSV). Columns: `species_id`, `item_id` (0 = money: min..max is the amount), `chance`, `min`, `max`, `condition`
  (`ALWAYS`; `LEADER`: only a Leader or stronger drops it, on top of the common rows; `MINIBOSS`, 2026-10-10: only a
  mini-boss or a Shadow captain, on top of both). The script also logs the expected value
  of one defeat per species (today: Criatura 004 23.6, Criatura 005 137.0, Criatura 006 283.8 money, items at base value).
- **Who gets it:** the player who owns the defeat (`UPTKillCreditSubsystem`, F10). A defeat by world damage only is
  nobody's and drops nothing.
- **How it is rolled:** `UPTLootSubsystem` reacts to the Defeated event and rolls each row in sheet order through
  `UPTRandomSubsystem` (F15: every roll logged with the player, the creature and the item).
- **Where it goes:** items through `GrantItem` (the bag; **the mail if it doesn't fit**), money straight to the wallet
  (no coin item). **Only the owner is told** (`ClientLootReceived`): "Loot: Flame Scale x2, +9 money", and, if the bag
  was full, "(bag full: 2 went to your mail)". Nobody else sees the contents.
- **PROVISIONAL (to review):** the loot goes straight to the owner on the defeat. The book's version (the fainted
  body stays on the ground with a Loot interaction, an owner-only window of 20–30 s, a loot window or auto-loot) comes
  with the fainted-body stage, where capture needs the body too; the sheet, the credit, the rolls and the grant stay.
- Staff: `PTClearItems` empties bag, depot and mail. Guards: `PT.Gameplay.Items.LootRoll`, battery step 4.1.

## 11. Using an item on the active creature (M4; 2026-10-05)
- **Data:** `items.csv` columns `use` (`NONE`, `RESTORE_HEALTH`, `RESTORE_MANA`) and `use_amount`. Today: Potion (40
  HP), Super Potion (100 HP), Ether (30 MP). Evolution stones and TMs get their own kinds with their systems.
- **The action:** `Net.Action.UseItem` (`APTPlayerController::ServerUseItem(InstanceId)`), rate limited. The server
  checks: the item is the caller's, with it (bag or backpack) and usable (else **Invalid**); the target is the
  caller's **own active creature**, out and conscious (a potion never revives); the item-use cooldown
  (`ItemUseCooldown`, 1 s) passed; the bar it restores is not full. An honest "no" (no creature out, no effect, not
  yet) goes back through `ClientItemResult` and **consumes nothing**.
- **The effect** is a project GameplayEffect (`UPTGE_ItemRestore`, instant; the attribute sets clamp to the
  maximum). The effect is applied first, then one unit is removed.
- **On every device** (no new input action): `IA_QuickItem` (**R**, **D-pad Left**, the touch **"Item"** button) uses
  the quick item: the first usable item of the bag and its backpacks that restores what the partner is missing
  (Health first), else the first usable one. In the bag panel every usable item also has a line "> use on your
  creature" (mouse and touch).
- **Not yet:** choosing the quick item by hand, using an item on a creature that is in the ball, item icons on the HUD.
- Guards: `PT.Gameplay.Items.Use`, battery step 4.2.

## 12. Balls (M4; 2026-10-06)
- `items.csv` column `ball_multiplier`: only a `BALL` has one (the script refuses anything else). Capture Orb (10) x1,
  Great Orb (11) x1.5, Ultra Orb (12) x2: the book's numbers. The multiplier is one factor of the capture chance
  (`captura.md` §3); a throw consumes one ball whatever the result.

## 13. Evolution stones (M4; 2026-10-06)
- An `EVOLUTION_STONE` is used through `Net.Action.Evolve` (the bag's "> evolve your creature" line), never through
  `Net.Action.UseItem`. Which species a stone evolves, and at which trainer level, is species data (`evolucao.md`).
  One unit is consumed only when a creature evolves.

## 14. Shops (NPC; 2026-10-13)
- **A shop is data:** `[/Script/PTGameplay.PTShopSettings]` lists, per `ShopId`, the item ids it sells. Prices are the
  items' `value` (items.csv); a shop pays `SellFactor` of it (0.5), rounded down for the whole order.
- **The shopkeeper** is an NPC with a `ShopId`: used, the server remembers the counter and the shop for that player
  (`APTPlayerController::ServerOpenShop`) and tells the client to open it.
- **Orders** are `Net.Action.ShopBuy(ItemId, Count)` and `Net.Action.ShopSell(ItemId, Count)`, checked by
  `PTShop::CheckBuy` / `CheckSell`: the shop sells it, 1 to `MaxUnitsPerOrder` units, within `AccessDistance` of the
  counter, enough money / enough units carried, the wallet's cap. "Not enough money", "not that many", "too far" and
  "wallet full" are honest answers; the rest is Invalid.
- **Order of the writes:** buying spends first, then grants through `GrantItem` (the bag, then the mail; a unit that
  could not be given at all is refunded). Selling removes the units first (the bag and its backpacks only, never the
  depot), then pays for what really left.
- **Never sold to a shop:** bound items, key items, backpacks, items with no value.
- **The screen** is the choice box for now (five items per shop fit it); pages and the drawn shop come with the UI.

## 15. Quick items (2026-10-12)
- The HUD has four quick slots (ui.md 2.1): the ball, then three items. **The three are the character's choice**
  (`PTQuickItems`): an item id per slot, kept on the PlayerState (owner only) and saved with the character as the
  counters `Quick.1` to `Quick.3`. Nothing chosen (0) keeps the project's default for that slot
  (`UPTHudSettings::QuickItemIds`; on the first slot, the item-by-need of IA_QuickItem).
- **A choice is a kind of item, not an item of the bag**: it stays when the last one is used and works again when
  more arrive. The slot shows how many are carried.
- **Changed only through `Net.Action.SetQuickItem`**: the slot must be 1 to 3 and the item a usable one (or 0 to clear).
- **Mouse:** the left button uses a slot, the right button changes what is in it (`PTQuickItems::Next`: "not chosen",
  then each usable item carried, by id). On the ball's slot the right button changes the ball's kind.
- **Not built:** changing a slot with a gamepad (a line of the Start menu), dragging from the bag (with the canvas's bag).


## 16. Revives (2026-10-20, night item 31)
- `use` REVIVE (items 5 Revive, 50 %, and 6 Max Revive, 100 %; `use_amount` is the percent): used from the bag or a
  quick slot, it wakes the team's **first fainted creature in its ball** (never the one out: its body comes back by
  itself) with that share of its full health (`PTItemUse::PickRevive`, `ReviveHealth`; the server in
  `APTPlayerController::UseRevive`, the same item cooldown). Nobody fainted is "no effect" (nothing is consumed).
- A Center's healer wakes the whole team, and a fainted trainer comes back at the last Center that healed them
  (`APTGameMode::NoteHealedAt`, the record `center.<Map>.<Actor>`). The Starter Mart sells the Revive.
