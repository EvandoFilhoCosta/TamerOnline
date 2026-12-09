-- Week list item 6 (2026-10-21): the Market's once-only requests and two-step delivery (20261021001800).
-- Run as the database owner. The block always ends with an exception, rolling back all fixtures.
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
    r_list uuid := gen_random_uuid();
    r_buy uuid := gen_random_uuid();
    r_list2 uuid := gen_random_uuid();
    r_cancel uuid := gen_random_uuid();
    v_listing uuid;
    v_again uuid;
    v_listing2 uuid;
    v_price bigint;
    v_count bigint;
    v_ids uuid[];
    v_marked int;
    v_done boolean;
    v_name text;
    passed int := 0;
    failed text := '';
begin
    select candidate::smallint into v_world from generate_series(30000, 32766) candidate
     where not exists (select 1 from public.worlds where id = candidate) limit 1;
    insert into public.worlds (id, name, state, max_characters, dev_registration)
    values (v_world, 'pt-market-req-' || a::text, 0, 3, false);
    insert into auth.users (id, instance_id, aud, role, email) values
        (a, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-mreq-a-' || a || '@example.invalid'),
        (b, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-mreq-b-' || a || '@example.invalid');
    insert into public.characters (id, account_id, world_id, name, trainer_level) values
        (ca, a, v_world, 'Alice', 30), (cb, b, v_world, 'Bob', 50);
    insert into public.servers (world_id, region, address, secret_hash, last_heartbeat)
    values (v_world, 'dev', 'pt-market-req.invalid:1', extensions.crypt(v_secret, extensions.gen_salt('bf')), now())
    returning id into v_server;
    select candidate into v_item from generate_series(-2147483647, -2147482647) candidate
     where not exists (select 1 from public.market_listings where item_id = candidate) limit 1;
    perform set_config('role', 'anon', true);

    -- 1-2: a wrong secret lists nothing; the request is not recorded.
    v_listing := public.market_list_once(v_server, v_wrong, r_list, ca, v_item, 3, 1000);
    if v_listing is null then passed := passed + 1; else failed := failed || E'\n1 wrong secret lists'; end if;
    v_done := public.market_request_done(v_server, v_secret, r_list);
    if v_done = false then passed := passed + 1; else failed := failed || E'\n2 refused request recorded'; end if;

    -- 3-5: a listing asked twice gives one line and the same id.
    v_listing := public.market_list_once(v_server, v_secret, r_list, ca, v_item, 3, 1000);
    v_again := public.market_list_once(v_server, v_secret, r_list, ca, v_item, 3, 1000);
    perform set_config('role', 'postgres', true);
    select count(*) into v_count from public.market_listings where item_id = v_item;
    perform set_config('role', 'anon', true);
    if v_listing is not null and v_listing = v_again then passed := passed + 1; else failed := failed || E'\n3 same answer'; end if;
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n4 one line, got ' || v_count; end if;
    if public.market_request_done(v_server, v_secret, r_list) then passed := passed + 1; else failed := failed || E'\n5 done after list'; end if;

    -- 6: the same request id for another kind of call is refused.
    begin
        perform public.market_cancel_once(v_server, v_secret, r_list, ca, v_listing);
        failed := failed || E'\n6 request reused';
    exception when others then
        if sqlerrm = 'request_mismatch' then passed := passed + 1; else failed := failed || E'\n6 ' || sqlerrm; end if;
    end;

    -- 7-8: browse shows the seller's name; mine shows Alice's line.
    select seller_name into v_name from public.market_browse(v_server, v_secret, v_item, 10) limit 1;
    if v_name = 'Alice' then passed := passed + 1; else failed := failed || E'\n7 browse name ' || coalesce(v_name, 'null'); end if;
    select count(*) into v_count from public.market_mine(v_server, v_secret, ca);
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n8 mine ' || v_count; end if;

    -- 9: a buy at a price other than the line's is refused.
    begin
        perform public.market_buy_once(v_server, v_secret, gen_random_uuid(), cb, v_listing, 999);
        failed := failed || E'\n9 price changed bought';
    exception when others then
        if sqlerrm = 'price_changed' then passed := passed + 1; else failed := failed || E'\n9 ' || sqlerrm; end if;
    end;

    -- 10-11: a buy asked twice settles once and answers the same price.
    v_price := public.market_buy_once(v_server, v_secret, r_buy, cb, v_listing, 1000);
    if v_price = 1000 and public.market_buy_once(v_server, v_secret, r_buy, cb, v_listing, 1000) = 1000 then
        passed := passed + 1; else failed := failed || E'\n10 buy twice'; end if;
    perform set_config('role', 'postgres', true);
    select count(*) into v_count from public.market_returns where character_id in (ca, cb);
    perform set_config('role', 'anon', true);
    if v_count = 2 then passed := passed + 1; else failed := failed || E'\n11 returns ' || v_count; end if;

    -- 12-14: pending does not mark; ack marks once; acked rows are not pending again.
    select count(*) into v_count from public.market_pending(v_server, v_secret, ca);
    if v_count = 1 and (select count(*) from public.market_pending(v_server, v_secret, ca)) = 1 then
        passed := passed + 1; else failed := failed || E'\n12 pending marks'; end if;
    select array_agg(id) into v_ids from public.market_pending(v_server, v_secret, ca);
    v_marked := public.market_ack(v_server, v_secret, ca, v_ids);
    if v_marked = 1 and public.market_ack(v_server, v_secret, ca, v_ids) = 0 then passed := passed + 1;
    else failed := failed || E'\n13 ack once'; end if;
    select count(*) into v_count from public.market_pending(v_server, v_secret, ca);
    if v_count = 0 then passed := passed + 1; else failed := failed || E'\n14 acked still pending'; end if;

    -- 15: Bob cannot ack Alice's rows (his own buy return stays his).
    select array_agg(id) into v_ids from public.market_pending(v_server, v_secret, cb);
    if public.market_ack(v_server, v_secret, ca, v_ids) = 0 then passed := passed + 1; else failed := failed || E'\n15 cross ack'; end if;

    -- 16-17: a cancel asked twice returns the items once.
    v_listing2 := public.market_list_once(v_server, v_secret, r_list2, ca, v_item, 2, 500);
    if public.market_cancel_once(v_server, v_secret, r_cancel, ca, v_listing2)
       and public.market_cancel_once(v_server, v_secret, r_cancel, ca, v_listing2) then passed := passed + 1;
    else failed := failed || E'\n16 cancel twice'; end if;
    select count(*) into v_count from public.market_pending(v_server, v_secret, ca);
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n17 cancel returns ' || v_count; end if;

    -- 18-19: players reach nothing directly.
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claim.sub', a::text, true);
    perform set_config('request.jwt.claims', jsonb_build_object('sub', a, 'role', 'authenticated')::text, true);
    begin
        perform count(*) from public.market_requests;
        failed := failed || E'\n18 requests readable';
    exception when insufficient_privilege then passed := passed + 1;
    end;
    begin
        perform public.market_ack(v_server, v_secret, ca, v_ids);
        failed := failed || E'\n19 player calls a door';
    exception when insufficient_privilege then passed := passed + 1;
    end;

    perform set_config('role', 'postgres', true);
    raise exception 'PT_TESTS % passed, % failed%', passed,
        coalesce(array_length(string_to_array(failed, E'\n'), 1), 1) - 1, failed;
end;
$test$;
