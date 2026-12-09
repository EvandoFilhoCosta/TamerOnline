# Guilds, mail between players and the level ranking (2026-10-19, night items 22 to 24)

Backend (migrations `20261019001400_guilds.sql`, `20261019001500_mail_ranking.sql`, applied to the
development project; test `Backend/supabase/tests/m9_guilds_mail_world_test.sql`, 22 checks). The game's calls are in
`UPTOnlineSubsystem` (2026-10-20: `FetchGuild`, `CreateGuild`, `InviteToGuild`, `AnswerGuild`, `LeaveGuild`, `KickFromGuild`, `SetGuildRank`, `FetchRanking`, `FetchMail`, `MarkMailRead`, for the character that went to play; parsers checked by `PT.Online.Guilds.Answers`). The screens (canvas 8.6, 9.5, 10.1, 10.2) wait for the owner's review. Every client door takes the account from the token; the character must be one of its own.

## Guilds
| Rule | Value |
|---|---|
| Name | 3 to 20 characters, unique per world (any case) |
| Tag | 2 to 4 characters, shown in upper case, unique per world |
| Members | at most 50; a character is in one guild at most |
| Ranks | leader (one), officer, member |
| Invite | leader and officers, by name; it waits 7 days |
| Remove | leader and officers remove members; only the leader removes officers |
| Ranks change | only the leader names officers, takes it back or hands the lead (then becomes an officer) |
| Leaving | a leader who leaves hands the lead to the oldest officer, else the oldest member; the last one out ends the guild |
| Doors | `guild_create`, `guild_invite`, `guild_answer`, `guild_leave`, `guild_kick`, `guild_set_rank`, `guild_mine` |

The guild's chat is the game server's (a channel like the party's), not the backend's.

## Mail between players
| Rule | Value |
|---|---|
| What | subject 1 to 40, body up to 500, money, items (a list of item id and count) |
| Sending | only the game server (`mail_send_for_server`), after it took the money and items out of the sender |
| Receiving | `mail_inbox` (the newest 100), `mail_read` |
| Taking | only the game server (`mail_take_for_server`), once, for a character in its session; it grants what returns |
| Limits | 100 mails waiting per inbox; a mail expires after 30 days |

## Level ranking
`ranking_levels(world, limit)`: by trainer level, then experience, then name; at most 100 lines; the guild's tag beside
the name. Deleted characters never appear.

## The world's Ancient steps (night item 20)
`world_steps` (twelve per world, `docs/gdd/ilha-ancestrais.md`): a game server records a kill once
(`world_step_killed`, server door); the next step is born `next_after_days` later; players read the open islands
(`world_islands`).

## Provisional screens (2026-10-21, canvas 8.6 / 9.5 / 10.1 / 10.2)
`UPTCommunityWidget` opens from Start > Social (Mail, Ranking, Find guild, Guild; LB/RB opens this navigation on a
controller). Full-screen panel lifecycle, close X, controller list navigation and the existing on-screen keyboard.
Player-authored names, subjects and bodies use culture-invariant text; labels have English and pt-BR String Table lines.
- Mail: selectable inbox, read marking, take attachments; compose by character name, subject, multiline body, integer
  coins and selectable unbound bag/backpack stacks. Server `MailSend` / `MailTake`; drafts survive refusals.
- Ranking: trainer level top 100, first three repeated on the left, own row in gold; outside-top-100 notice rather than
  inventing an own position. No other ranking categories have a backend door yet.
- Finder: name/tag search filters received invitations, accept/decline and create with name/tag. **No public directory
  door exists** in the supplied migrations, so public discovery, recruitment filters and applications remain pending.
  No invented creation fee or trainer-level restriction: the existing door decides what is allowed.
- Guild: overview, members/ranks/presence/points, invite, kick, promote/demote/hand leadership, leave (confirmations),
  XP/level and coin donation tiers from `UPTGuildSettings`, today's counts and the top three donations of the last 7 days.
  Boss and shop have "em breve" places awaiting the owner's design. Diamond gifts and level rewards remain pending.
No backend: all four screens report the offline service and close normally. Battery steps `MailScreen`, `RankingScreen`,
`GuildFinderScreen`, `GuildScreen`, `MailExchange` cover lifecycle and two-bot offline exchange refusal without wallet or
inventory changes. Shots adds `correio.png`, `ranking.png`, `guilda_busca.png`, `guilda.png` (offline session).
The screens are provisional: shared two-column layout, no portrait/crest art, activity feed, exact podium, recruitment
cards or designed level-perk illustrations. Existing migration `20261021001900_mail_guild_once.sql` and
`Backend/supabase/tests/m12_mail_guild_once_test.sql` own the already implemented exchange system; no new migration is needed.
