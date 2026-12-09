-- Night item 7 (2026-10-20): the Market's record and server doors (docs/gdd/mercado.md).
-- The game server escrows items and money before calling; these functions never edit the wallet or bag.

create table public.market_settings (
    singleton boolean primary key default true check (singleton),
    fee_percent int not null check (fee_percent between 0 and 100),
    max_listings_per_character int not null check (max_listings_per_character > 0),
    listing_days int not null check (listing_days > 0),
    max_price bigint not null check (max_price > 0)
);
insert into public.market_settings (fee_percent, max_listings_per_character, listing_days, max_price)
values (5, 10, 7, 999999999);
comment on table public.market_settings is 'One settings row; all balance numbers are PROVISIONAL. Owner-managed, no client access.';

create table public.market_listings (
    id uuid primary key default gen_random_uuid(),
    seller_character_id uuid not null references public.characters (id),
    item_id int not null,
    count int not null check (count > 0),
    price bigint not null check (price > 0),
    created_at timestamptz not null default now(),
    expires_at timestamptz not null,
    state text not null default 'open' check (state in ('open', 'sold', 'cancelled', 'expired')),
    buyer_character_id uuid references public.characters (id),
    sold_at timestamptz,
    check ((state = 'sold' and buyer_character_id is not null and sold_at is not null
            and buyer_character_id <> seller_character_id)
        or (state <> 'sold' and buyer_character_id is null and sold_at is null))
);
create index market_listings_open_item_price on public.market_listings (item_id, price, id) where state = 'open';
create index market_listings_open_price on public.market_listings (price, id) where state = 'open';
create index market_listings_open_seller on public.market_listings (seller_character_id) where state = 'open';
create index market_listings_open_expiry on public.market_listings (expires_at) where state = 'open';
comment on column public.market_listings.price is 'Price of the whole line, in wallet units (bigint).';

create table public.market_returns (
    id uuid primary key default gen_random_uuid(),
    character_id uuid not null references public.characters (id),
    kind text not null check (kind in ('money', 'item')),
    item_id int,
    count int,
    money bigint,
    reason text not null check (reason in ('sold', 'cancelled', 'expired')),
    created_at timestamptz not null default now(),
    collected_at timestamptz,
    check ((kind = 'money' and money is not null and money >= 0 and item_id is null and count is null)
        or (kind = 'item' and item_id is not null and count is not null and count > 0 and money is null)),
    check (kind <> 'money' or reason = 'sold')
);
create index market_returns_character on public.market_returns (character_id, created_at);
create index market_returns_uncollected on public.market_returns (character_id) where collected_at is null;
comment on table public.market_returns is 'Pending wallet or GrantItem deliveries; collect marks and returns rows atomically.';

alter table public.market_settings enable row level security;
alter table public.market_listings enable row level security;
alter table public.market_returns enable row level security;
create policy market_settings_no_client on public.market_settings
    for all to anon, authenticated using (false) with check (false);
create policy market_listings_select_open on public.market_listings
    for select to authenticated using (state = 'open' and expires_at > now());
create policy market_returns_select_own on public.market_returns
    for select to authenticated using (exists (
        select 1 from public.characters c
         where c.id = market_returns.character_id and c.account_id = (select auth.uid())
    ));
revoke all on table public.market_settings, public.market_listings, public.market_returns from public, anon, authenticated;
grant select on table public.market_listings, public.market_returns to authenticated;

-- Serialize listings for a seller on the character row so simultaneous requests cannot exceed the cap.
create function public.market_list(p_server uuid, p_secret text, p_character uuid, p_item_id int, p_count int, p_price bigint)
    returns uuid language plpgsql security definer set search_path = ''
as $$
declare
    v_settings public.market_settings%rowtype;
    v_listing uuid;
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    select * into strict v_settings from public.market_settings where singleton;
    if p_item_id is null or p_count is null or p_count <= 0 or p_price is null or p_price <= 0 then
        raise exception 'invalid_listing';
    end if;
    if p_price > v_settings.max_price then raise exception 'price_too_high'; end if;
    perform 1 from public.characters c where c.id = p_character and c.deleted_at is null for update;
    if not found then raise exception 'character_not_found'; end if;
    if (select count(*) from public.market_listings l where l.seller_character_id = p_character and l.state = 'open')
        >= v_settings.max_listings_per_character then raise exception 'listing_limit'; end if;
    insert into public.market_listings (seller_character_id, item_id, count, price, expires_at)
    values (p_character, p_item_id, p_count, p_price, now() + make_interval(days => v_settings.listing_days))
    returning id into v_listing;
    return v_listing;
end;
$$;

-- Lock before deciding: buy, cancel and expiry can settle a line only once.
create function public.market_buy(p_server uuid, p_secret text, p_buyer uuid, p_listing uuid)
    returns bigint language plpgsql security definer set search_path = ''
