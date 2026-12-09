# Market

The game server removes the seller's items before `market_list`, and checks and removes the buyer's money
before `market_buy`. The database records escrow, ownership, sale state and pending deliveries; it does not
edit the saved bag or wallet. Items use `item_id int` and `count int`; money uses `bigint`. A listing's price
buys its entire count. The fee is `floor(price * fee_percent / 100)`, charged on sale.

`market_listings` moves from `open` to `sold`, `cancelled` or `expired` once. A purchase returns the price
to charge, creates a money return for the seller (price minus fee), and an item return for the buyer.
Cancellation and expiry return the seller's items. `market_returns` records the recipient, the money or
item, the reason and collection time. `market_collect` returns pending rows and marks them collected
atomically; the server then grants them through the wallet and `GrantItem`.

All six doors check `pt_server_ok`, use `security definer` with an empty search path, and are callable by
`anon` with the server's secret, following the guild door. Invalid credentials return null for list/buy,
false for cancel, zero for expire, and no rows for collect/search. Validly authenticated but invalid
listing, purchase or cancellation requests raise an exception. RLS allows authenticated players to read
unexpired open listings and their own returns only. Settings and all direct writes are inaccessible to players.

## Settings (PROVISIONAL)

The single owner-managed `market_settings` row supplies every balance number.

| Setting | Initial value |
|---|---:|
| `fee_percent` | 5 |
| `max_listings_per_character` | 10 |
| `listing_days` | 7 |
| `max_price` | 999999999 |

The fee is read when buying; the lifetime is fixed when listing. Open rows still awaiting expiry count
towards the seller's cap. Search accepts an optional item filter, sorts by whole-line price then id, and
caps results at 50 (a query safety limit). A null limit means 50; a nonpositive limit means 1.
Expiry uses the database clock and must be called periodically. A seller may cancel any row still marked
open, including one awaiting expiry.

## The game server's side (2026-10-20)

- `FPTMarketBook` (`Economy/PTMarket.h`, pure; `PT.Gameplay.Economy.Market`) keeps the same rules as the doors:
  the cap, the price limit, one settlement per line, the fee rounded down, returns collected once, expiry.
- `UPTMarketSubsystem` (server) holds the book while no backend is set (the editor, the battery): the goods go into
  escrow with `RemoveItem` (free stacks of the bag and backpacks, all or nothing; refunded with `GrantItem` if the
  line is refused), the money with the wallet's `Spend`. What is owed reaches a character online at once, or the next
  time the expiry timer passes (`ExpireCheckSeconds`) while it plays. Numbers: `[/Script/PTGameplay.PTMarketSettings]`
  (the same as `market_settings`; PROVISIONAL).
- Actions: `Net.Action.MarketSell` / `MarketSearch` / `MarketBuy` / `MarketCancel`; every answer is
  `ClientMarket` (never a `Reject`). Until the screen: the chat commands `/sell <item> <count> <price>` (the item
  by number, key or name), `/market [item]`, `/mine`, `/buy <n>`, `/unsell <n>`; the lines appear numbered in
  the chat's Trade tab, the answers as side notices.
- Battery `Market` (6.4, two bots).
- **With the backend (2026-10-21, week list item 6):** `IPTMarketService` (PTGameplay) is the port, implemented by
  PTOnline's `UPTServerBackendSubsystem` over the doors of `20261021001800_market_requests.sql`; `UPTMarketSubsystem`
  uses it when the server is registered, else its own book (the editor, the battery). Answers come through callbacks.

## Recovery (2026-10-21)

- **Once-only requests.** Every escrow call (`market_list_once`, `market_buy_once`, `market_cancel_once`) carries a
  request id the game server makes before calling; the same id asked again answers the same (a lost answer is asked
  again after `RetrySeconds`, at most `MaxTries` times; never a blind refund). A buy carries the price the player saw
  (`p_expected_price`): a line whose price is another is refused and the money comes back.
- **Escrow written in the save.** Before the call the character's notes get `Market.Sell.<request>.Item/.Count` or
  `Market.Buy.<request>` (counters of the save, `PTMarketNotes`). An answer clears them (and refunds a refusal). At the
  next join (`UPTMarketSubsystem::PlayerJoined`) each note left asks `market_request_done`: reached the record → only
  forgotten; never reached → the items or the money come back.
- **Delivery in two steps.** `market_pending` lists what is owed without marking it; each row is granted (wallet,
  `GrantItem`) and noted `Market.Got.<row>` with the version of the last landed save; it is acknowledged
  (`market_ack`) only once a later save has landed, so a crash never loses a delivery and never gives it twice.
- Tests: `Backend/supabase/tests/m11_market_requests_test.sql` (19 checks), `PT.Gameplay.Economy.MarketRecovery`,
  `PT.Online.Market.Answers`, the Snapshot line. Not yet run live with the test account (no `PT_LOGIN_*` on this PC).

## The screen (2026-10-21, PROVISIONAL look)

`UPTMarketWidget` (a HUD extra widget, full screen): Buy (the open lines, the cheapest first), Sell (the free stacks of
the bag and backpacks: count, price of the whole line, the fee and what comes back) and My lines (take one back). It
uses the look of canvas 8.5 (PlayerShop, the player's stall) because the Market has no canvas yet. It opens with the
console command `PTMarket` or the conversation answer `Market` of an NPC with `bOpensMarket`; no Market clerk stands in
a map yet. `PT.UI.Market`; the Shots battery step photographs Buy and Sell.

## Game integration still needed

- A Market clerk in the maps (the screen and the answer `Market` exist).
- Server calls, interaction/ownership validation, inventory eligibility checks, wallet checks, escrow persistence,
  periodic expiry and delivery through the wallet and `GrantItem`.
- Recovery: built (see Recovery above).

The brief defines no world or session filter, so these doors use a shared market and trust the authenticated
game server's character arguments. World isolation and session binding remain integration decisions.
