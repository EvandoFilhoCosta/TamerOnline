> **Reviewed on 2026-10-12, applied on 2026-10-13** to the development project: `migrations/20261016001000_social_tables.sql`, `20261016001100_social_rules.sql`, `20261016001200_social_doors.sql`. Two doors were added in the review: `friend_requests_list` and `party_invites_list` (what the Invites screen shows). The security advisor lists the new doors only as what they are: functions a signed-in player (or a game server with its secret) may call.

# Social, first part: friends, parties and chat

Status: **applied to the development project** (tables, rules, doors; `tests/m8_social_test.sql`: 29 checks pass). This first part defines the database records and doors. Local chat and the profanity filter
are deliberately outside this draft.

## 1. Friends

A friend request is an invitation from one account to another account. The target is found by the name of one living
character in the selected world, but the relationship belongs to the two accounts.

| State | Meaning |
|---|---|
| Pending | The target account has not answered yet |
| Accepted | The accounts became friends |
| Declined | The target refused the request |
| Cancelled | A block made the pending request invalid |

- Friends are **per account**, shared by all its characters. The selected world supplies character names and presence;
  this avoids adding the same player once for every character.
- One account may have at most 100 friends.
- A request to oneself, a duplicate pending request and a request between existing friends are refused.
- Only the target account may accept or decline a pending request.
- Removing a friend removes the relationship for both accounts. It does not block either account.

## 2. Block list

- A block belongs to the account and applies in every world.
- A block in either direction prevents friend requests and whispers.
- Adding a block removes an existing friendship and cancels pending requests between the two accounts.
- A block does not silently remove a character from a party already in progress. Party moderation stays with its
  leader.

## 3. Party

A party is a temporary group of characters in the same world.

| Rule | Result |
|---|---|
| Create | The creating character becomes the leader and first member |
| Invite | Only the leader may invite a living character of the same world |
| Accept | The invited character joins if the invite is pending, not expired and the party still has room |
| Decline | The invite is closed without joining |
| Leave | A member leaves; if it was the leader, the longest-standing remaining member becomes leader |
| Drop off | Whoever leaves the game leaves the party (a place opens for someone else) and is invited again after coming back; a leader who drops off hands the lead to a **random** member and the party goes on (the owner, 19/10) |
| Kick | Only the leader may remove another member |
| Size | A party has at most 4 members |
| End | The party ends when its last member leaves |

An invite lasts five minutes. A character may belong to only one party at a time.

## 4. Chat

| Channel | Delivery and storage | Rate limit |
|---|---|---|
| Local / say | The game server delivers it nearby. It never reaches or stays in the database | Set by the game server |
| World | All characters of the sender's world; stored for 7 days | 1 message every 2 seconds |
| Party | Current party members; stored for 7 days | 5 messages per 10 seconds |
| Whisper | One target account, found by a character name in the same world; stored for 7 days | 5 messages per 10 seconds |

- A stored message has 1 to 200 characters after trimming its ends.
- Recent history returns at most 50 messages and never returns messages older than 7 days.
- A party member sees party messages only from the time that character joined the current party.
- A profanity filter is a later step. This draft does not pretend that storage checks replace one.

## 5. Trust boundary

| Actor | Does |
|---|---|
| Game server | Delivers local / say; decides who is nearby; calls the server-only party-member lookup; runs the old-chat purge through a trusted scheduled backend job |
| Authenticated client | Calls only the public friend, block, party and stored-chat doors for its own account and characters |
| Database doors | Resolve names, verify ownership, enforce blocks, party membership, limits, rate limits and retention visibility |
| Client directly | Never selects or writes a social table and never calls an inner `pt_*` function |

Every write goes through a `security definer` door. A client token is never accepted as an account id argument; the
door takes the account from `auth.uid()`.

## 6. Open questions

