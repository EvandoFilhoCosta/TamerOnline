-- Week list item 6 (2026-10-21): the Market's doors for a game server that can lose an answer or crash
-- (docs/gdd/mercado.md, "Recovery"). Builds on 20261020001700_market.sql; the old doors stay for the chat commands of
-- older servers and the tests.
--
-- 1. Every escrow call carries a request id the game server makes before calling. The same id asked again answers the
--    same (a lost answer is asked again, never sold twice); market_request_done tells a server after a crash whether
--    an escrow it wrote down reached the record.
-- 2. Delivery in two steps: market_pending lists what is owed without marking it; the server grants it, waits until a
--    save of the character holding it has landed, then market_ack marks those rows collected.
-- 3. What the screen shows: market_browse (open lines with the seller's name) and market_mine (a character's lines).

create table public.market_requests (
    request_id uuid primary key,
    kind text not null check (kind in ('list', 'buy', 'cancel')),
    character_id uuid not null references public.characters (id),
    listing_id uuid references public.market_listings (id),
    price bigint,
    created_at timestamptz not null default now()
);
create index market_requests_character on public.market_requests (character_id, created_at);
comment on table public.market_requests is 'One row per escrow call that reached the record: an asked-again request answers the same.';
alter table public.market_requests enable row level security;
create policy market_requests_no_client on public.market_requests
    for all to anon, authenticated using (false) with check (false);
revoke all on table public.market_requests from public, anon, authenticated;

create function public.market_list_once(p_server uuid, p_secret text, p_request uuid, p_character uuid, p_item_id int,
    p_count int, p_price bigint)
    returns uuid language plpgsql security definer set search_path = ''
as $$
declare
    v_done public.market_requests%rowtype;
    v_listing uuid;
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    if p_request is null then raise exception 'invalid_request'; end if;
    select * into v_done from public.market_requests r where r.request_id = p_request;
    if found then
        if v_done.kind <> 'list' or v_done.character_id <> p_character then raise exception 'request_mismatch'; end if;
        return v_done.listing_id;
    end if;
    v_listing := public.market_list(p_server, p_secret, p_character, p_item_id, p_count, p_price);
    insert into public.market_requests (request_id, kind, character_id, listing_id, price)
    values (p_request, 'list', p_character, v_listing, p_price);
    return v_listing;
end;
$$;

-- p_expected_price: the price the server took from the buyer's wallet; a line whose price differs is refused.
create function public.market_buy_once(p_server uuid, p_secret text, p_request uuid, p_buyer uuid, p_listing uuid,
    p_expected_price bigint)
    returns bigint language plpgsql security definer set search_path = ''
as $$
declare
    v_done public.market_requests%rowtype;
    v_price bigint;
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    if p_request is null then raise exception 'invalid_request'; end if;
    select * into v_done from public.market_requests r where r.request_id = p_request;
    if found then
        if v_done.kind <> 'buy' or v_done.character_id <> p_buyer or v_done.listing_id <> p_listing then
            raise exception 'request_mismatch';
        end if;
        return v_done.price;
    end if;
    select l.price into v_price from public.market_listings l where l.id = p_listing;
    if not found then raise exception 'listing_not_found'; end if;
    if v_price <> p_expected_price then raise exception 'price_changed'; end if;
    v_price := public.market_buy(p_server, p_secret, p_buyer, p_listing);
    insert into public.market_requests (request_id, kind, character_id, listing_id, price)
    values (p_request, 'buy', p_buyer, p_listing, v_price);
    return v_price;
end;
$$;

create function public.market_cancel_once(p_server uuid, p_secret text, p_request uuid, p_character uuid, p_listing uuid)
    returns boolean language plpgsql security definer set search_path = ''
as $$
declare
    v_done public.market_requests%rowtype;
begin
    if not public.pt_server_ok(p_server, p_secret) then return false; end if;
    if p_request is null then raise exception 'invalid_request'; end if;
    select * into v_done from public.market_requests r where r.request_id = p_request;
    if found then
        if v_done.kind <> 'cancel' or v_done.character_id <> p_character or v_done.listing_id <> p_listing then
            raise exception 'request_mismatch';
        end if;
        return true;
    end if;
    perform public.market_cancel(p_server, p_secret, p_character, p_listing);
    insert into public.market_requests (request_id, kind, character_id, listing_id)
    values (p_request, 'cancel', p_character, p_listing);
    return true;
