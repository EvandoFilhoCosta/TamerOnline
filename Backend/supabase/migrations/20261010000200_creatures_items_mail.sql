-- M5, ADR-026 section 3 (2 of 4): what a character owns.
-- Applied to the development project (<id-do-projeto>) on 2026-10-10 through the Supabase MCP.
-- One row per record of the game (FPTCreatureInstance, FPTItemInstance): the ids are created on the game server, so a
-- repeated save can't duplicate. Every table has one explicit policy that denies the client roles: only the game API
-- reads and writes them.

create table public.creatures (
    instance_id uuid primary key,
    owner_character_id uuid not null references public.characters (id) on delete cascade,
    place smallint not null check (place in (0, 1)),
    slot smallint not null check (slot >= 0),
    species_id smallint not null check (species_id > 0),
    form_id smallint not null default 0,
    skin_id smallint not null default 0,
    nickname text not null default '',
    hp real not null default 0 check (hp >= 0),
    mp real not null default 0 check (mp >= 0),
    shiny boolean not null default false,
    gender smallint not null default 0,
    potential smallint[] not null default '{}',
    enhancement smallint[] not null default '{}',
    equipped_moves jsonb not null default '[]'::jsonb check (jsonb_typeof(equipped_moves) = 'array'),
    taught_moves smallint[] not null default '{}',
    move_progress jsonb not null default '[]'::jsonb,
    bonus_move_points smallint not null default 0 check (bonus_move_points >= 0),
    held_item_id integer not null default 0,
    mega_stone_id integer not null default 0,
    origin smallint not null default 0,
    original_trainer_id uuid,
    caught_at timestamptz,
    ball_type integer not null default 0,
    binding smallint not null default 0,
    updated_at timestamptz not null default now(),
    unique (owner_character_id, place, slot) deferrable initially deferred
);
comment on table public.creatures is 'place: 0 team, 1 creature depot. hp and mp are on the record''s own scale (equipe.md section 7). An evolution updates species_id on the same row. equipped_moves is a list of move ids, one per slot of the bar (eight today): no fixed length in the schema.';
create index creatures_species_shiny on public.creatures (species_id) where shiny;

alter table public.creatures enable row level security;
create policy creatures_no_client on public.creatures
    for all to anon, authenticated
    using (false) with check (false);

create table public.items (
    instance_id uuid primary key,
    owner_character_id uuid references public.characters (id) on delete cascade,
    owner_account_id uuid references public.accounts (id) on delete cascade,
    item_id integer not null check (item_id > 0),
    count integer not null check (count > 0),
    binding smallint not null default 0,
    container_kind smallint not null check (container_kind between 0 and 3),
    parent_id uuid,
    slot integer not null default -1,
    updated_at timestamptz not null default now(),
    check (owner_character_id is not null or owner_account_id is not null)
);
comment on table public.items is 'container_kind follows EPTContainerKind: 0 bag, 1 backpack, 2 depot, 3 mail. parent_id: the backpack item or the mail it sits in.';
create index items_owner_character on public.items (owner_character_id);
create index items_parent on public.items (parent_id) where parent_id is not null;

alter table public.items enable row level security;
create policy items_no_client on public.items
    for all to anon, authenticated
    using (false) with check (false);

create table public.mail (
    id uuid primary key,
    character_id uuid not null references public.characters (id) on delete cascade,
    kind smallint not null default 0,
    subject_key text not null default '',
    body_args jsonb not null default '{}'::jsonb,
    money bigint not null default 0 check (money >= 0),
    sent_at timestamptz not null default now(),
    expires_at timestamptz,
    claimed_at timestamptz
);
comment on table public.mail is 'System mail (F4). Its items are rows of public.items with container_kind 3 and parent_id = mail.id (custody).';
create index mail_character on public.mail (character_id);

alter table public.mail enable row level security;
create policy mail_no_client on public.mail
    for all to anon, authenticated
    using (false) with check (false);

create table public.interaction_records (
    character_id uuid not null references public.characters (id) on delete cascade,
    record_id text not null,
    at timestamptz not null default now(),
    primary key (character_id, record_id)
);
comment on table public.interaction_records is 'Per-character records with a stable id (a quest chest, a choice group; interacao.md section 7).';

alter table public.interaction_records enable row level security;
create policy interaction_records_no_client on public.interaction_records
    for all to anon, authenticated
    using (false) with check (false);
