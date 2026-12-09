# ADR-026: M5 on paper: accounts, the backend's doors and the tables

- **Status:** Proposed (written by Claude Code from Vol. 4 ch. 1 to 3; **nothing exists in Supabase**; the user
  reviews it before the first migration)
- **Date:** 2026-10-09
- **Milestone / chapter:** M5 · Vol. 4 ch. 1 (architecture), 2 (accounts, login, characters), 3 (persistence)

## Context
- M5 turns the in-memory character into one that the world remembers. The user's rules (2026-10-07): the model in
  `docs/gdd/contas.md` first; every SQL statement a versioned migration; the development project only; RLS on every
  table; never a secret in the repository. Login on day one is **e-mail and password only** (ADR-025 §7).
- The records already exist in code and were shaped for this (F5, F3, F2): `FPTCreatureInstance` (stable
  `InstanceId`), `FPTItemInstance` (one `Location`), the `int64` wallet, `UPTDexComponent`, the appearance ids.
- `contas.md` §6 had five open points. This ADR answers them with the chapter's choice.

## Decision
### 1. Doors
- The **client** talks to Supabase Auth and to three gateway functions (`characters-list`, `characters-create`,
  `play-request`) with its own user token. It never reads or writes a gameplay table.
- The **dedicated server** talks only to the game API (Edge Functions) with **its own revocable secret**, held in an
  environment variable of that machine. REST from C++ in `PTOnline`.
