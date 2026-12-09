-- M5 tests of the save format, the mail and the once-per-character records (20261014000800). Run it as the database
-- owner (the Supabase MCP's execute_sql, or psql): ONE block that always ends with an exception, so nothing is kept.
do $test$
declare
    a uuid := gen_random_uuid();
    passed integer := 0;
    failed text := '';
    v_char uuid;
    v_server uuid;
    v_ticket uuid;
    v_json jsonb;
    v_int integer;
    v_appearance jsonb;
    v_secret text := 'pt-test-secret-0123456789abcdef';
    m1 uuid := gen_random_uuid();
    m2 uuid := gen_random_uuid();
begin
    insert into auth.users (id, instance_id, aud, role, email) values
        (a, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-test-f@example.invalid');
    v_char := public.pt_create_character(a, 1::smallint, 'Formater', 0::smallint, '{}'::jsonb);
    perform set_config('role', 'anon', true);
    perform set_config('request.jwt.claims', '{"role":"anon"}', true);
    v_server := public.server_register_dev(1::smallint, 'pt-test.invalid:5', v_secret);
    perform set_config('role', 'postgres', true);
    v_ticket := public.pt_request_play(a, v_char, v_server);
    perform set_config('role', 'anon', true);
    perform public.ticket_redeem(v_ticket, v_server, v_secret);

    -- 1. A character that was never saved, or saved before this migration, is format 1 with no mail and no records.
    v_json := public.character_load(v_server, v_secret, v_char);
    if (v_json ->> 'format')::integer = 1 and v_json -> 'mail' = '[]'::jsonb and v_json -> 'records' = '[]'::jsonb then passed := passed + 1;
    else failed := failed || E'\n1 a new character: ' || v_json::text; end if;

    -- 2. A save in the old shape (no format, no mail, no records) still lands and stays format 1.
    v_int := public.character_save(v_server, v_secret, v_char, 0, '{"money": 10, "creatures": [], "items": []}'::jsonb);
    v_json := public.character_load(v_server, v_secret, v_char);
    if v_int = 1 and (v_json ->> 'format')::integer = 1 and (v_json ->> 'money')::bigint = 10 then passed := passed + 1;
    else failed := failed || E'\n2 an old-shape save: ' || v_json::text; end if;

    -- 3. The current shape: the format, two mails, two records.
    v_int := public.character_save(v_server, v_secret, v_char, 1, jsonb_build_object('format', 2,
        'mail', jsonb_build_array(jsonb_build_object('id', m1, 'subject_key', 'Mail.Overflow', 'money', 5, 'data', jsonb_build_object('MailId', m1, 'Money', 5)),
                                  jsonb_build_object('id', m2, 'subject_key', 'Mail.Reward', 'money', 0, 'data', jsonb_build_object('MailId', m2))),
        'records', '["chest.L_Dev.Chest_Test", "quest.first"]'::jsonb));
    v_json := public.character_load(v_server, v_secret, v_char);
    if v_int = 2 and (v_json ->> 'format')::integer = 2 and jsonb_array_length(v_json -> 'mail') = 2 and jsonb_array_length(v_json -> 'records') = 2
       and (v_json ->> 'money')::bigint = 10 then passed := passed + 1;
    else failed := failed || E'\n3 the current shape: ' || v_json::text; end if;

    -- 4. A claimed mail is gone from the next save: it leaves the table. A record never leaves, even when not sent again.
    v_int := public.character_save(v_server, v_secret, v_char, 2, jsonb_build_object('format', 2,
        'mail', jsonb_build_array(jsonb_build_object('id', m2, 'subject_key', 'Mail.Reward', 'data', jsonb_build_object('MailId', m2))),
        'records', '["quest.first"]'::jsonb));
    v_json := public.character_load(v_server, v_secret, v_char);
    if jsonb_array_length(v_json -> 'mail') = 1 and v_json -> 'mail' -> 0 ->> 'MailId' = m2::text and jsonb_array_length(v_json -> 'records') = 2 then passed := passed + 1;
    else failed := failed || E'\n4 after a claim: ' || v_json::text; end if;

    -- 5. A save that does not mention mail or records keeps both.
    v_int := public.character_save(v_server, v_secret, v_char, 3, '{"money": 11}'::jsonb);
    v_json := public.character_load(v_server, v_secret, v_char);
    if jsonb_array_length(v_json -> 'mail') = 1 and jsonb_array_length(v_json -> 'records') = 2 and (v_json ->> 'format')::integer = 2 then passed := passed + 1;
    else failed := failed || E'\n5 a partial save: ' || v_json::text; end if;

    -- 6. The same record twice is one record.
    v_int := public.character_save(v_server, v_secret, v_char, 4, '{"records": ["quest.first", "quest.first"]}'::jsonb);
    v_json := public.character_load(v_server, v_secret, v_char);
    if jsonb_array_length(v_json -> 'records') = 2 then passed := passed + 1; else failed := failed || E'\n6 a repeated record: ' || v_json::text; end if;

    -- 7. New part ids, palette indices and sliders survive the actual server RPCs.
    -- This checks JSON storage, not client parsing, visual assembly or multiplayer replication.
    v_appearance := '{"BodyId":1,"Parts":[0,1,0,0,0],"HairColor":3,"EyeColor":2,"Sliders":[200,128,128]}'::jsonb;
    v_int := public.character_save(v_server, v_secret, v_char, 5, jsonb_build_object('appearance', v_appearance));
    v_json := public.character_load(v_server, v_secret, v_char);
    if v_int = 6 and v_json -> 'appearance' = v_appearance then passed := passed + 1;
    else failed := failed || E'\n7 part appearance did not round-trip'; end if;

    -- 8. A partial save preserves that appearance.
    v_int := public.character_save(v_server, v_secret, v_char, 6, '{"money":12}'::jsonb);
    v_json := public.character_load(v_server, v_secret, v_char);
    if v_int = 7 and v_json -> 'appearance' = v_appearance then passed := passed + 1;
    else failed := failed || E'\n8 partial save lost appearance'; end if;

    -- 9. Legacy appearance payloads remain supported without injecting new part ids.
    v_appearance := '{"BodyId":1}'::jsonb;
    v_int := public.character_save(v_server, v_secret, v_char, 7, jsonb_build_object('appearance', v_appearance));
    v_json := public.character_load(v_server, v_secret, v_char);
    if v_int = 8 and v_json -> 'appearance' = v_appearance then passed := passed + 1;
    else failed := failed || E'\n9 legacy appearance did not round-trip'; end if;

    perform set_config('role', 'postgres', true);
    raise exception 'PT_TESTS % passed, % failed%', passed, coalesce(array_length(string_to_array(failed, E'\n'), 1), 1) - 1, failed;
end;
$test$;
