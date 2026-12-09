-- Night item 7 (2026-10-20): the Market's server doors.
-- Run as the database owner. One block always ends with an exception, rolling back all fixtures and settings.
-- The exception reports "PT_TESTS n passed, m failed" and one line per failed check.
-- Credentials are generated only in memory for the temporary server; no credential is stored in this file.
do $test$
declare
    a uuid := gen_random_uuid();
    b uuid := gen_random_uuid();
    ca uuid := gen_random_uuid();
    cb uuid := gen_random_uuid();
    v_world smallint;
    v_server uuid;
    v_secret text := gen_random_uuid()::text;
    v_wrong text := gen_random_uuid()::text;
    v_item int;
    v_listing uuid;
    v_cancel uuid;
    v_expire uuid;
    v_extra uuid;
    v_settings public.market_settings%rowtype;
    v_price bigint := 4000000001;
    v_result bigint;
    v_count bigint;
    v_matches bigint;
    v_before bigint;
    v_prices bigint[];
    v_sorted bigint[];
    v_ok boolean;
    v_i int;
    passed int := 0;
    failed text := '';
begin
    select candidate::smallint into v_world from generate_series(30000, 32766) candidate
     where not exists (select 1 from public.worlds where id = candidate) limit 1;
    insert into public.worlds (id, name, state, max_characters, dev_registration)
    values (v_world, 'pt-market-' || a::text, 0, 3, false);
    insert into auth.users (id, instance_id, aud, role, email) values
        (a, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-market-a-' || a || '@example.invalid'),
        (b, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-market-b-' || a || '@example.invalid');
    insert into public.characters (id, account_id, world_id, name, trainer_level) values
        (ca, a, v_world, 'Alice', 30), (cb, b, v_world, 'Bob', 50);
    insert into public.servers (world_id, region, address, secret_hash, last_heartbeat)
    values (v_world, 'dev', 'pt-market.invalid:1', extensions.crypt(v_secret, extensions.gen_salt('bf')), now())
    returning id into v_server;
    -- A private fixture item avoids depending on any existing market rows in the development database.
    select candidate into v_item from generate_series(-2147483647, -2147482647) candidate
     where not exists (select 1 from public.market_listings where item_id = candidate) limit 1;

    select * into strict v_settings from public.market_settings;
    if v_settings.fee_percent = 5 and v_settings.max_listings_per_character = 10
       and v_settings.listing_days = 7 and v_settings.max_price = 999999999 then passed := passed + 1;
    else failed := failed || E'\n1 initial settings'; end if;
    -- Different data values prove the doors do not embed the provisional numbers.
    update public.market_settings set fee_percent = 7, max_listings_per_character = 3,
        listing_days = 2, max_price = 5000000001;
    select * into strict v_settings from public.market_settings;
    perform set_config('role', 'anon', true);

    v_extra := public.market_list(v_server, v_wrong, ca, v_item, 2, v_price);
    if v_extra is null then passed := passed + 1;
    else failed := failed || E'\n2 wrong secret created a listing'; end if;

    v_listing := public.market_list(v_server, v_secret, ca, v_item, 2, v_price);
    perform set_config('role', 'postgres', true);
    if exists (select 1 from public.market_listings where id = v_listing and seller_character_id = ca
               and item_id = v_item and count = 2 and price = v_price and state = 'open'
               and expires_at = created_at + make_interval(days => v_settings.listing_days)) then passed := passed + 1;
    else failed := failed || E'\n3 listing fields and configured lifetime'; end if;
    perform set_config('role', 'anon', true);

    begin
        perform public.market_list(v_server, v_secret, ca, v_item, 1, v_settings.max_price + 1);
        failed := failed || E'\n4 max price accepted';
    exception when raise_exception then
        if sqlerrm = 'price_too_high' then passed := passed + 1;
        else failed := failed || E'\n4 unexpected error: ' || sqlerrm; end if;
    end;
    begin
        perform public.market_list(v_server, v_secret, ca, v_item, 0, v_price);
        failed := failed || E'\n5 zero count accepted';
    exception when raise_exception then
        if sqlerrm = 'invalid_listing' then passed := passed + 1;
        else failed := failed || E'\n5 unexpected error: ' || sqlerrm; end if;
    end;
    begin
        perform public.market_list(v_server, v_secret, ca, v_item, 1, 0::bigint);
        failed := failed || E'\n6 zero price accepted';
    exception when raise_exception then
        if sqlerrm = 'invalid_listing' then passed := passed + 1;
        else failed := failed || E'\n6 unexpected error: ' || sqlerrm; end if;
    end;

    v_cancel := public.market_list(v_server, v_secret, ca, v_item, 3, 42::bigint);
    v_expire := public.market_list(v_server, v_secret, ca, v_item, 4, 43::bigint);
    begin
        perform public.market_list(v_server, v_secret, ca, v_item, 1, 44::bigint);
        failed := failed || E'\n7 listing cap accepted an extra row';
    exception when raise_exception then
        if sqlerrm = 'listing_limit' then passed := passed + 1;
        else failed := failed || E'\n7 unexpected error: ' || sqlerrm; end if;
    end;

    -- Every door refuses the wrong credential, without consuming or disclosing anything.
    v_result := public.market_buy(v_server, v_wrong, cb, v_listing);
    v_ok := public.market_cancel(v_server, v_wrong, ca, v_cancel);
    select count(*) into v_count from public.market_search(v_server, v_wrong, null, 50);
    if v_result is null and v_ok = false and v_count = 0 then passed := passed + 1;
    else failed := failed || E'\n8 wrong credential buy/cancel/search'; end if;
    begin
        perform public.market_buy(v_server, v_secret, ca, v_listing);
        failed := failed || E'\n9 own purchase accepted';
    exception when raise_exception then
        if sqlerrm = 'own_listing' then passed := passed + 1;
        else failed := failed || E'\n9 unexpected error: ' || sqlerrm; end if;
    end;

    v_result := public.market_buy(v_server, v_secret, cb, v_listing);
    perform set_config('role', 'postgres', true);
    select count(*), count(*) filter (where
        (character_id = ca and kind = 'money' and reason = 'sold'
         and money = v_price - floor(v_price::numeric * v_settings.fee_percent / 100)::bigint
         and item_id is null and count is null)
        or (character_id = cb and kind = 'item' and reason = 'sold'
            and item_id = v_item and count = 2 and money is null))
      into v_count, v_matches from public.market_returns where character_id in (ca, cb);
    if v_result = v_price and v_count = 2 and v_matches = 2
       and exists (select 1 from public.market_listings where id = v_listing and state = 'sold'
                   and buyer_character_id = cb and sold_at is not null) then passed := passed + 1;
    else failed := failed || E'\n10 purchase price, state, fee or deliveries'; end if;
    perform set_config('role', 'anon', true);
    begin
        perform public.market_buy(v_server, v_secret, cb, v_listing);
        failed := failed || E'\n11 sold listing purchased twice';
    exception when raise_exception then
        if sqlerrm = 'listing_not_open' then passed := passed + 1;
        else failed := failed || E'\n11 unexpected error: ' || sqlerrm; end if;
    end;
    begin
        perform public.market_cancel(v_server, v_secret, cb, v_cancel);
        failed := failed || E'\n12 another character cancelled';
    exception when raise_exception then
        if sqlerrm = 'not_seller' then passed := passed + 1;
        else failed := failed || E'\n12 unexpected error: ' || sqlerrm; end if;
    end;
    v_ok := public.market_cancel(v_server, v_secret, ca, v_cancel);
    perform set_config('role', 'postgres', true);
    select count(*) into v_count from public.market_returns
     where character_id = ca and kind = 'item' and item_id = v_item and count = 3 and reason = 'cancelled';
    if v_ok and v_count = 1 and exists (select 1 from public.market_listings where id = v_cancel and state = 'cancelled')
        then passed := passed + 1;
    else failed := failed || E'\n13 cancellation did not return the item'; end if;
    update public.market_listings set expires_at = now() - interval '1 second' where id = v_expire;
    perform set_config('role', 'anon', true);
    begin
        perform public.market_buy(v_server, v_secret, cb, v_expire);
        failed := failed || E'\n14 overdue listing purchased';
    exception when raise_exception then
        if sqlerrm = 'listing_not_open' then passed := passed + 1;
        else failed := failed || E'\n14 unexpected error: ' || sqlerrm; end if;
    end;
    v_result := public.market_expire(v_server, v_wrong);
    select count(*) into v_count from public.market_collect(v_server, v_wrong, ca);
    if v_result = 0 and v_count = 0 then passed := passed + 1;
    else failed := failed || E'\n15 wrong credential expire/collect'; end if;
    v_result := public.market_expire(v_server, v_secret);
    perform set_config('role', 'postgres', true);
    select count(*) into v_count from public.market_returns
     where character_id = ca and kind = 'item' and item_id = v_item and count = 4 and reason = 'expired';
    if v_result >= 1 and v_count = 1
       and exists (select 1 from public.market_listings where id = v_expire and state = 'expired') then passed := passed + 1;
    else failed := failed || E'\n16 expiry state or item return'; end if;
    perform set_config('role', 'anon', true);
    perform public.market_expire(v_server, v_secret);
    perform set_config('role', 'postgres', true);
    select count(*) into v_count from public.market_returns
     where character_id = ca and reason = 'expired';
    if v_count = 1 then passed := passed + 1;
    else failed := failed || E'\n17 repeated expiry duplicated a return'; end if;
    perform set_config('role', 'anon', true);

    select count(*), count(*) filter (where character_id = ca and collected_at is not null)
      into v_count, v_matches from public.market_collect(v_server, v_secret, ca);
    if v_count = 3 and v_matches = 3 then passed := passed + 1;
    else failed := failed || E'\n18 first collection'; end if;
    select count(*) into v_count from public.market_collect(v_server, v_secret, ca);
    if v_count = 0 then passed := passed + 1;
    else failed := failed || E'\n19 collection returned rows twice'; end if;
    select count(*), count(*) filter (where character_id = cb and kind = 'item' and item_id = v_item and count = 2)
      into v_count, v_matches from public.market_collect(v_server, v_secret, cb);
    if v_count = 1 and v_matches = 1 then passed := passed + 1;
    else failed := failed || E'\n20 buyer collection'; end if;

    perform set_config('role', 'postgres', true);
    update public.market_settings set max_listings_per_character = 60;
    perform set_config('role', 'anon', true);
    for v_i in reverse 60..1 loop
        v_extra := public.market_list(v_server, v_secret, ca, v_item, 1, v_i::bigint);
    end loop;
    select count(*), array_agg(s.price order by s.ordinality), array_agg(s.price order by s.price),
           count(*) filter (where s.item_id = v_item and s.state = 'open' and s.expires_at > now())
      into v_count, v_prices, v_sorted, v_matches
      from public.market_search(v_server, v_secret, v_item, 500) with ordinality s;
    if v_count = 50 and v_matches = 50 and v_prices = v_sorted and v_prices[1] = 1 and v_prices[50] = 50
        then passed := passed + 1;
    else failed := failed || E'\n21 filtered search order and 50 cap'; end if;
    select count(*), array_agg(s.price order by s.ordinality), array_agg(s.price order by s.price)
      into v_count, v_prices, v_sorted
      from public.market_search(v_server, v_secret, null, 500) with ordinality s;
    if v_count = 50 and v_prices = v_sorted then passed := passed + 1;
    else failed := failed || E'\n22 unfiltered search order and 50 cap'; end if;
    select count(*) into v_count from public.market_search(v_server, v_secret, v_item, 2);
    if v_count = 2 then passed := passed + 1;
    else failed := failed || E'\n23 requested search limit'; end if;
    select count(*) into v_count from public.market_search(v_server, v_secret, v_item, null);
    if v_count = 50 then passed := passed + 1;
    else failed := failed || E'\n24 null search limit'; end if;
    select count(*) into v_count from public.market_search(v_server, v_secret, v_item, -1);
    if v_count = 1 then passed := passed + 1;
    else failed := failed || E'\n25 negative search limit'; end if;

    perform set_config('role', 'postgres', true);
    select count(*) into v_before from public.market_returns where character_id in (ca, cb);
    if v_before = 4 then passed := passed + 1;
    else failed := failed || E'\n26 rejected/repeated operations changed delivery count'; end if;
    -- Give Alice an actual player token context and test table ACLs plus read policies.
    perform set_config('request.jwt.claim.sub', a::text, true);
    perform set_config('request.jwt.claims', jsonb_build_object('sub', a, 'role', 'authenticated')::text, true);
    perform set_config('role', 'authenticated', true);
    begin
        insert into public.market_listings (seller_character_id, item_id, count, price, expires_at)
        values (ca, v_item, 1, 1, now() + interval '1 day');
        failed := failed || E'\n27 player inserted directly';
    exception when insufficient_privilege then passed := passed + 1;
    end;
    begin
        update public.market_listings set price = 2 where id = v_extra;
        failed := failed || E'\n28 player updated directly';
    exception when insufficient_privilege then passed := passed + 1;
    end;
    select count(*) into v_count from public.market_returns;
    if v_count = 3 and not exists (select 1 from public.market_returns where character_id <> ca) then passed := passed + 1;
    else failed := failed || E'\n29 own returns RLS'; end if;
    select count(*) into v_count from public.market_listings where item_id = v_item;
    if v_count = 60 and not exists (select 1 from public.market_listings where state <> 'open' or expires_at <= now())
        then passed := passed + 1;
    else failed := failed || E'\n30 open listings RLS'; end if;
    begin
        perform public.market_list(v_server, v_secret, ca, v_item, 1, 1::bigint);
        failed := failed || E'\n31 authenticated role executed a server door';
    exception when insufficient_privilege then passed := passed + 1;
    end;
    begin
        perform 1 from public.market_settings;
        failed := failed || E'\n32 player read settings';
    exception when insufficient_privilege then passed := passed + 1;
    end;
    -- Bob sees Alice's open offers but only his own return.
    perform set_config('request.jwt.claim.sub', b::text, true);
    perform set_config('request.jwt.claims', jsonb_build_object('sub', b, 'role', 'authenticated')::text, true);
    select count(*) into v_count from public.market_listings where item_id = v_item;
    select count(*), count(*) filter (where character_id = cb) into v_before, v_matches from public.market_returns;
    if v_count = 60 and v_before = 1 and v_matches = 1 then passed := passed + 1;
    else failed := failed || E'\n33 other player sees offers and own returns only'; end if;

    perform set_config('role', 'postgres', true);
    raise exception 'PT_TESTS % passed, % failed%', passed,
        coalesce(array_length(string_to_array(failed, E'\n'), 1), 1) - 1, failed;
end;
$test$;