as $$
declare
    v_listing public.market_listings%rowtype;
    v_fee_percent int;
    v_fee bigint;
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    select l.* into v_listing from public.market_listings l where l.id = p_listing for update;
    if not found then raise exception 'listing_not_found'; end if;
    if v_listing.state <> 'open' or v_listing.expires_at <= clock_timestamp() then raise exception 'listing_not_open'; end if;
    if v_listing.seller_character_id = p_buyer then raise exception 'own_listing'; end if;
    if not exists (select 1 from public.characters c where c.id = p_buyer and c.deleted_at is null) then
        raise exception 'character_not_found';
    end if;
    select s.fee_percent into strict v_fee_percent from public.market_settings s where s.singleton;
    -- Numeric multiplication avoids bigint overflow if the owner raises max_price.
    v_fee := floor(v_listing.price::numeric * v_fee_percent / 100)::bigint;
    update public.market_listings set state = 'sold', buyer_character_id = p_buyer, sold_at = clock_timestamp()
     where id = p_listing;
    insert into public.market_returns (character_id, kind, money, reason)
    values (v_listing.seller_character_id, 'money', v_listing.price - v_fee, 'sold');
    insert into public.market_returns (character_id, kind, item_id, count, reason)
    values (p_buyer, 'item', v_listing.item_id, v_listing.count, 'sold');
    return v_listing.price;
end;
$$;

create function public.market_cancel(p_server uuid, p_secret text, p_character uuid, p_listing uuid)
    returns boolean language plpgsql security definer set search_path = ''
as $$
declare
    v_listing public.market_listings%rowtype;
begin
    if not public.pt_server_ok(p_server, p_secret) then return false; end if;
    select l.* into v_listing from public.market_listings l where l.id = p_listing for update;
    if not found then raise exception 'listing_not_found'; end if;
    if p_character is null or v_listing.seller_character_id <> p_character then raise exception 'not_seller'; end if;
    if v_listing.state <> 'open' then raise exception 'listing_not_open'; end if;
    update public.market_listings set state = 'cancelled' where id = p_listing;
    insert into public.market_returns (character_id, kind, item_id, count, reason)
    values (p_character, 'item', v_listing.item_id, v_listing.count, 'cancelled');
    return true;
end;
$$;

create function public.market_expire(p_server uuid, p_secret text)
    returns bigint language plpgsql security definer set search_path = ''
as $$
declare
    v_count bigint;
begin
    if not public.pt_server_ok(p_server, p_secret) then return 0; end if;
    with expired as (
        update public.market_listings set state = 'expired'
         where state = 'open' and expires_at <= clock_timestamp()
        returning seller_character_id, item_id, count
    )
    insert into public.market_returns (character_id, kind, item_id, count, reason)
    select e.seller_character_id, 'item', e.item_id, e.count, 'expired' from expired e;
    get diagnostics v_count = row_count;
    return v_count;
end;
$$;

-- UPDATE rechecks collected_at after waiting on a competing collector; no return is handed out twice.
create function public.market_collect(p_server uuid, p_secret text, p_character uuid)
    returns setof public.market_returns language plpgsql security definer set search_path = ''
as $$
begin
    if not public.pt_server_ok(p_server, p_secret) then return; end if;
    return query
        update public.market_returns r set collected_at = clock_timestamp()
         where r.character_id = p_character and r.collected_at is null
        returning r.*;
end;
$$;

create function public.market_search(p_server uuid, p_secret text, p_item_id int, p_limit int)
    returns setof public.market_listings language plpgsql stable security definer set search_path = ''
as $$
begin
    if not public.pt_server_ok(p_server, p_secret) then return; end if;
    return query
        select l.* from public.market_listings l
         where l.state = 'open' and l.expires_at > now() and (p_item_id is null or l.item_id = p_item_id)
         order by l.price, l.id
         limit least(greatest(coalesce(p_limit, 50), 1), 50);
end;
$$;

-- As with the guild server door, only anon calls these doors with a registered server's secret.
revoke execute on function public.market_list(uuid, text, uuid, int, int, bigint) from public, anon, authenticated;
revoke execute on function public.market_buy(uuid, text, uuid, uuid) from public, anon, authenticated;
revoke execute on function public.market_cancel(uuid, text, uuid, uuid) from public, anon, authenticated;
revoke execute on function public.market_expire(uuid, text) from public, anon, authenticated;
revoke execute on function public.market_collect(uuid, text, uuid) from public, anon, authenticated;
revoke execute on function public.market_search(uuid, text, int, int) from public, anon, authenticated;
grant execute on function public.market_list(uuid, text, uuid, int, int, bigint) to anon;
grant execute on function public.market_buy(uuid, text, uuid, uuid) to anon;
grant execute on function public.market_cancel(uuid, text, uuid, uuid) to anon;
grant execute on function public.market_expire(uuid, text) to anon;
grant execute on function public.market_collect(uuid, text, uuid) to anon;
grant execute on function public.market_search(uuid, text, int, int) to anon;
