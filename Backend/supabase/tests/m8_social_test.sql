-- Social tests: friends, blocks, parties and retained chat. Run as the database owner. This is one block and always
-- ends with an exception, so the temporary worlds, Auth users, social rows and messages are all rolled back.
-- The exception's text is the report: "PT_TESTS n passed, m failed" and one line per failed check.
do $test$
declare
    a uuid := gen_random_uuid();
    b uuid := gen_random_uuid();
    c uuid := gen_random_uuid();
    d uuid := gen_random_uuid();
    e uuid := gen_random_uuid();
    x uuid := gen_random_uuid();
    ca uuid := gen_random_uuid();
    cb uuid := gen_random_uuid();
    cc uuid := gen_random_uuid();
    cd uuid := gen_random_uuid();
    ce uuid := gen_random_uuid();
    cx uuid := gen_random_uuid();
    v_world smallint;
    v_other_world smallint;
    v_request uuid;
    v_invite uuid;
    v_party uuid;
    v_leader uuid;
    v_friend uuid;
    v_friend_accounts uuid[] := '{}'::uuid[];
    v_count integer;
    i integer;
    passed integer := 0;
    failed text := '';
begin
    -- Two fixture worlds outside the live rows. Everything rolls back with the final report exception.
    select candidate::smallint into v_world from generate_series(30000, 32766) candidate
     where not exists (select 1 from public.worlds where id = candidate) limit 1;
    select candidate::smallint into v_other_world from generate_series(v_world + 1, 32767) candidate
     where not exists (select 1 from public.worlds where id = candidate) limit 1;
    if v_world is null or v_other_world is null then raise exception 'No free fixture worlds'; end if;
    insert into public.worlds (id, name, state, max_characters, dev_registration) values
        (v_world, 'pt-social-' || a::text, 0, 3, false),
        (v_other_world, 'pt-social-other-' || a::text, 0, 3, false);

    insert into auth.users (id, instance_id, aud, role, email) values
        (a, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-social-a-' || a || '@example.invalid'),
        (b, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-social-b-' || a || '@example.invalid'),
        (c, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-social-c-' || a || '@example.invalid'),
        (d, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-social-d-' || a || '@example.invalid'),
        (e, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-social-e-' || a || '@example.invalid'),
        (x, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-social-x-' || a || '@example.invalid');
    insert into public.characters (id, account_id, world_id, name) values
        (ca, a, v_world, 'Alice'), (cb, b, v_world, 'Bob'), (cc, c, v_world, 'Carol'),
        (cd, d, v_world, 'Diana'), (ce, e, v_world, 'Erin'), (cx, x, v_other_world, 'Xander');

    -- 1. Request, duplicate request and request to oneself.
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    v_request := public.friends_request(v_world, 'Bob');
    if v_request is not null then passed := passed + 1; else failed := failed || E'\n1 request returned null'; end if;
    begin
        perform public.friends_request(v_world, 'Bob');
        failed := failed || E'\n1 duplicate request was accepted';
    exception when others then
        if sqlerrm = 'request_pending' then passed := passed + 1; else failed := failed || E'\n1 duplicate: ' || sqlerrm; end if;
    end;
    begin
        perform public.friends_request(v_world, 'Alice');
        failed := failed || E'\n1 request to self was accepted';
    exception when others then
        if sqlerrm = 'request_self' then passed := passed + 1; else failed := failed || E'\n1 self: ' || sqlerrm; end if;
    end;
    select count(*) into v_count from public.friend_requests_list(v_world) l where not l.incoming;
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n1 A outgoing list: ' || v_count; end if;

    -- 2. The target accepts and both account views contain the friendship; either account can remove it.
    perform set_config('request.jwt.claims', json_build_object('sub', b, 'role', 'authenticated')::text, true);
    select count(*) into v_count from public.friend_requests_list(v_world) l where l.incoming and l.names = array['Alice'];
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n2 B incoming list: ' || v_count; end if;
    if public.friends_answer(v_request, true) then passed := passed + 1; else failed := failed || E'\n2 accept returned false'; end if;
    select count(*) into v_count from public.friends_list(v_world);
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n2 B list count: ' || v_count; end if;
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    select count(*) into v_count from public.friends_list(v_world);
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n2 A list count: ' || v_count; end if;
    if public.friends_remove(b) then passed := passed + 1; else failed := failed || E'\n2 remove returned false'; end if;

    -- 3. A block in either direction prevents a new request and a whisper.
    perform set_config('request.jwt.claims', json_build_object('sub', b, 'role', 'authenticated')::text, true);
    perform public.blocks_add(v_world, 'Alice');
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    begin
        perform public.friends_request(v_world, 'Bob');
        failed := failed || E'\n3 blocked friend request was accepted';
    exception when others then
        if sqlerrm = 'blocked' then passed := passed + 1; else failed := failed || E'\n3 blocked request: ' || sqlerrm; end if;
    end;
    begin
        perform public.chat_send(ca, 'whisper', 'Bob', 'hello');
        failed := failed || E'\n3 blocked whisper was accepted';
    exception when others then
        if sqlerrm = 'blocked' then passed := passed + 1; else failed := failed || E'\n3 blocked whisper: ' || sqlerrm; end if;
    end;

    -- 4. Preload exactly 100 friends, then the 101st acceptance is refused atomically.
    perform set_config('role', 'postgres', true);
    for i in 1..101 loop
        v_friend := gen_random_uuid();
        v_friend_accounts := array_append(v_friend_accounts, v_friend);
        insert into auth.users (id, instance_id, aud, role, email)
        values (v_friend, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated',
                'pt-social-f-' || i || '-' || a || '@example.invalid');
        insert into public.characters (account_id, world_id, name)
        values (v_friend, v_world, 'Friend' || lpad(i::text, 3, '0'));
        if i <= 100 then
            insert into public.friends (account_low, account_high) values (least(a, v_friend), greatest(a, v_friend));
        end if;
    end loop;
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    v_request := public.friends_request(v_world, 'Friend101');
    perform set_config('request.jwt.claims', json_build_object('sub', v_friend_accounts[101], 'role', 'authenticated')::text, true);
    begin
        perform public.friends_answer(v_request, true);
        failed := failed || E'\n4 the 101st friend was accepted';
    exception when others then
        if sqlerrm = 'friends_full' then passed := passed + 1; else failed := failed || E'\n4 friend limit: ' || sqlerrm; end if;
    end;

    -- 5. A party accepts only same-world characters and stops at four members.
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    v_party := public.party_create(ca);
    begin
        perform public.party_invite(ca, 'Xander');
        failed := failed || E'\n5 cross-world invite was accepted';
    exception when others then
        if sqlerrm = 'character_missing' then passed := passed + 1; else failed := failed || E'\n5 cross-world: ' || sqlerrm; end if;
    end;
    v_invite := public.party_invite(ca, 'Bob');
    perform set_config('request.jwt.claims', json_build_object('sub', b, 'role', 'authenticated')::text, true);
    select count(*) into v_count from public.party_invites_list(cb) l where l.invite_id = v_invite and l.inviter_name = 'Alice';
    if v_count = 1 then passed := passed + 1; else failed := failed || E'\n5 B invite list: ' || v_count; end if;
    select count(*) into v_count from public.party_invites_list(ca);
    if v_count = 0 then passed := passed + 1; else failed := failed || E'\n5 B read the invites of another account: ' || v_count; end if;
    perform public.party_answer(v_invite, true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    v_invite := public.party_invite(ca, 'Carol');
    perform set_config('request.jwt.claims', json_build_object('sub', c, 'role', 'authenticated')::text, true);
    perform public.party_answer(v_invite, true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    v_invite := public.party_invite(ca, 'Diana');
    perform set_config('request.jwt.claims', json_build_object('sub', d, 'role', 'authenticated')::text, true);
    perform public.party_answer(v_invite, true);
    select count(*) into v_count from public.party_get(cd);
    if v_count = 4 then passed := passed + 1; else failed := failed || E'\n5 party size: ' || v_count; end if;
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    begin
        perform public.party_invite(ca, 'Erin');
        failed := failed || E'\n5 fifth member was invited';
    exception when others then
        if sqlerrm = 'party_full' then passed := passed + 1; else failed := failed || E'\n5 party full: ' || sqlerrm; end if;
    end;

    -- 6. Only the leader kicks. When the leader leaves, a remaining member leads; the final leave deletes the party.
    perform set_config('request.jwt.claims', json_build_object('sub', b, 'role', 'authenticated')::text, true);
    begin
        perform public.party_kick(cb, cc);
        failed := failed || E'\n6 a non-leader kicked';
    exception when others then
        if sqlerrm = 'not_party_leader' then passed := passed + 1; else failed := failed || E'\n6 non-leader kick: ' || sqlerrm; end if;
    end;
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    if public.party_kick(ca, cd) then passed := passed + 1; else failed := failed || E'\n6 leader kick returned false'; end if;
    if public.party_leave(ca) then passed := passed + 1; else failed := failed || E'\n6 leader leave returned false'; end if;
    perform set_config('role', 'postgres', true);
    select leader_character_id into v_leader from public.parties where id = v_party;
    if v_leader in (cb, cc) then passed := passed + 1; else failed := failed || E'\n6 no remaining leader'; end if;
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claims', json_build_object('sub', b, 'role', 'authenticated')::text, true);
    perform public.party_leave(cb);
    perform set_config('request.jwt.claims', json_build_object('sub', c, 'role', 'authenticated')::text, true);
    perform public.party_leave(cc);
    perform set_config('role', 'postgres', true);
    select count(*) into v_count from public.parties where id = v_party;
    if v_count = 0 then passed := passed + 1; else failed := failed || E'\n6 empty party survived'; end if;

    -- 7. Stored chat enforces length and rate. A character outside the party cannot read its channel.
    perform set_config('role', 'authenticated', true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    v_party := public.party_create(ca);
    v_invite := public.party_invite(ca, 'Bob');
    perform set_config('request.jwt.claims', json_build_object('sub', b, 'role', 'authenticated')::text, true);
    perform public.party_answer(v_invite, true);
    perform set_config('request.jwt.claims', json_build_object('sub', a, 'role', 'authenticated')::text, true);
    begin
        perform public.chat_send(ca, 'world', null, repeat('x', 201));
        failed := failed || E'\n7 a 201-character message was accepted';
    exception when others then
        if sqlerrm = 'message_invalid' then passed := passed + 1; else failed := failed || E'\n7 length: ' || sqlerrm; end if;
    end;
    for i in 1..5 loop
        perform public.chat_send(ca, 'party', null, 'party ' || i);
    end loop;
    begin
        perform public.chat_send(ca, 'party', null, 'party 6');
        failed := failed || E'\n7 sixth party message in ten seconds was accepted';
    exception when others then
        if sqlerrm = 'rate_limited' then passed := passed + 1; else failed := failed || E'\n7 rate: ' || sqlerrm; end if;
    end;
    perform set_config('request.jwt.claims', json_build_object('sub', e, 'role', 'authenticated')::text, true);
    begin
        perform * from public.chat_recent(ce, 'party', now() - interval '1 minute');
        failed := failed || E'\n7 a non-member read party chat';
    exception when others then
        if sqlerrm = 'not_party_member' then passed := passed + 1; else failed := failed || E'\n7 party read: ' || sqlerrm; end if;
    end;

    -- 8. RLS hides every social table and no inner function is executable by an authenticated client.
    select (select count(*) from public.friend_requests) + (select count(*) from public.friends) +
           (select count(*) from public.blocks) + (select count(*) from public.parties) +
           (select count(*) from public.party_members) + (select count(*) from public.party_invites) +
           (select count(*) from public.chat_messages) into v_count;
    if v_count = 0 then passed := passed + 1; else failed := failed || E'\n8 client selected ' || v_count || ' social rows'; end if;
    begin
        perform public.pt_party_create(e, ce);
        failed := failed || E'\n8 client called an inner function';
    exception when others then
        passed := passed + 1;
    end;

    -- 9. Anon has no execute privilege on any client door. Server doors remain anon-only but still require a secret.
    perform set_config('role', 'postgres', true);
    select count(*) into v_count from (values
        ('friends_request(smallint,text)'), ('friends_answer(uuid,boolean)'), ('friends_remove(uuid)'),
        ('friends_list(smallint)'), ('blocks_add(smallint,text)'), ('blocks_remove(uuid)'), ('blocks_list()'),
        ('party_create(uuid)'), ('party_invite(uuid,text)'), ('party_answer(uuid,boolean)'), ('party_leave(uuid)'),
        ('party_kick(uuid,uuid)'), ('party_get(uuid)'), ('chat_send(uuid,text,text,text)'),
        ('chat_recent(uuid,text,timestamp with time zone)'), ('friend_requests_list(smallint)'),
        ('party_invites_list(uuid)')) f(signature)
     where has_function_privilege('anon', 'public.' || f.signature, 'execute');
    if v_count = 0 then passed := passed + 1; else failed := failed || E'\n9 anon client-door privileges: ' || v_count; end if;
    perform set_config('role', 'anon', true);
    perform set_config('request.jwt.claims', '{"role":"anon"}', true);
    begin
        perform * from public.friends_list(v_world);
        failed := failed || E'\n9 anon called friends_list';
    exception when others then
        passed := passed + 1;
    end;

    perform set_config('role', 'postgres', true);
    raise exception 'PT_TESTS % passed, % failed%', passed,
        coalesce(array_length(string_to_array(failed, E'\n'), 1), 1) - 1, failed;
end;
$test$;
