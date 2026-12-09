# Accounts, worlds and persistence (M5): the model, before any table exists

Status: **the tables and the four doors exist in the development project** (`<id-do-projeto>`, applied and
tested on 2026-10-11: ADR-026, last section). The doors are database functions for now, not Edge Functions. The
Unreal side has its first part (2026-10-12): `UPTOnlineSubsystem` (sign up, sign in, token renewal, worlds,
characters, create, delete, the ticket request) and the account screens (`UPTLoginWidget`, command `PTLogin`). Not yet:
entering the world with the ticket (`PreLogin`), the server's own registration, load and save. First draft 2026-10-07; completed on 2026-10-09 from Vol. 4 ch. 1 to 3. The tables and their columns are in
[ADR-026](../decisions/ADR-026-m5-accounts-and-tables.md). Sources: the chapters, foundations F1, F2, F3, F4, F5,
F14, F16, F17, and the records that already exist in code (`FPTCreatureInstance`, `FPTItemInstance`, the wallet, the
index, the appearance ids).

## 1. Rules for the backend work (the user's, 2026-10-07)
- The model is written here first; then SQL.
- **Every SQL statement also becomes a versioned migration** in `Backend/supabase/migrations/`, applied by the CLI.
  Never a change by hand in the dashboard.
- **Only the development project.** No production project is touched from a session.
- **RLS on every table**, with no exception; a table without a policy is a bug.
- **Never a secret in the repository** (CLAUDE.md). See §3 for who holds which key.
- The game server is the only writer of gameplay data (rule 1). A client never writes a creature, an item or money.

## 2. The architecture (Vol. 4 ch. 1)
```
[Game client]
  (1) e-mail + password ...............> [Supabase Auth]            -> the user's token
  (2) list / create character, "Play" .> [Edge Functions: gateway]  -> picks the server
        <... the server's address + a single-use ticket
  (3) connects with the ticket ........> [Dedicated server of the region (UE)]
                                            | game state in memory
                                            | (4) load / save / trade      (5) heartbeat
                                            v
                                         [Edge Functions: game API] -> [PostgreSQL]
```
| Rule | Why |
|---|---|
| The client holds only its own user token | Nothing secret inside the distributed game |
| Game data (team, bag, money) only travels dedicated server -> game API | The server is the truth; the database is its memory |
| The `service_role` key lives **only inside Supabase** (in the Edge Functions) | It is never in the game, the server or the repository |
| Each region server has **its own revocable secret** (an environment variable on that machine) | One leaks: revoke one, not the whole database |
| Operations with two owners (trade, mail, purchase) are **atomic SQL functions** | All of it happens, or none |

The hierarchy (F1): **account -> world -> character (up to 5 per world) -> region -> channel**. Only what belongs to
the account crosses worlds: diamonds, account-bound storage, friends and chat (those come with their milestones).

## 3. Who holds what
| Who | Holds | May do |
|---|---|---|
| Client | the anon key (public by design) and its own user token; "automatic login" keeps only the refresh token, protected by the operating system | log in; call `characters-list`, `characters-create`, `play-request` |
| Region server | its own server secret (environment variable, never in the repo) | call the game API: `ticket-redeem`, `character-load`, `character-save`, the instant saves, the heartbeat |
| Edge Functions | `service_role` (set in the Supabase dashboard) | read and write the tables |
| Nobody else | | |

**RLS:** every table has RLS on. The policies are "deny" for the client roles on every gameplay table; `accounts` and
`characters` let a user **select its own rows** (nothing else, no write). All writes come from Edge Functions.

## 4. Login and characters (Vol. 4 ch. 2)
1. **Login with e-mail and password** in Supabase Auth (ADR-025 §7: nothing else on day one; Google and Discord may
   come later). The client keeps the access token and the refresh token.
2. **World, then character:** the list of worlds (with how full each is and where the account already has
   characters), the up to 5 characters of that world, and creation: a name unique in the world (word filter; the
   name of a deleted character stays reserved for a while), body, starting outfit and colors, all validated in the
   Edge Function with the same catalog ids the game uses (`DA_PT_AppearanceCatalog`).
