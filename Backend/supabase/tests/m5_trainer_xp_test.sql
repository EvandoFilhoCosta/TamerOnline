-- M5 tests of the trainer's experience in the save (20261015000900). Run it as the database owner (the Supabase MCP's
-- execute_sql, or psql): ONE block that always ends with an exception, so nothing is kept.
do $test$
declare
    a uuid := gen_random_uuid();
    passed integer := 0;
    failed text := '';
    v_char uuid; v_server uuid; v_ticket uuid; v_json jsonb; v_int integer;
    v_secret text := 'pt-test-secret-0123456789abcdef';
begin
    insert into auth.users (id, instance_id, aud, role, email) values
        (a, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-test-x@example.invalid');
    v_char := public.pt_create_character(a, 1::smallint, 'Xptester', 0::smallint, '{}'::jsonb);
    perform set_config('role', 'anon', true);
    perform set_config('request.jwt.claims', '{"role":"anon"}', true);
    v_server := public.server_register_dev(1::smallint, 'pt-test.invalid:6', v_secret);
    perform set_config('role', 'postgres', true);
    v_ticket := public.pt_request_play(a, v_char, v_server);
    perform set_config('role', 'anon', true);
    perform public.ticket_redeem(v_ticket, v_server, v_secret);

    -- 1. A new character has none.
    v_json := public.character_load(v_server, v_secret, v_char);
    if (v_json ->> 'trainer_xp')::bigint = 0 then passed := passed + 1; else failed := failed || E'\n1 a new character has experience: ' || v_json::text; end if;

    -- 2. It is saved with the level and comes back.
    v_int := public.character_save(v_server, v_secret, v_char, 0, '{"trainer_level": 14, "trainer_xp": 6240}'::jsonb);
    v_json := public.character_load(v_server, v_secret, v_char);
    if (v_json ->> 'trainer_xp')::bigint = 6240 and (v_json ->> 'trainer_level')::integer = 14 then passed := passed + 1; else failed := failed || E'\n2 saved experience: ' || v_json::text; end if;

    -- 3. A save that does not send it (an older server) keeps it.
    v_int := public.character_save(v_server, v_secret, v_char, 1, '{"money": 5}'::jsonb);
    v_json := public.character_load(v_server, v_secret, v_char);
    if (v_json ->> 'trainer_xp')::bigint = 6240 and (v_json ->> 'money')::bigint = 5 then passed := passed + 1; else failed := failed || E'\n3 a save without experience lost it: ' || v_json::text; end if;

    -- 4. Never negative (the column's check).
    begin
        perform public.character_save(v_server, v_secret, v_char, 2, '{"trainer_xp": -1}'::jsonb);
        failed := failed || E'\n4 negative experience was stored';
    exception when others then
        passed := passed + 1;
    end;

    perform set_config('role', 'postgres', true);
    raise exception 'PT_TESTS % passed, % failed%', passed, coalesce(array_length(string_to_array(failed, E'\n'), 1), 1) - 1, failed;
end;
$test$;
