-- M5, ADR-026 section 3 (1 of 4): accounts, worlds, characters, reserved names.
-- Applied to the development project (<id-do-projeto>) on 2026-10-10 through the Supabase MCP.
-- Every table has RLS on. A client role only ever SELECTs its own rows of accounts and characters, and the list of
-- worlds; every write comes from the Edge Functions (service_role bypasses RLS and lives only inside Supabase).

create table public.accounts (
    id uuid primary key references auth.users (id) on delete cascade,
    staff_role smallint not null default 0 check (staff_role between 0 and 4),
    news_opt_in boolean not null default false,
    news_opt_in_at timestamptz,
    created_at timestamptz not null default now(),
    deleted_at timestamptz
);
comment on table public.accounts is 'One per Supabase Auth user. staff_role follows EPTStaffRole (0 None .. 4 GOD) and is set by the server side only.';

alter table public.accounts enable row level security;
create policy accounts_select_own on public.accounts
    for select to authenticated
    using (id = (select auth.uid()));

create table public.worlds (
    id smallint primary key,
    name text not null unique,
    state smallint not null default 0 check (state between 0 and 2),
    max_characters smallint not null default 3 check (max_characters between 1 and 20)
);
comment on table public.worlds is 'A world is a full copy of the game with its own economy (F1). state: 0 open, 1 full, 2 maintenance.';

alter table public.worlds enable row level security;
create policy worlds_select_all on public.worlds
    for select to authenticated
    using (true);

create table public.characters (
    id uuid primary key default gen_random_uuid(),
    account_id uuid not null references public.accounts (id) on delete cascade,
    world_id smallint not null references public.worlds (id),
    name text not null check (char_length(name) between 3 and 16),
    body smallint not null default 0,
    appearance jsonb not null default '{}'::jsonb,
    trainer_level integer not null default 1 check (trainer_level between 1 and 99),
    trainer_xp bigint not null default 0 check (trainer_xp >= 0),
    money bigint not null default 0 check (money >= 0),
    region text not null default '',
    pos_x real not null default 0,
    pos_y real not null default 0,
    pos_z real not null default 0,
    respawn_region text not null default '',
    respawn_x real not null default 0,
    respawn_y real not null default 0,
    respawn_z real not null default 0,
    dex jsonb not null default '[]'::jsonb,
    flags jsonb not null default '{}'::jsonb,
    version integer not null default 0,
    created_at timestamptz not null default now(),
    last_played_at timestamptz,
    deleted_at timestamptz
);
comment on table public.characters is 'A character of an account in a world. money is the int64 wallet (F2). version is the optimistic save version (contas.md section 7).';

-- A name is unique in its world among the living characters (case-insensitive).
create unique index characters_world_name_alive on public.characters (world_id, lower(name)) where deleted_at is null;
create index characters_account_world on public.characters (account_id, world_id) where deleted_at is null;

alter table public.characters enable row level security;
create policy characters_select_own on public.characters
    for select to authenticated
    using (account_id = (select auth.uid()));

create table public.reserved_names (
    world_id smallint not null references public.worlds (id),
    name text not null,
    until timestamptz not null,
    primary key (world_id, name)
);
comment on table public.reserved_names is 'The lower-cased name of a deleted character, held until the date. Server side only.';

alter table public.reserved_names enable row level security;
-- Explicit: no client role reads or writes it (the functions do).
create policy reserved_names_no_client on public.reserved_names
    for all to anon, authenticated
    using (false) with check (false);