3. **"Play":** the gateway picks the server and returns its address and a **ticket**: valid for that character, on
   that server, for 60 seconds, once.
4. The client connects passing the ticket. In `APTGameMode::PreLogin` the server redeems it through the game API; an
   invalid one is refused **before any actor exists**.
5. The server loads the character and spawns it where it stopped.

- **Why a ticket and not the user's token:** the token is good for everything and lasts; the ticket is disposable
  and tied to one server.
- **One session per account:** logging in again drops the earlier session (which saves first). Two sessions of the
  same character are the classic item duplication.
- **Development without a backend:** PIE and the acceptance battery keep working offline. With no backend
  configured (`UPTOnlineSettings`, empty by default) `PreLogin` accepts the connection and the character is the
  in-memory one of today; the log says so. A Shipping build never takes that path.

## 5. What is saved (Vol. 4 ch. 3; the tables are in ADR-026)
| Entity | Holds | Shape |
|---|---|---|
| Account | the Auth user, staff role (F17), consent to the news list; later entitlements (F16) and the diamonds ledger (F2) | row |
| World | name, state, how many characters an account may have | row |
| Character | world, name, body, appearance ids, trainer level and XP, **money as bigint** (F2), position, region, respawn point, the index (`UPTDexComponent`), `version` | row + jsonb for purely personal blocks |
| Creature | one row per `FPTCreatureInstance` (`InstanceId`): owner, where (team / depot), slot, and every field of the record | row |
| Item | one row per `FPTItemInstance`: owner, its one container (`EPTContainerKind`, parent, slot), count, binding | row |
| Mail | system mails; their items are item rows whose container is the mail (custody) | row |
| Interaction record | character + stable id (a quest chest, a choice group; `interacao.md` §7) | row |
| Logs | every money transaction and every capture | insert only |
| Servers, sessions, tickets | the registry, the one session per account, the single-use tickets | row |

**Row or jsonb:** anything that can change owner is a row (creatures, items), so a trade is an `UPDATE` of the owner
inside a transaction and "how many shinies exist" is one line of SQL. Purely personal blocks (outfit colors, the
index, settings) may be jsonb.

## 6. When it is saved
| Moment | What |
|---|---|
| Every 2 to 5 minutes (autosave) | only what changed (marked dirty) |
| Logout, region change, the client dropping | everything of the character |
| At once | capture, trade, an expensive purchase, evolution (later: a house bought, furniture placed) |

The server keeps the state in memory; the database is the long-term memory. A crash loses at most a few minutes of XP,
never a shiny. The clock is the server's (F14).

## 7. The three guarantees against duplication
- **Optimistic version:** every save of a character sends the `version` the server knows; if the database has
  another, someone saved from outside (a double session): the save is refused and logged.
- **Atomic functions:** trade, purchase and transfer are SQL functions that lock the rows, check ownership and move
  everything at once.
- **Idempotency key:** every request of the server to the game API carries an id (`FGuid`, created on the server); a
  request repeated after a network failure is not executed twice.

