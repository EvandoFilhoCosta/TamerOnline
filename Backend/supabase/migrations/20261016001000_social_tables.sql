-- Social, first part (2026-10-16): account friends and blocks, character parties, and retained chat.
-- Every table has RLS on and explicitly denies client roles. Clients write and read only through the doors of the
-- next two migrations (social_rules, social_doors).

create table public.friend_requests (
    id uuid primary key default gen_random_uuid(),
    sender_account_id uuid not null references public.accounts (id) on delete cascade,
    target_account_id uuid not null references public.accounts (id) on delete cascade,
    world_id smallint not null references public.worlds (id),
    state smallint not null default 0 check (state between 0 and 3),
    created_at timestamptz not null default now(),
    answered_at timestamptz,
    check (sender_account_id <> target_account_id)
);
comment on table public.friend_requests is 'Account friend requests. state: 0 pending, 1 accepted, 2 declined, 3 cancelled by a block.';
create unique index friend_requests_pair_pending on public.friend_requests (sender_account_id, target_account_id) where state = 0;
create index friend_requests_sender on public.friend_requests (sender_account_id);
create index friend_requests_target_state on public.friend_requests (target_account_id, state, created_at);
create index friend_requests_world on public.friend_requests (world_id);
alter table public.friend_requests enable row level security;
create policy friend_requests_no_client on public.friend_requests
    for all to anon, authenticated
    using (false) with check (false);

create table public.friends (
    account_low uuid not null references public.accounts (id) on delete cascade,
    account_high uuid not null references public.accounts (id) on delete cascade,
    since timestamptz not null default now(),
    primary key (account_low, account_high),
    check (account_low < account_high)
);
comment on table public.friends is 'One unordered account friendship, shared by all characters. Each account may have at most 100.';
create index friends_account_high on public.friends (account_high, account_low);
alter table public.friends enable row level security;
create policy friends_no_client on public.friends
    for all to anon, authenticated
    using (false) with check (false);

create table public.blocks (
    blocker_account_id uuid not null references public.accounts (id) on delete cascade,
    blocked_account_id uuid not null references public.accounts (id) on delete cascade,
    created_at timestamptz not null default now(),
    primary key (blocker_account_id, blocked_account_id),
    check (blocker_account_id <> blocked_account_id)
);
comment on table public.blocks is 'Account-wide block list. A block in either direction prevents friend requests and whispers.';
create index blocks_blocked on public.blocks (blocked_account_id, blocker_account_id);
alter table public.blocks enable row level security;
create policy blocks_no_client on public.blocks
    for all to anon, authenticated
    using (false) with check (false);

create table public.parties (
    id uuid primary key default gen_random_uuid(),
    world_id smallint not null references public.worlds (id),
    leader_character_id uuid not null references public.characters (id) on delete cascade,
    created_at timestamptz not null default now()
);
comment on table public.parties is 'A temporary group of at most four living characters of one world.';
create index parties_world on public.parties (world_id);
create index parties_leader on public.parties (leader_character_id);
alter table public.parties enable row level security;
create policy parties_no_client on public.parties
    for all to anon, authenticated
    using (false) with check (false);

create table public.party_members (
    party_id uuid not null references public.parties (id) on delete cascade,
    character_id uuid not null references public.characters (id) on delete cascade,
    joined_at timestamptz not null default now(),
    primary key (party_id, character_id),
    unique (character_id)
);
comment on table public.party_members is 'Current party membership. joined_at also chooses the next leader and limits visible history.';
alter table public.party_members enable row level security;
create policy party_members_no_client on public.party_members
    for all to anon, authenticated
    using (false) with check (false);

create table public.party_invites (
    id uuid primary key default gen_random_uuid(),
    party_id uuid not null references public.parties (id) on delete cascade,
    inviter_character_id uuid not null references public.characters (id) on delete cascade,
    target_character_id uuid not null references public.characters (id) on delete cascade,
    state smallint not null default 0 check (state between 0 and 2),
    created_at timestamptz not null default now(),
    expires_at timestamptz not null default now() + interval '5 minutes',
    answered_at timestamptz,
    check (inviter_character_id <> target_character_id)
);
comment on table public.party_invites is 'Five-minute party invites. state: 0 pending, 1 accepted, 2 declined.';
create unique index party_invites_target_pending on public.party_invites (target_character_id) where state = 0;
create index party_invites_party on public.party_invites (party_id, state);
create index party_invites_inviter on public.party_invites (inviter_character_id);
create index party_invites_target on public.party_invites (target_character_id);
alter table public.party_invites enable row level security;
create policy party_invites_no_client on public.party_invites
    for all to anon, authenticated
    using (false) with check (false);

create table public.chat_messages (
    id bigint generated always as identity primary key,
    created_at timestamptz not null default now(),
    world_id smallint not null references public.worlds (id),
    sender_character_id uuid not null references public.characters (id) on delete cascade,
    channel text not null check (channel in ('world', 'party', 'whisper')),
    party_id uuid,
    target_account_id uuid references public.accounts (id) on delete cascade,
    text text not null check (char_length(text) between 1 and 200),
    check ((channel = 'party') = (party_id is not null)),
    check ((channel = 'whisper') = (target_account_id is not null))
);
comment on table public.chat_messages is 'World, party and whisper moderation history, retained for seven days. Local chat is never stored.';
create index chat_messages_world_recent on public.chat_messages (world_id, created_at desc) where channel = 'world';
create index chat_messages_world on public.chat_messages (world_id);
create index chat_messages_sender_rate on public.chat_messages (sender_character_id, channel, created_at desc);
create index chat_messages_party_recent on public.chat_messages (party_id, created_at desc) where channel = 'party';
create index chat_messages_target_recent on public.chat_messages (target_account_id, world_id, created_at desc) where channel = 'whisper';
alter table public.chat_messages enable row level security;
create policy chat_messages_no_client on public.chat_messages
    for all to anon, authenticated
    using (false) with check (false);
