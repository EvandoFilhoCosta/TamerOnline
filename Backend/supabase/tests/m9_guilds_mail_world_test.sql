-- Night tests (2026-10-19): world steps, guilds, mail between players, the level ranking, the friends limit of 50.
-- Run as the database owner. One block that always ends with an exception, so every fixture row rolls back.
-- The exception's text is the report: "PT_TESTS n passed, m failed" and one line per failed check.
do $test$
declare
    a uuid := gen_random_uuid();
    b uuid := gen_random_uuid();
    c uuid := gen_random_uuid();
    ca uuid := gen_random_uuid();
    cb uuid := gen_random_uuid();
    cc uuid := gen_random_uuid();
    v_world smallint;
    v_server uuid;
    v_secret text := 'pt-night-secret';
    v_guild uuid;
    v_invite uuid;
    v_mail uuid;
    v_json jsonb;
    v_count integer;
    v_text text;
    i integer;
    passed integer := 0;
    failed text := '';
begin
    select candidate::smallint into v_world from generate_series(30000, 32766) candidate
     where not exists (select 1 from public.worlds where id = candidate) limit 1;
    insert into public.worlds (id, name, state, max_characters, dev_registration) values (v_world, 'pt-night-' || a::text, 0, 3, false);
    insert into auth.users (id, instance_id, aud, role, email) values
        (a, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-night-a-' || a || '@example.invalid'),
        (b, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-night-b-' || a || '@example.invalid'),
        (c, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-night-c-' || a || '@example.invalid');
    insert into public.characters (id, account_id, world_id, name, trainer_level) values
        (ca, a, v_world, 'Alice', 30), (cb, b, v_world, 'Bob', 50), (cc, c, v_world, 'Carol', 10);
    insert into public.servers (world_id, region, address, secret_hash, last_heartbeat)
    values (v_world, 'dev', 'pt-night.invalid:1', extensions.crypt(v_secret, extensions.gen_salt('bf')), now()) returning id into v_server;

    -- 1. World steps: a kill is recorded once; the next step is born seven days later; players see the open island.
    insert into public.world_steps (world_id, step, boss_key, island_key, born_at) values
        (v_world, 1, 'Ancient_1', 'Island_1', now()), (v_world, 2, 'Ancient_2', 'Island_2', null);
    perform set_config('role', 'anon', true);
    if public.world_step_killed(v_server, 'wrong', v_world, 1::smallint) is null then passed := passed + 1; else failed := failed || E'\n1 a wrong secret recorded a kill'; end if;
    if public.world_step_killed(v_server, v_secret, v_world, 1::smallint) then passed := passed + 1; else failed := failed || E'\n1 the kill was not recorded'; end if;
    if not public.world_step_killed(v_server, v_secret, v_world, 1::smallint) then passed := passed + 1; else failed := failed || E'\n1 a second kill was recorded'; end if;
    perform set_config('role', 'postgres', true);
    select (born_at > now() + interval '6 days') into v_text from public.world_steps where world_id = v_world and step = 2;
    if v_text = 'true' then passed := passed + 1; else failed := failed || E'\n1 the next boss is not born a week later'; end if;
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    select count(*) into v_count from public.world_islands(v_world);
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n1 open islands: ' || v_count; end if;

    -- 2. Guilds: create, a name taken, invite, answer, ranks, kick rules, leave hands the lead.
    v_guild := public.guild_create(ca, 'Lumina', 'lum');
    if v_guild is not null then passed := passed + 1; else failed := failed || E'\n2 create returned null'; end if;
    begin
        perform public.guild_create(cb, 'Bob guild', 'BB');
        failed := failed || E'\n2 a character of another account made a guild';
    exception when others then
        if sqlerrm = 'not_your_character' then passed := passed + 1; else failed := failed || E'\n2 other account: ' || sqlerrm; end if;
    end;
    v_invite := public.guild_invite(ca, 'Bob');
    perform set_config('request.jwt.claims', json_build_object('sub', b, 'role', 'authenticated')::text, true);
    begin
        perform public.guild_create(cb, 'lumina', 'XX');
        failed := failed || E'\n2 the same name twice';
    exception when others then
        if sqlerrm = 'name_taken' then passed := passed + 1; else failed := failed || E'\n2 name: ' || sqlerrm; end if;
    end;
    v_json := public.guild_mine(cb);
    if jsonb_array_length(v_json -> 'invites') = 1 then passed := passed + 1; else failed := failed || E'\n2 the invite is not listed'; end if;
    if public.guild_answer(cb, v_invite, true) then passed := passed + 1; else failed := failed || E'\n2 accept returned false'; end if;
    begin
        perform public.guild_kick(cb, ca);
        failed := failed || E'\n2 a member kicked the leader';
    exception when others then
        if sqlerrm = 'not_allowed' then passed := passed + 1; else failed := failed || E'\n2 member kick: ' || sqlerrm; end if;
    end;
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    if public.guild_set_rank(ca, cb, 1::smallint) then passed := passed + 1; else failed := failed || E'\n2 officer not named'; end if;
    v_json := public.guild_mine(ca);
    if jsonb_array_length(v_json -> 'members') = 2 and v_json ->> 'tag' = 'LUM' then passed := passed + 1; else failed := failed || E'\n2 members: ' || v_json::text; end if;
    perform public.guild_leave(ca);
    perform set_config('request.jwt.claims', json_build_object('sub', b, 'role', 'authenticated')::text, true);
    v_json := public.guild_mine(cb);
    select (m ->> 'rank')::integer into v_count from jsonb_array_elements(v_json -> 'members') m where m ->> 'name' = 'Bob';
    if v_count = 2 then passed := passed + 1; else failed := failed || E'\n2 the officer did not get the lead: ' || coalesce(v_count, -1); end if;

    -- 3. Mail: the server sends (once a character exists), the receiver lists and reads, the server hands it out once.
    perform set_config('role', 'anon', true);
    v_mail := public.mail_send_for_server(v_server, v_secret, ca, 'carol', 'Hi', 'A gift', 100, '[{"item_id": 1, "count": 2}]'::jsonb);
    if v_mail is not null then passed := passed + 1; else failed := failed || E'\n3 send returned null'; end if;
    begin
        perform public.mail_send_for_server(v_server, v_secret, ca, 'Nobody', 'Hi', '', 0, '[]'::jsonb);
        failed := failed || E'\n3 mail to nobody';
    exception when others then
        if sqlerrm = 'player_not_found' then passed := passed + 1; else failed := failed || E'\n3 nobody: ' || sqlerrm; end if;
    end;
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claims', json_build_object('sub', c, 'role', 'authenticated')::text, true);
    select count(*) into v_count from public.mail_inbox(cc) where from_name = 'Alice' and money = 100;
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n3 inbox: ' || v_count; end if;
    if public.mail_read(cc, v_mail) then passed := passed + 1; else failed := failed || E'\n3 read returned false'; end if;
    perform set_config('role', 'postgres', true);
    insert into public.sessions (account_id, character_id, server_id) values (c, cc, v_server);
    perform set_config('role', 'anon', true);
    v_json := public.mail_take_for_server(v_server, v_secret, cc, v_mail);
    if (v_json ->> 'money')::bigint = 100 then passed := passed + 1; else failed := failed || E'\n3 take: ' || coalesce(v_json::text, 'null'); end if;
    if public.mail_take_for_server(v_server, v_secret, cc, v_mail) is null then passed := passed + 1; else failed := failed || E'\n3 taken twice'; end if;

    -- 4. The ranking: by level, the guild's tag beside the name.
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    select string_agg(name || ':' || coalesce(guild_tag, '-'), ',' order by place) into v_text from public.ranking_levels(v_world, 10);
    if v_text = 'Bob:LUM,Alice:-,Carol:-' then passed := passed + 1; else failed := failed || E'\n4 ranking: ' || coalesce(v_text, 'null'); end if;

    -- 5. Friends: at 50 no request can be accepted (requests themselves are not limited).
    perform set_config('role', 'postgres', true);
    for i in 1..50 loop
        insert into auth.users (id, instance_id, aud, role, email)
        values (gen_random_uuid(), '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-night-f' || i || '-' || a || '@example.invalid')
        returning id into v_mail;
        insert into public.friends (account_low, account_high) values (least(a, v_mail), greatest(a, v_mail));
    end loop;
    insert into public.friend_requests (sender_account_id, target_account_id, world_id) values (b, a, v_world) returning id into v_invite;
    begin
        perform public.pt_friends_answer(a, v_invite, true);
        failed := failed || E'\n5 a 51st friend was accepted';
    exception when others then
        if sqlerrm = 'friends_full' then passed := passed + 1; else failed := failed || E'\n5 full: ' || sqlerrm; end if;
    end;

    perform set_config('role', 'postgres', true);
    raise exception 'PT_TESTS % passed, % failed%', passed,
        coalesce(array_length(string_to_array(failed, E'\n'), 1), 1) - 1, failed;
end;
$test$;
