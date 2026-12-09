-- M5 tests of the game server's doors (20261013000700): register, heartbeat, load, save with the optimistic version,
-- one session per account. Run it as the database owner (the Supabase MCP's execute_sql, or psql): ONE block that
-- always ends with an exception, so nothing it creates is kept. The exception's text is the report.
do $test$
declare
    a uuid := gen_random_uuid();
    passed integer := 0;
    failed text := '';
    v_char uuid;
    v_server uuid;
    v_other uuid;
    v_ticket uuid;
    v_json jsonb;
    v_int integer;
    v_count integer;
    v_secret text := 'pt-test-secret-0123456789abcdef';
    k1 uuid := gen_random_uuid();
    k2 uuid := gen_random_uuid();
    i1 uuid := gen_random_uuid();
begin
    insert into auth.users (id, instance_id, aud, role, email) values
        (a, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-test-s@example.invalid');
    v_char := public.pt_create_character(a, 1::smallint, 'Saver', 0::smallint, '{}'::jsonb);

    perform set_config('role', 'anon', true);
    perform set_config('request.jwt.claims', '{"role":"anon"}', true);

    -- 1. Registering: a short secret is refused; a good one gives an id; again at the same address gives the same id.
    begin
        perform public.server_register_dev(1::smallint, 'pt-test.invalid:2', 'short');
        failed := failed || E'\n1 a short secret registered';
    exception when others then
        passed := passed + 1;
    end;
    v_server := public.server_register_dev(1::smallint, 'pt-test.invalid:2', v_secret);
    if v_server is not null then passed := passed + 1; else failed := failed || E'\n1 no server id'; end if;
    if public.server_register_dev(1::smallint, 'pt-test.invalid:2', v_secret) = v_server then passed := passed + 1; else failed := failed || E'\n1 registering again made another row'; end if;

    -- 2. A world that does not allow it.
    perform set_config('role', 'postgres', true);
    insert into public.worlds (id, name) values (999, 'PtTestClosed');
    perform set_config('role', 'anon', true);
    begin
        perform public.server_register_dev(999::smallint, 'pt-test.invalid:3', v_secret);
        failed := failed || E'\n2 a closed world took a server';
    exception when others then
        passed := passed + 1;
    end;

    -- 3. Heartbeat: null for a wrong secret, the list (empty) for the right one.
    if public.server_heartbeat(v_server, 'wrong-wrong-wrong-wrong-wrong', 0) is null then passed := passed + 1; else failed := failed || E'\n3 heartbeat with a wrong secret'; end if;
    if public.server_heartbeat(v_server, v_secret, 0) = '[]'::jsonb then passed := passed + 1; else failed := failed || E'\n3 heartbeat list not empty'; end if;

    -- 4. No session yet: nothing to load, nothing to save.
    if public.character_load(v_server, v_secret, v_char) is null then passed := passed + 1; else failed := failed || E'\n4 loaded without a session'; end if;
    begin
        perform public.character_save(v_server, v_secret, v_char, 0, '{}'::jsonb);
        failed := failed || E'\n4 saved without a session';
    exception when others then
        passed := passed + 1;
    end;

    -- 5. The player asks to play (the newest server of the world is this one or another: write the ticket by hand).
    perform set_config('role', 'postgres', true);
    v_ticket := public.pt_request_play(a, v_char, v_server);
    perform set_config('role', 'anon', true);
    if public.ticket_redeem(v_ticket, v_server, v_secret) = v_char then passed := passed + 1; else failed := failed || E'\n5 ticket not redeemed'; end if;
    v_json := public.character_load(v_server, v_secret, v_char);
    if v_json ->> 'name' = 'Saver' and (v_json ->> 'version')::integer = 0 and jsonb_array_length(v_json -> 'creatures') = 0 then passed := passed + 1;
    else failed := failed || E'\n5 load: ' || coalesce(v_json::text, 'null'); end if;
    if public.character_load(v_server, 'wrong-wrong-wrong-wrong-wrong', v_char) is null then passed := passed + 1; else failed := failed || E'\n5 loaded with a wrong secret'; end if;
    if public.server_heartbeat(v_server, v_secret, 1) = jsonb_build_array(v_char) then passed := passed + 1; else failed := failed || E'\n5 heartbeat does not list the session'; end if;

    -- 6. Saving: two creatures, one item, money, position, the index; the version goes up by one.
    v_int := public.character_save(v_server, v_secret, v_char, 0, jsonb_build_object(
        'trainer_level', 7, 'money', 1234, 'region', 'L_Starter', 'pos', jsonb_build_array(10.5, -20, 30),
        'dex', '[{"SpeciesId":4,"bCaught":true}]'::jsonb, 'flags', '{"starter":true}'::jsonb,
        'creatures', jsonb_build_array(
            jsonb_build_object('id', k1, 'place', 0, 'slot', 0, 'species_id', 4, 'nickname', 'Flame', 'shiny', true, 'data', '{"SpeciesId":4}'::jsonb),
            jsonb_build_object('id', k2, 'place', 1, 'slot', 0, 'species_id', 5, 'data', '{"SpeciesId":5}'::jsonb)),
        'items', jsonb_build_array(jsonb_build_object('id', i1, 'item_id', 10, 'count', 5, 'container_kind', 0, 'slot', 2, 'data', '{"ItemId":10,"Count":5}'::jsonb))));
    if v_int = 1 then passed := passed + 1; else failed := failed || E'\n6 version after the first save: ' || v_int; end if;
    v_json := public.character_load(v_server, v_secret, v_char);
    if (v_json ->> 'money')::bigint = 1234 and (v_json ->> 'trainer_level')::integer = 7 and v_json ->> 'region' = 'L_Starter'
       and (v_json -> 'pos' ->> 1)::real = -20 and v_json -> 'flags' ->> 'starter' = 'true' and jsonb_array_length(v_json -> 'dex') = 1 then passed := passed + 1;
    else failed := failed || E'\n6 the character came back different: ' || v_json::text; end if;
    if jsonb_array_length(v_json -> 'creatures') = 2 and v_json -> 'creatures' -> 0 -> 'data' ->> 'SpeciesId' = '4'
       and (v_json -> 'creatures' -> 1 ->> 'place')::integer = 1 and jsonb_array_length(v_json -> 'items') = 1 then passed := passed + 1;
    else failed := failed || E'\n6 creatures or items came back different: ' || v_json::text; end if;

    -- 7. A save with an old version changes nothing.
    begin
        perform public.character_save(v_server, v_secret, v_char, 0, '{"money": 1}'::jsonb);
        failed := failed || E'\n7 an old version saved';
    exception when others then
        passed := passed + 1;
    end;

    -- 8. The next save: a creature released (gone), the other one moved to the team, the item used up; a part that is
    -- not sent (the money) is kept.
    v_int := public.character_save(v_server, v_secret, v_char, 1, jsonb_build_object(
        'creatures', jsonb_build_array(jsonb_build_object('id', k2, 'place', 0, 'slot', 0, 'species_id', 6, 'data', '{"SpeciesId":6}'::jsonb)),
        'items', '[]'::jsonb));
    v_json := public.character_load(v_server, v_secret, v_char);
    if v_int = 2 and jsonb_array_length(v_json -> 'creatures') = 1 and v_json -> 'creatures' -> 0 -> 'data' ->> 'SpeciesId' = '6'
       and jsonb_array_length(v_json -> 'items') = 0 and (v_json ->> 'money')::bigint = 1234 then passed := passed + 1;
    else failed := failed || E'\n8 the second save: ' || v_int || ' ' || v_json::text; end if;

    -- 9. One session per account: playing again (on another server) ends this one; the old server can't save any more
    -- and its heartbeat no longer lists the character.
    perform set_config('role', 'postgres', true);
    insert into public.servers (world_id, region, address, secret_hash, last_heartbeat)
    values (1, 'dev', 'pt-test.invalid:4', extensions.crypt(v_secret, extensions.gen_salt('bf')), now()) returning id into v_other;
    v_ticket := public.pt_request_play(a, v_char, v_other);
    perform set_config('role', 'anon', true);
    if public.server_heartbeat(v_server, v_secret, 1) = '[]'::jsonb then passed := passed + 1; else failed := failed || E'\n9 the old server still lists the character'; end if;
    begin
        perform public.character_save(v_server, v_secret, v_char, 2, '{"money": 5}'::jsonb);
        failed := failed || E'\n9 the old server saved after the account played elsewhere';
    exception when others then
        passed := passed + 1;
    end;

    -- 10. The session ends when the player leaves; a restart of the server ends every session it had.
    if public.ticket_redeem(v_ticket, v_other, v_secret) = v_char and public.session_end(v_other, v_secret, v_char) then passed := passed + 1; else failed := failed || E'\n10 session_end'; end if;
    if public.character_load(v_other, v_secret, v_char) is null then passed := passed + 1; else failed := failed || E'\n10 loaded after the session ended'; end if;

    -- 11. A client (a logged-in player) can't use a server door.
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    begin
        perform public.character_save(v_server, v_secret, v_char, 2, '{"money": 999999}'::jsonb);
        failed := failed || E'\n11 a player called character_save';
    exception when others then
        passed := passed + 1;
    end;
    select count(*) into v_count from public.creatures;
    if v_count = 0 then passed := passed + 1; else failed := failed || E'\n11 a player read the creatures table: ' || v_count; end if;
    perform set_config('role', 'postgres', true);

    raise exception 'PT_TESTS % passed, % failed%', passed, coalesce(array_length(string_to_array(failed, E'\n'), 1), 1) - 1, failed;
end;
$test$;
