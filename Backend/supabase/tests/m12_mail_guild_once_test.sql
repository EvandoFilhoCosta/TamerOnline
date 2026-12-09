-- Week list item 7 (2026-10-21): mail through the game server once per request, guild donations (20261021001900).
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
    r_send uuid := gen_random_uuid();
    r_take uuid := gen_random_uuid();
    r_give uuid := gen_random_uuid();
    v_mail uuid;
    v_again uuid;
    v_taken jsonb;
    v_json jsonb;
    v_guild uuid;
    v_xp bigint;
    v_count bigint;
    passed int := 0;
    failed text := '';
begin
    select candidate::smallint into v_world from generate_series(30000, 32766) candidate
     where not exists (select 1 from public.worlds where id = candidate) limit 1;
    insert into public.worlds (id, name, state, max_characters, dev_registration) values (v_world, 'pt-once-' || a::text, 0, 3, false);
    insert into auth.users (id, instance_id, aud, role, email) values
        (a, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-once-a-' || a || '@example.invalid'),
        (b, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-once-b-' || a || '@example.invalid');
    insert into public.characters (id, account_id, world_id, name, trainer_level) values
        (ca, a, v_world, 'Alice', 30), (cb, b, v_world, 'Bob', 50);
    insert into public.servers (world_id, region, address, secret_hash, last_heartbeat)
    values (v_world, 'dev', 'pt-once.invalid:1', extensions.crypt(v_secret, extensions.gen_salt('bf')), now()) returning id into v_server;
    insert into public.sessions (account_id, character_id, server_id) values (b, cb, v_server);
    perform set_config('role', 'anon', true);

    -- 1-3: a letter asked twice is sent once.
    v_mail := public.mail_send_once(v_server, v_secret, r_send, ca, 'bob', 'Hello', 'Two potions', 50, '[{"item_id":1,"count":2}]');
    v_again := public.mail_send_once(v_server, v_secret, r_send, ca, 'bob', 'Hello', 'Two potions', 50, '[{"item_id":1,"count":2}]');
    if v_mail is not null and v_mail = v_again then passed := passed + 1; else failed := failed || E'\n1 same mail'; end if;
    perform set_config('role', 'postgres', true);
    select count(*) into v_count from public.player_mail where to_character_id = cb;
    perform set_config('role', 'anon', true);
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n2 one mail, got ' || v_count; end if;
    v_json := public.server_request_result(v_server, v_secret, r_send);
    if v_json ->> 'kind' = 'mail_send' and (v_json ->> 'mail')::uuid = v_mail then passed := passed + 1; else failed := failed || E'\n3 send result'; end if;

    -- 4-6: taking asked twice answers the same; the mail is taken once.
    v_taken := public.mail_take_once(v_server, v_secret, r_take, cb, v_mail);
    if (v_taken ->> 'money')::bigint = 50 and v_taken -> 'items' -> 0 ->> 'count' = '2' then passed := passed + 1; else failed := failed || E'\n4 take'; end if;
    if public.mail_take_once(v_server, v_secret, r_take, cb, v_mail) = v_taken then passed := passed + 1; else failed := failed || E'\n5 take twice'; end if;
    begin
        perform public.mail_take_once(v_server, v_secret, gen_random_uuid(), cb, v_mail);
        failed := failed || E'\n6 taken by another request';
    exception when others then
        if sqlerrm = 'mail_not_found' then passed := passed + 1; else failed := failed || E'\n6 ' || sqlerrm; end if;
    end;

    -- 7: an unknown request never happened.
    if public.server_request_result(v_server, v_secret, gen_random_uuid()) is null then passed := passed + 1; else failed := failed || E'\n7 unknown'; end if;

    -- 8-12: a donation asked twice counts once; the daily limit; outside a guild.
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    v_guild := public.guild_create(ca, 'Lumina', 'lum');
    perform set_config('role', 'anon', true);
    v_xp := public.guild_donate_once(v_server, v_secret, r_give, ca, 0::smallint, 500, 100, 20, 1);
    if v_xp = 100 and public.guild_donate_once(v_server, v_secret, r_give, ca, 0::smallint, 500, 100, 20, 1) = 100 then
        passed := passed + 1; else failed := failed || E'\n8 donate twice'; end if;
    begin
        perform public.guild_donate_once(v_server, v_secret, gen_random_uuid(), ca, 0::smallint, 500, 100, 20, 1);
        failed := failed || E'\n9 over the daily limit';
    exception when others then
        if sqlerrm = 'donation_limit' then passed := passed + 1; else failed := failed || E'\n9 ' || sqlerrm; end if;
    end;
    if public.guild_donate_once(v_server, v_secret, gen_random_uuid(), ca, 1::smallint, 2000, 450, 90, 2) = 550 then
        passed := passed + 1; else failed := failed || E'\n10 another tier'; end if;
    begin
        perform public.guild_donate_once(v_server, v_secret, gen_random_uuid(), cb, 0::smallint, 500, 100, 20, 1);
        failed := failed || E'\n11 outside a guild';
    exception when others then
        if sqlerrm = 'not_in_guild' then passed := passed + 1; else failed := failed || E'\n11 ' || sqlerrm; end if;
    end;
    v_json := public.server_request_result(v_server, v_secret, r_give);
    if v_json ->> 'kind' = 'guild_donate' and (v_json ->> 'money')::bigint = 500 then passed := passed + 1; else failed := failed || E'\n12 donate result'; end if;

    -- 13-14: the guild as its member sees it: xp, the points, what was given today by tier.
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    v_json := public.guild_mine(ca);
    if (v_json ->> 'xp')::bigint = 550 and v_json -> 'today' ->> '0' = '1' and v_json -> 'today' ->> '1' = '1' then
        passed := passed + 1; else failed := failed || E'\n13 guild_mine ' || coalesce(v_json::text, 'null'); end if;
    if (v_json -> 'members' -> 0 ->> 'points')::bigint = 110 and (v_json -> 'members' -> 0 ->> 'week')::bigint = 2500 then
        passed := passed + 1; else failed := failed || E'\n14 member points ' || coalesce((v_json -> 'members')::text, 'null'); end if;

    -- 15-16: players reach none of it directly.
    begin
        perform count(*) from public.guild_donations;
        failed := failed || E'\n15 donations readable';
    exception when insufficient_privilege then passed := passed + 1;
    end;
    begin
        perform public.guild_donate_once(v_server, v_secret, gen_random_uuid(), ca, 0::smallint, 500, 100, 20, 9);
        failed := failed || E'\n16 player calls a door';
    exception when insufficient_privilege then passed := passed + 1;
    end;

    perform set_config('role', 'postgres', true);
    raise exception 'PT_TESTS % passed, % failed%', passed,
        coalesce(array_length(string_to_array(failed, E'\n'), 1), 1) - 1, failed;
end;
$test$;
