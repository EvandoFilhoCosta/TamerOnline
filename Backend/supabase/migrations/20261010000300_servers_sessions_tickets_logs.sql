-- M5, ADR-026 section 3 (3 of 4): the registry, the one session per account, the single-use tickets, idempotency and the
-- two insert-only logs. Each has one explicit policy that denies the client roles.
-- Applied to the development project (<id-do-projeto>) on 2026-10-10 through the Supabase MCP.

create table public.servers (
    id uuid primary key default gen_random_uuid(),
    world_id smallint not null references public.worlds (id),
    region text not null,
    channel smallint not null default 1,
    address text not null,
    secret_hash text not null,
    players integer not null default 0 check (players >= 0),
    tick_ms real not null default 0,
    last_heartbeat timestamptz
);
comment on table public.servers is 'A region server. Only the hash of its secret is stored; the secret itself is an environment variable of that machine.';
alter table public.servers enable row level security;
create policy servers_no_client on public.servers
    for all to anon, authenticated
    using (false) with check (false);

create table public.sessions (
    account_id uuid primary key references public.accounts (id) on delete cascade,
    character_id uuid not null references public.characters (id) on delete cascade,
    server_id uuid not null references public.servers (id),
    started_at timestamptz not null default now(),
    last_seen_at timestamptz not null default now()
);
comment on table public.sessions is 'The primary key is the account: one session per account (contas.md section 4).';
alter table public.sessions enable row level security;
create policy sessions_no_client on public.sessions
    for all to anon, authenticated
    using (false) with check (false);

create table public.play_tickets (
    id uuid primary key default gen_random_uuid(),
    character_id uuid not null references public.characters (id) on delete cascade,
    server_id uuid not null references public.servers (id),
    expires_at timestamptz not null,
    redeemed_at timestamptz
);
comment on table public.play_tickets is 'One character, one server, 60 seconds, once.';
alter table public.play_tickets enable row level security;
create policy play_tickets_no_client on public.play_tickets
    for all to anon, authenticated
    using (false) with check (false);

create table public.idempotency_keys (
    key uuid primary key,
    server_id uuid references public.servers (id),
    at timestamptz not null default now(),
    result jsonb not null default '{}'::jsonb
);
alter table public.idempotency_keys enable row level security;
create policy idempotency_keys_no_client on public.idempotency_keys
    for all to anon, authenticated
    using (false) with check (false);

create table public.economy_log (
    id bigint generated always as identity primary key,
    at timestamptz not null default now(),
    character_id uuid,
    reason text not null,
    money_delta bigint not null default 0,
    item_id integer not null default 0,
    item_count integer not null default 0,
    other_character_id uuid,
    request_key uuid
);
comment on table public.economy_log is 'Insert only (F2). No foreign keys: a deleted account leaves its lines, anonymized by account-delete.';
create index economy_log_character on public.economy_log (character_id, at);
alter table public.economy_log enable row level security;
create policy economy_log_no_client on public.economy_log
    for all to anon, authenticated
    using (false) with check (false);

create table public.capture_log (
    id bigint generated always as identity primary key,
    at timestamptz not null default now(),
    character_id uuid,
    instance_id uuid not null,
    species_id smallint not null,
    shiny boolean not null default false,
    ball_type integer not null default 0,
    chance real not null default 0,
    roll real not null default 0
);
comment on table public.capture_log is 'Insert only (F15): every capture with its chance and the number drawn.';
alter table public.capture_log enable row level security;
create policy capture_log_no_client on public.capture_log
    for all to anon, authenticated
    using (false) with check (false);

-- The logs are insert only even for the functions' own role: no update, no delete.
create function public.pt_forbid_change() returns trigger
    language plpgsql
    set search_path = ''
as $$
begin
    raise exception 'this table is insert only';
end;
$$;
create trigger economy_log_insert_only before update or delete on public.economy_log
    for each row execute function public.pt_forbid_change();
create trigger capture_log_insert_only before update or delete on public.capture_log
    for each row execute function public.pt_forbid_change();