end;
$$;

-- After a crash: did this escrow reach the record? null for a server that does not prove itself.
create function public.market_request_done(p_server uuid, p_secret text, p_request uuid)
    returns boolean language plpgsql stable security definer set search_path = ''
as $$
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    return exists (select 1 from public.market_requests r where r.request_id = p_request);
end;
$$;

create function public.market_pending(p_server uuid, p_secret text, p_character uuid)
    returns setof public.market_returns language plpgsql stable security definer set search_path = ''
as $$
begin
    if not public.pt_server_ok(p_server, p_secret) then return; end if;
    return query
        select r.* from public.market_returns r
         where r.character_id = p_character and r.collected_at is null
         order by r.created_at, r.id;
end;
$$;

-- Marks the character's listed rows collected (once); how many were marked now.
create function public.market_ack(p_server uuid, p_secret text, p_character uuid, p_returns uuid[])
    returns int language plpgsql security definer set search_path = ''
as $$
declare
    v_count int;
begin
    if not public.pt_server_ok(p_server, p_secret) then return 0; end if;
    update public.market_returns r set collected_at = clock_timestamp()
     where r.character_id = p_character and r.collected_at is null and r.id = any (coalesce(p_returns, '{}'));
    get diagnostics v_count = row_count;
    return v_count;
end;
$$;

create function public.market_browse(p_server uuid, p_secret text, p_item_id int, p_limit int)
    returns table (id uuid, item_id int, count int, price bigint, seller_name text, expires_at timestamptz)
    language plpgsql stable security definer set search_path = ''
as $$
begin
    if not public.pt_server_ok(p_server, p_secret) then return; end if;
    return query
        select l.id, l.item_id, l.count, l.price, c.name::text, l.expires_at
          from public.market_listings l join public.characters c on c.id = l.seller_character_id
         where l.state = 'open' and l.expires_at > now() and (p_item_id is null or l.item_id = p_item_id)
         order by l.price, l.id
         limit least(greatest(coalesce(p_limit, 50), 1), 50);
end;
$$;

create function public.market_mine(p_server uuid, p_secret text, p_character uuid)
    returns table (id uuid, item_id int, count int, price bigint, seller_name text, expires_at timestamptz)
    language plpgsql stable security definer set search_path = ''
as $$
begin
    if not public.pt_server_ok(p_server, p_secret) then return; end if;
    return query
        select l.id, l.item_id, l.count, l.price, c.name::text, l.expires_at
          from public.market_listings l join public.characters c on c.id = l.seller_character_id
         where l.state = 'open' and l.seller_character_id = p_character
         order by l.created_at, l.id;
end;
$$;

-- As with the other server doors, only anon calls these with a registered server's secret.
revoke execute on function public.market_list_once(uuid, text, uuid, uuid, int, int, bigint) from public, anon, authenticated;
revoke execute on function public.market_buy_once(uuid, text, uuid, uuid, uuid, bigint) from public, anon, authenticated;
revoke execute on function public.market_cancel_once(uuid, text, uuid, uuid, uuid) from public, anon, authenticated;
revoke execute on function public.market_request_done(uuid, text, uuid) from public, anon, authenticated;
revoke execute on function public.market_pending(uuid, text, uuid) from public, anon, authenticated;
revoke execute on function public.market_ack(uuid, text, uuid, uuid[]) from public, anon, authenticated;
revoke execute on function public.market_browse(uuid, text, int, int) from public, anon, authenticated;
revoke execute on function public.market_mine(uuid, text, uuid) from public, anon, authenticated;
grant execute on function public.market_list_once(uuid, text, uuid, uuid, int, int, bigint) to anon;
grant execute on function public.market_buy_once(uuid, text, uuid, uuid, uuid, bigint) to anon;
grant execute on function public.market_cancel_once(uuid, text, uuid, uuid, uuid) to anon;
grant execute on function public.market_request_done(uuid, text, uuid) to anon;
grant execute on function public.market_pending(uuid, text, uuid) to anon;
grant execute on function public.market_ack(uuid, text, uuid, uuid[]) to anon;
grant execute on function public.market_browse(uuid, text, int, int) to anon;
grant execute on function public.market_mine(uuid, text, uuid) to anon;
