-- Night item 14 (2026-10-20): the guild's server door.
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
    v_secret text := 'pt-guild-server-secret';
    v_guild uuid;
    v_count integer;
    v_matches integer;
    passed integer := 0;
    failed text := '';
begin
    select candidate::smallint into v_world from generate_series(30000, 32766) candidate
     where not exists (select 1 from public.worlds where id = candidate) limit 1;
    insert into public.worlds (id, name, state, max_characters, dev_registration)
    values (v_world, 'pt-guild-server-' || a::text, 0, 3, false);
    insert into auth.users (id, instance_id, aud, role, email) values
        (a, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-guild-server-a-' || a || '@example.invalid'),
        (b, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-guild-server-b-' || a || '@example.invalid'),
        (c, '00000000-0000-0000-0000-000000000000', 'authenticated', 'authenticated', 'pt-guild-server-c-' || a || '@example.invalid');
    insert into public.characters (id, account_id, world_id, name, trainer_level) values
        (ca, a, v_world, 'Alice', 30), (cb, b, v_world, 'Bob', 50), (cc, c, v_world, 'Carol', 10);
    insert into public.servers (world_id, region, address, secret_hash, last_heartbeat)
    values (v_world, 'dev', 'pt-guild-server.invalid:1', extensions.crypt(v_secret, extensions.gen_salt('bf')), now())
    returning id into v_server;
    insert into public.guilds (world_id, name, tag) values (v_world, 'Lumina', 'LUM') returning id into v_guild;
    insert into public.guild_members (guild_id, character_id, rank) values (v_guild, ca, 2), (v_guild, cb, 0);

    perform set_config('role', 'anon', true);

    -- 1. A wrong secret reveals no membership.
    select count(*) into v_count from public.guild_members_for_server(v_server, 'wrong', array[ca, cb, cc]);
    if v_count = 0 then passed := passed + 1; else failed := failed || E'\n1 a wrong secret returned members: ' || v_count; end if;

    -- 2. The right secret returns exactly the two members, with their guild, tag and distinct ranks.
    select count(*), count(*) filter (
        where m.guild_id = v_guild and m.guild_tag = 'LUM'
          and ((m.character_id = ca and m.rank = 2) or (m.character_id = cb and m.rank = 0)))
      into v_count, v_matches
      from public.guild_members_for_server(v_server, v_secret, array[ca, cb, cc]) m;
    if v_count = 2 and v_matches = 2 then passed := passed + 1;
    else failed := failed || E'\n2 members: ' || v_count || ', matching guild/tag/ranks: ' || v_matches; end if;

    -- 3. A character without a guild has no row.
    select count(*) into v_count from public.guild_members_for_server(v_server, v_secret, array[cc]);
    if v_count = 0 then passed := passed + 1; else failed := failed || E'\n3 a character without a guild returned rows: ' || v_count; end if;

    -- 4. An empty request has no rows.
    select count(*) into v_count from public.guild_members_for_server(v_server, v_secret, array[]::uuid[]);
    if v_count = 0 then passed := passed + 1; else failed := failed || E'\n4 an empty array returned rows: ' || v_count; end if;

    perform set_config('role', 'postgres', true);
    raise exception 'PT_TESTS % passed, % failed%', passed,
        coalesce(array_length(string_to_array(failed, E'\n'), 1), 1) - 1, failed;
end;
$test$;