- **`service_role` lives only inside Supabase** (the Edge Functions' environment). It is never in the game, the
  server or the repository.
- "Play" returns a **ticket**: one character, one server, 60 seconds, single use, redeemed in
  `APTGameMode::PreLogin` before any actor exists. **One session per account.**
- With no backend configured (development, PIE, the acceptance battery) the game runs as today, in memory. A
  Shipping build never does.

### 2. One project per environment
- A Supabase project for development now; production is another project, later. Not schemas inside one project.

### 3. The tables M5 creates
Every table: RLS on; no policy for the client roles unless stated. Types are PostgreSQL's. Ids of game data
(species, items, moves, appearance) are the stable ids of the CSVs, never names.

| Table | Columns (the essential ones) | Notes |
|---|---|---|
| `accounts` | `id uuid` PK = `auth.users.id`; `staff_role smallint` default 0 (F17); `news_opt_in bool`, `news_opt_in_at timestamptz`; `created_at`; `deleted_at` | Policy: a user selects its own row. The server sets the staff role, never the client |
| `worlds` | `id smallint` PK; `name text` unique; `state smallint` (open, full, maintenance); `max_characters smallint` default 5 | Policy: readable by any logged-in user |
| `characters` | `id uuid` PK; `account_id` FK; `world_id` FK; `name text`; `body smallint`; `appearance jsonb` (catalog ids and dye colors); `trainer_level int`, `trainer_xp bigint`; `money bigint` check >= 0; `region text`, `pos_x/y/z real`, `respawn_region text`, `respawn_x/y/z real`; `dex jsonb`; `flags jsonb` (tutorial, settings); `version int` default 0; `created_at`, `last_played_at`, `deleted_at` | Unique `(world_id, lower(name))` among the living. At most `max_characters` per `(account_id, world_id)`, checked in `characters-create`. Policy: a user selects its own rows |
| `reserved_names` | `world_id`, `name text`, `until timestamptz` | The name of a deleted character, held for a while |
| `creatures` | `instance_id uuid` PK; `owner_character_id` FK; `place smallint` (team, depot), `slot smallint`; `species_id smallint`, `form_id smallint`, `skin_id smallint`; `nickname text`; `hp real`, `mp real` (the record's own scale, `equipe.md` §7); `shiny bool`; `gender smallint`; `potential smallint[]`, `enhancement smallint[]`; `equipped_moves smallint[6]`, `taught_moves smallint[]`, `move_progress jsonb`, `bonus_move_points smallint`; `held_item_id int`, `mega_stone_id int`; `origin smallint`, `original_trainer_id uuid`, `caught_at timestamptz`, `ball_type int`; `binding smallint`; `updated_at` | One row per `FPTCreatureInstance`; the struct is the source of the column list. Unique `(owner_character_id, place, slot)`. An evolution updates `species_id` on the same row (never a new one) |
| `items` | `instance_id uuid` PK; `owner_character_id` FK (null for account storage, later) and `owner_account_id`; `item_id int`; `count int` check > 0; `binding smallint`; `container_kind smallint` (`EPTContainerKind`: bag, backpack, depot, mail), `parent_id uuid`, `slot int`; `updated_at` | One row per `FPTItemInstance`. The container model is the one of the code: trade, mail, depot and stalls are the same operation (change owner and container in one transaction) |
| `mail` | `id uuid` PK; `character_id` FK; `kind smallint`; `subject_key text`, `body_args jsonb`; `money bigint`; `sent_at`, `expires_at`, `claimed_at` | F4. The attached items are `items` rows with `container_kind` = mail and `parent_id` = the mail |
| `interaction_records` | `character_id` FK, `record_id text`; `at timestamptz`; PK both | The per-character records of `interacao.md` §7 (a quest chest, a choice group) |
| `servers` | `id uuid` PK; `world_id`, `region text`, `channel smallint`; `address text`; `secret_hash text`; `players int`, `tick_ms real`, `last_heartbeat` | The secret itself is never stored, only its hash |
| `sessions` | `account_id uuid` PK; `character_id`, `server_id`; `started_at`, `last_seen_at` | PK on the account: one session per account |
| `play_tickets` | `id uuid` PK; `character_id`, `server_id`; `expires_at`; `redeemed_at` | Redeeming is one `UPDATE ... WHERE redeemed_at IS NULL AND expires_at > now()` |
| `idempotency_keys` | `key uuid` PK; `server_id`; `at`; `result jsonb` | A repeated request returns the stored result |
| `economy_log` | `id bigserial`; `at`; `character_id`; `reason text`; `money_delta bigint`; `item_id int`, `item_count int`; `other_character_id`; `request_key uuid` | Insert only (F2: every money transaction) |
| `capture_log` | `id bigserial`; `at`; `character_id`; `instance_id`; `species_id`; `shiny bool`; `ball_type int`; `chance real`, `roll real` | Insert only (F15: the roll is logged) |

### 4. Left to their own milestones (the chapter lists them; M5 does not create them)
`premium_ledger` and `entitlements` (diamonds, VIP: F2, F16), `quests` (M6), `friends` and `friend_requests` (M8),
`guilds`, `stalls`, `houses`, `eggs`, `achievements`, `seasons` (M8 and after), `bans` (M10, with the staff tools).

### 5. Functions
| Function | Called by | Does |
|---|---|---|
| `characters-list`, `characters-create` | client | list; create with every rule checked on the server (name, filter, slots, catalog ids) |
| `play-request` | client | drops the account's earlier session, picks a server, writes a ticket |
| `ticket-redeem` | server | marks the ticket used; returns the character id or a refusal |
| `character-load` | server | the character with its creatures, items, mail and records |
| `character-save` | server | the dirty parts, with the `version` the server knows; refused and logged on a mismatch |
| `capture-commit`, `evolve-commit` | server | the instant saves: the creature row, the ball spent and the log line in one transaction |
| `server-heartbeat` | server | players, tick, liveness |
| `account-delete` | client | removes the account, anonymizes the logs (LGPD) |
Every server call carries an idempotency key. Operations with two owners (trade, later) are SQL functions that lock
the rows.

### 6. When it is saved
Autosave every 2 to 5 minutes (dirty parts only); everything on logout, region change and a dropped client; at once on
capture, evolution, trade and expensive purchases.

## Alternatives considered
| Alternative | Why not |
|---|---|
| The game server holds `service_role` and calls the REST API of the tables directly (the old Vol. 3) | The master key would sit on every game machine and the rules would be spread in game code; one leak exposes the whole database |
| A creature or an item as one JSON document | Trade would rewrite documents instead of changing an owner; no simple query over the world's creatures |
| The index (`dex`) as rows | It never changes owner and is read whole; a jsonb block on the character is enough (the chapter's rule) |
| The user's token instead of a ticket at the game server | The token is good for everything and lasts; a ticket is disposable and tied to one server |
| Also Google / Discord login on day one | The user decided e-mail and password only (ADR-025 §7) |

## Consequences
- **Positive:** every record already in code maps to one row; a crash never loses a capture; the same container
  model serves the depot, the mail and, later, trade and stalls.
- **Negative / costs:** the Edge Functions are a second codebase (TypeScript) with their own tests; every new saved
  field is a migration plus a function change.
- **Follow-ups:** the user names the development project and sets the secrets in the dashboard (M5, first step);
  `docs/gdd/login.md` documents the flow when it is built; backups before the first outside player; the tables of §4
  with their milestones; the questions in the README (name rules, how many worlds, how long a deleted name is held).

## Applied on 2026-10-11 (development project `<id-do-projeto>`, through the Supabase MCP)
- The project was empty (no table, no migration). Six migrations applied in order
  (`Backend/supabase/migrations/2026101000{01..06}00_*.sql`): 14 tables, **every one with RLS and at least one
  policy**. The tables a client never touches have one explicit policy that denies `anon` and `authenticated`.
- **Changed from the table above:**
  - `creatures.equipped_moves` is **jsonb (a list)**, with no fixed length in the schema: the bar went from six to
    eight moves and may change again without a migration.
  - `worlds.max_characters` defaults to **3** (the user's number for now).
  - `pt_delete_character`: the row stays (the logs point at it), the name goes to `reserved_names` for 30 days.
  - A trigger on `auth.users` creates the `accounts` row.
- **The four doors are database functions, not Edge Functions (PROVISIONAL).** The session could apply SQL but not
  deploy functions. `characters_list` (security invoker: RLS is enough), `characters_create`, `characters_delete`,
  `play_request` (security definer, the caller is always `auth.uid()`, granted to `authenticated` only) and
  `ticket_redeem` (security definer, granted to `anon` only, and it needs the server's own secret, checked against the
  stored hash with `pgcrypto`). The rules live in the `pt_*` functions, which no client role may execute; an Edge
  Function, when one exists, only forwards to them.
- **Security advisor after the last migration:** no table without RLS, no table without a policy, no mutable search
  path. Five warnings, all of one kind and intended: the doors are `SECURITY DEFINER` functions a client role may
  execute ([lint 0028](https://supabase.com/docs/guides/database/database-linter?lint=0028_anon_security_definer_function_executable)
  for `ticket_redeem`, [lint 0029](https://supabase.com/docs/guides/database/database-linter?lint=0029_authenticated_security_definer_function_executable)
  for the other three after `characters_list` became invoker). Moving them behind Edge Functions clears them.
- **Tests** (`Backend/supabase/tests/m5_accounts_test.sql`, one block that ends in an exception so nothing is kept):
  **35 passed, 0 failed**: the account row, create and list, a duplicate name in another case, seven bad names and an
  accented one, the fourth character refused, delete frees the slot and holds the name 30 days (and frees it after),
  RLS (another account's rows unseen, no direct insert or update, the inner functions and the server tables closed,
  no deleting someone else's character), the ticket (wrong secret, right secret, twice, expired, not callable by a
  signed-in user), one session per account, the insert-only log.
- Not done: `character-load`, `character-save`, `capture-commit`, the heartbeat, `account-delete`; the Unreal side
  (`PTOnline`, the screens, the ticket in `PreLogin`).

## The game server's doors (2026-10-13, migration `20261013000700`)
- A server proves itself with its own secret in every call, as in `ticket_redeem`: `server_register_dev`,
  `server_heartbeat`, `character_load`, `character_save`, `session_end`. They are database functions (definer, callable
  with the publishable key, useless without a server's secret); an Edge Function would only pass the call on.
- **A development server registers itself**, only on a world with `worlds.dev_registration` (true on world 1 of the
  development project, false by default). Its secret is made on first run and kept in `Saved/PTOnline/`. Anyone with the
  publishable key could register a server on that world: accepted for development, never for a world with real players
  (a real server gets its row and its secret from whoever runs the machines, M10).
- **`character_load` and `character_save` need the character's session to be on that server** (the ticket was redeemed
  there). `character_save` writes only when the stored `version` is the one sent and answers with the next; it replaces
  the character's creatures and items in the same transaction. A part that is not sent is kept.
- **The record travels whole:** `creatures.data` and `items.data` (jsonb) hold the game's record as the game writes it,
  so a new field of `FPTCreatureInstance` needs no migration. The typed columns the site and the logs query (species,
  shiny, nickname, place, slot, item id, count) are written next to it; the other typed columns of the first design
  stay at their defaults until something reads them.
- **One session per account, in the game:** the heartbeat's answer is the list of characters whose session is still on
  this server; a player missing from it is kicked, and its save would be refused anyway (`no_session`).
- **When it is saved:** a change of the team or the depot within half a second (`SaveSoonDelay`), the rest every
  `AutosaveSeconds` when it changed, and at logout. Not saved yet: system mail, the per-character chest records.
