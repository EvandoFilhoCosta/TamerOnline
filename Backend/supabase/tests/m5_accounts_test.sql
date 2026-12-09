-- M5 tests of the accounts, characters and tickets (ADR-026). Run it as the database owner (the Supabase MCP's
-- execute_sql, or psql): it is ONE block that always ends with an exception, so nothing it creates is kept.
-- The exception's text is the report: "PT_TESTS n passed, m failed" and one line per failed check.
do $test$
declare
    a uuid := gen_random_uuid();
    b uuid := gen_random_uuid();
    passed integer := 0;
    failed text := '';
    v_id uuid;
    v_other uuid;
    v_count integer;
    v_text text;
    v_server uuid;
    v_ticket uuid;
    v_until timestamptz;
    v_world smallint;

    -- helpers are inlined: plpgsql has no nested functions
begin
    -- Isolate routing from live development servers; all fixtures roll back.
    select candidate::smallint into v_world from generate_series(30000, 32767) candidate
    where not exists (select 1 from public.worlds where id = candidate) limit 1;
    if v_world is null then raise exception 'No free fixture world'; end if;
    insert into public.worlds (id, name, state, max_characters, dev_registration)
    values (v_world, 'pt-test-' || a::text, 0, 3, true);
    -- 1. Creating an account: an Auth user gets its accounts row.
    insert into auth.users (id, instance_id, aud, role, email) values
        (a, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-test-a@example.invalid'),
        (b, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-test-b@example.invalid');
    select count(*) into v_count from public.accounts where id in (a, b);
    if v_count = 2 then passed := passed + 1; else failed := failed || E'\n1 account rows: ' || v_count; end if;

    -- Everything below runs as the client role, with the caller in the token.
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);

    -- 2. Creating a character, and the list.
    v_id := public.characters_create(v_world, 'Ana  Souza', 0::smallint, '{}'::jsonb);
    select count(*), max(name) into v_count, v_text from public.characters_list(v_world);
    if v_count = 1 and v_text = 'Ana Souza' then passed := passed + 1; else failed := failed || E'\n2 create + list: ' || v_count || ' ' || coalesce(v_text, '?'); end if;

    -- 3. The same name in another case, by another account: taken.
    perform set_config('request.jwt.claims', json_build_object('sub', b, 'role', 'authenticated')::text, true);
    begin
        perform public.characters_create(v_world, 'ASH ketchum', 0::smallint, '{}'::jsonb);
        failed := failed || E'\n3 duplicate name in another case was accepted';
    exception when others then
        if sqlerrm = 'name_taken' then passed := passed + 1; else failed := failed || E'\n3 duplicate: ' || sqlerrm; end if;
    end;

    -- 4. The name rule: 3 to 16 letters, single spaces, no digits or signs.
    foreach v_text in array array['Ab', 'Ana2', 'Ana_K', 'Abcdefghijklmnopq', '   ', 'Ana-Souza', '9']
    loop
        begin
            perform public.characters_create(v_world, v_text, 0::smallint, '{}'::jsonb);
            failed := failed || E'\n4 bad name accepted: ' || v_text;
        exception when others then
            if sqlerrm = 'name_invalid' then passed := passed + 1; else failed := failed || E'\n4 name ' || v_text || ': ' || sqlerrm; end if;
        end;
    end loop;
    v_other := public.characters_create(v_world, 'José da Silva', 0::smallint, '{}'::jsonb); -- accents are letters
    if v_other is not null then passed := passed + 1; else failed := failed || E'\n4 accented name refused'; end if;

    -- 5. Three characters per account in this world.
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    v_other := public.characters_create(v_world, 'Caio', 0::smallint, '{}'::jsonb);
    perform public.characters_create(v_world, 'Bia', 0::smallint, '{}'::jsonb);
    begin
        perform public.characters_create(v_world, 'Gary', 0::smallint, '{}'::jsonb);
        failed := failed || E'\n5 a fourth character was accepted';
    exception when others then
        if sqlerrm = 'no_slot' then passed := passed + 1; else failed := failed || E'\n5 fourth: ' || sqlerrm; end if;
    end;

    -- 6. A deleted character frees its slot and holds its name for 30 days.
    if public.characters_delete(v_other) then passed := passed + 1; else failed := failed || E'\n6 delete refused'; end if;
    if public.characters_create(v_world, 'Gary', 0::smallint, '{}'::jsonb) is not null then passed := passed + 1; else failed := failed || E'\n6 slot not freed'; end if;
    perform set_config('request.jwt.claims', json_build_object('sub', b, 'role', 'authenticated')::text, true);
    begin
        perform public.characters_create(v_world, 'BROCK', 0::smallint, '{}'::jsonb);
        failed := failed || E'\n6 a reserved name was accepted';
    exception when others then
        if sqlerrm = 'name_taken' then passed := passed + 1; else failed := failed || E'\n6 reserved: ' || sqlerrm; end if;
    end;

    -- 7. RLS: B sees only its own rows, can't write a table, can't see what belongs to the server.
    select count(*) into v_count from public.characters;
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n7 B sees ' || v_count || ' characters'; end if;
    select count(*) into v_count from public.accounts;
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n7 B sees ' || v_count || ' accounts'; end if;
    select (select count(*) from public.reserved_names) + (select count(*) from public.servers) + (select count(*) from public.play_tickets) into v_count;
    if v_count = 0 then passed := passed + 1; else failed := failed || E'\n7 B sees server tables: ' || v_count; end if;
    begin
        insert into public.characters (account_id, world_id, name) values (b, v_world, 'Hacker');
        failed := failed || E'\n7 a direct insert was accepted';
    exception when others then
        passed := passed + 1;
    end;
    begin
        update public.characters set money = 999999 where account_id = b;
        get diagnostics v_count = row_count;
        if v_count = 0 then passed := passed + 1; else failed := failed || E'\n7 a direct update changed ' || v_count || ' rows'; end if;
    exception when others then
        passed := passed + 1;
    end;
    begin
        perform public.pt_create_character(b, v_world, 'Direct', 0::smallint, '{}'::jsonb);
        failed := failed || E'\n7 the inner function is callable by a client';
    exception when others then
        passed := passed + 1;
    end;
    begin
        perform public.characters_delete(v_id); -- A's character
        select count(*) into v_count from public.characters_list(v_world);
        passed := passed + 1;
    exception when others then
        failed := failed || E'\n7 delete of another account''s character raised: ' || sqlerrm;
    end;

    -- Back to the owner for the fixtures.
    perform set_config('role', 'postgres', true);
    select count(*) into v_count from public.characters where id = v_id and deleted_at is null;
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n7 B deleted A''s character'; end if;
    select until into v_until from public.reserved_names where world_id = v_world and name = 'brock';
    if v_until between now() + interval '29 days 23 hours' and now() + interval '30 days 1 hour' then passed := passed + 1; else failed := failed || E'\n6 reserved until ' || coalesce(v_until::text, 'null'); end if;
    update public.reserved_names set until = now() - interval '1 minute' where world_id = v_world and name = 'brock';
    insert into public.servers (world_id, region, address, secret_hash, last_heartbeat)
    values (v_world, 'dev', 'pt-test.invalid:1', extensions.crypt('s3cret', extensions.gen_salt('bf')), now()) returning id into v_server;

    -- 6b. After the 30 days the name is free again.
    perform set_config('role', 'authenticated', true);
    if public.characters_create(v_world, 'Caio', 0::smallint, '{}'::jsonb) is not null then passed := passed + 1; else failed := failed || E'\n6 expired reservation still holds'; end if;

    -- 8. Play: a ticket for one character on one server, once, in time; one session per account.
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    select ticket into v_ticket from public.play_request(v_id);
    if v_ticket is not null then passed := passed + 1; else failed := failed || E'\n8 no ticket'; end if;
    begin
        perform public.ticket_redeem(v_ticket, v_server, 's3cret');
        failed := failed || E'\n8 a signed-in user may call ticket_redeem';
    exception when others then
        passed := passed + 1;
    end;
    perform set_config('role', 'anon', true);
    perform set_config('request.jwt.claims', '{"role":"anon"}', true);
    if public.ticket_redeem(v_ticket, v_server, 'wrong') is null then passed := passed + 1; else failed := failed || E'\n8 a wrong secret redeemed'; end if;
    if public.ticket_redeem(v_ticket, v_server, 's3cret') = v_id then passed := passed + 1; else failed := failed || E'\n8 the right secret did not redeem'; end if;
    if public.ticket_redeem(v_ticket, v_server, 's3cret') is null then passed := passed + 1; else failed := failed || E'\n8 a ticket redeemed twice'; end if;
    begin
        perform public.characters_create(v_world, 'Anon', 0::smallint, '{}'::jsonb);
        failed := failed || E'\n8 anon may create a character';
    exception when others then
        passed := passed + 1;
    end;
    perform set_config('role', 'postgres', true);
    select count(*) into v_count from public.sessions where account_id = a and character_id = v_id;
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n8 sessions of A: ' || v_count; end if;
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    select ticket into v_ticket from public.play_request(v_id); -- logging in again drops the session
    perform set_config('role', 'postgres', true);
    select count(*) into v_count from public.sessions where account_id = a;
    if v_count = 0 then passed := passed + 1; else failed := failed || E'\n8 the earlier session survived a new play request'; end if;
    update public.play_tickets set expires_at = now() - interval '1 second' where id = v_ticket;
    perform set_config('role', 'anon', true);
    if public.ticket_redeem(v_ticket, v_server, 's3cret') is null then passed := passed + 1; else failed := failed || E'\n8 an expired ticket redeemed'; end if;
    perform set_config('role', 'postgres', true);

    -- 9. The logs are insert only.
    insert into public.economy_log (reason, money_delta) values ('test', 1);
    begin
        update public.economy_log set money_delta = 2 where reason = 'test';
        failed := failed || E'\n9 a log line was changed';
    exception when others then
        passed := passed + 1;
    end;

    raise exception 'PT_TESTS % passed, % failed%', passed, coalesce(array_length(string_to_array(failed, E'\n'), 1), 1) - 1, failed;
end;
$test$;