## 8. Privacy (LGPD, the responsible minimum)
- Only what is needed is stored: the e-mail (in Supabase Auth) and character names. **Never a password** (Auth's job).
- A simple privacy policy; **deleting the account** is a function that removes the account and anonymizes the logs.
- Backups are configured before the first player who is not the user.

## 9. E-mail (the user sets the keys; this is only the place)
- **Account e-mails** (confirm, reset the password): Supabase Auth with **its own SMTP through Resend**. Settings go in
  the Supabase dashboard; the key lives there, never here.
- **News list, opt-in only:** Brevo. A checkbox at sign-up, stored as a consent with its date; unsubscribing must work
  without logging in.

## 10. The order of the work in M5 (nothing of this is started)
1. The user creates (or names) the **development** Supabase project; nothing is done before that.
2. Migrations of ADR-026, one file per group, RLS in the same file as the table.
3. Edge Functions with tests: `characters-list`, `characters-create`, `play-request`, `ticket-redeem`, then
   `character-load`, `character-save`, `capture-commit`.
4. Unreal: `PTOnline` (auth client, token renewal), the C++ bases of the login, world, character list and creation
   screens (only the ones the user reviewed on the canvas, `ui.md`), the ticket in `PreLogin`, one session per account.
5. Persistence: dirty marks on the components that already exist (team, depot, inventory, wallet, index,
   appearance), the autosave, the instant saves.
6. "Done when" (the chapters'): create an account and a character and enter with a ticket; a reused or expired
   ticket is refused; logging in on another PC drops the first session without losing anything; closing everything
   in the middle of a hunt and coming back finds everything in place; killing the server right after a capture
   leaves the creature in the database.

## 11. Decided for now (ADR-026; the user reviews)
- One Supabase project per environment (dev now, prod later), not schemas in one project.
- The tables follow Vol. 4 ch. 3; M5 creates only the ones its systems use (the rest come with their milestones).
- Creatures and items are rows with columns, not a JSON document.
- E-mail and password only.
- The dedicated server talks to the backend only through Edge Functions (REST from C++, `PTOnline`), never to the
  tables.

## 12. What runs today (2026-10-13)
- **The player:** the game opens on the login screen (standalone or packaged; `bStartAtLogin`), the session is
  remembered between runs (`Saved/PTOnline/Session.bin`, encrypted for the Windows user), "Play" asks for the ticket
  and travels to the server with it.
- **The server:** `UPTServerBackendSubsystem` registers the server, redeems the ticket in `PreLoginAsync`, loads the
  character and applies it before the body exists (`PTCharacterSnapshot::Apply`), saves and ends the session. The game
  reaches it only through `IPTPersistence` (`Framework/PTPersistence.h`).
- **Development:** `Tools\dev\Start-DevServer.bat` (the server, on `L_Starter`), then `Tools\dev\Play.bat` (the game).
  A player with no ticket (PIE, the battery) plays unsaved as before (`bRequireTicket=False`); in an unattended run the
  server never touches the backend unless it is started with `-PTBackend`.
- **The test:** `Tools\test\Run-OnlineSave.ps1` (needs a development account in `PT_LOGIN_EMAIL`, `PT_LOGIN_PASSWORD`,
  `PT_LOGIN_CHARACTER`).
- **In an `.ini`, a URL is quoted** (`ProjectUrl="https://..."`): unquoted, everything after `//` is dropped.

## 13. Format, mail, records, sessions, dropped connections (2026-10-14)
- **Format of the save:** `PTCharacterSnapshot::CurrentFormat` (2), stored in `characters.save_format`. Rules: a new
  field with a sensible default needs no new number; a change of meaning does, with its step in `FromLoadJson`; a save
  older than the build keeps loading for ever (the test `PT.Gameplay.Persistence.OldSaves` keeps one answer of every
  past format, never edited); a save newer than the build is refused.
- **Saved since format 2:** the system mail still waiting (`mail.data`; its items are ordinary item rows whose container
  is the mail) and the once-per-character records (`interaction_records`: "chest.<Map>.<Actor>"; only ever added).
- **One session per account:** between servers, the heartbeat (up to 30 s). On the same server, at once: the copy that
  is there is told why, saved and ended before the new one loads, so nothing is duplicated.
- **A dropped connection in combat:** the body stays `CombatLogoutLingerSeconds` (10 s). The save is the state at the
  moment the connection ended.
- **Login:** forgotten password and the confirmation e-mail again go through Supabase Auth (`recover`, `resend`);
  a password has 8 characters, a letter and a digit; five wrong passwords in a row make the game wait (30 s, growing
  to 5 min), on top of the backend's own limits. Whether a new account must confirm its e-mail is a switch of the
  Supabase panel (off in development, on in production: the user's).