- Should a block immediately remove both players from a shared party?
- Should party invites expire after a different interval from five minutes?
- Should world chat use one global channel per world or the server registry's numbered channels?
- Should whisper history follow the account across its characters or stay with the sending and receiving characters?
- Which moderation roles may search the retained seven-day chat outside the player doors?
- What languages and replacement rules will the later profanity filter use?

## 7. What the game does today (2026-10-13)

| Part | Where it lives | State |
|---|---|---|
| Chat: nearby, world, party, private | The game server (`UPTSocialSubsystem`), in memory; nothing is stored | Built. "World" is everyone on this game server until the stored channel exists |
| Party of four | The game server (`FPTPartyBook`); an invite waits `InviteSeconds` (60 s, shorter than the database's five minutes: a card on screen should not wait that long) | Built: invite, answer, leave, remove. The experience of a defeat is split in equal parts among the members within `ShareRadius` (40 m) of it. Loot is not shared yet |
| Chat box and invite card | `UPTChatWidget` | Built |
| Social panel | `UPTSocialWidget`, opened by the Start menu's Social tile | Three tabs: Party (members, invite by name, hand the lead, remove, leave), Near you (invite, add friend), Friends (requests, friends, remove; `UPTOnlineSubsystem` on the backend's doors, never run against the backend yet). No guild tab |
| Friends, blocks, stored history | The database | Applied and tested in SQL; the game does not call the doors yet |

Commands of the chat box until the group panel exists: `/p Name text`, `/invite Name`, `/kick Name`, `/leave`.
Enter puts the cursor in the box (a focus of the UI, not an input action; the gamepad opens no chat yet).

## Megaphones (2026-10-20, night item 39, ui.md 2.8; PROVISIONAL)
Two of the canvas's four kinds (the gold and the legendary wait for diamonds and the season pass), sold at the Mart:
the **megaphone** (item 7, 50 coins) puts a highlighted line in every player's chat ("[Announcement] Name:", channel
`Announce`, every tab, 60 letters); the **region megaphone** (item 8, 500 coins) shows a ribbon on top for the players of
the sender's region for 8 s, one after another (`EPTAnnounceKind::Player`, 90 letters). Only through
`Net.Action.Announce` (`APTPlayerController::ServerAnnounce`) and the pure `PTMegaphone::Check`: no links, phones or the
blocked words, one announcement every 2 minutes; every "no" is an honest notice and spends nothing. Numbers in
`[/Script/PTGameplay.PTMegaphoneSettings]`. Until the compose screen is built it is typed in the chat:
`/shout <text>` and `/announce <text>`.

## Guild chat (2026-10-20, night item 14)
- A channel of its own, `EPTChatChannel::Guild` ("/g text" in the box, a Guild tab): the line reaches the members of the
  same guild on this game server. The guild is `APTPlayerState::GetGuildId`, set when a character joins from the
  backend door `guild_members_for_server` (PTOnline, `PTServerBackend::ParseGuildMember`) or, with no backend, by the
  staff command `PTSetGuild <id> <tag>` (`PTSetGuild none` = out). It is never saved by the game.
- A line from a character in no guild is answered `EPTSocialNotice::NotInGuild`.
- Not yet: a guild change made while playing (an invite accepted) reaches the game server only at the next join;
  the guild, mail and ranking screens.
- Guards: `PT.Online.Guilds.Answers`, battery `GuildChat` (6.5, two bots).

## Megaphones, three kinds (2026-10-20, the owner's answer)
- Simple (item 7, chat line, 60 letters), region (item 8, ribbon for the region, 8 s, 90), gold (item 9, a gold ribbon
  for the whole server, 12 s, 120: `bServerWide`). The gold one is meant to be sold for diamonds (none yet: provisional).
- From the bag: Announce... under a megaphone (and the grid card's action) opens the announcement box
  (`APTPlayerController::OpenMegaphoneCompose`, a conversation box with a text field): what it reaches, the letters,
  Announce or Cancel. The chat keeps /shout, /announce and /gold. The full canvas screen 2.8 (tier list, preview,
  crest and creature options) is a later polish.
