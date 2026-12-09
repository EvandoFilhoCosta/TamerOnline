-- M5 (2026-10-13): the game server's doors. A server proves itself with its own secret (never a user's token), as in
-- ticket_redeem: server_register_dev, server_heartbeat, character_load, character_save, session_end.
-- Applied to the development project (<id-do-projeto>) on 2026-10-13 through the Supabase MCP.
--
-- The game's records (FPTCreatureInstance, FPTItemInstance) travel whole in a "data" jsonb column: the game is the only
-- reader of it, so a new field of the record needs no migration. The typed columns next to it (species, shiny, nickname,
-- item id, count, place) are what the site and the logs query.

alter table public.worlds add column dev_registration boolean not null default false;
comment on column public.worlds.dev_registration is 'Development only: a server may register itself on this world (server_register_dev). Always false on a world with real players.';
update public.worlds set dev_registration = true where id = 1;

alter table public.creatures add column data jsonb not null default '{}'::jsonb;
alter table public.items add column data jsonb not null default '{}'::jsonb;
create unique index servers_world_address on public.servers (world_id, address);

-- True when p_secret is the secret of p_server.
create function public.pt_server_ok(p_server uuid, p_secret text)
    returns boolean
    language plpgsql
    stable
    set search_path = ''
as $$
declare
    v_hash text;
begin
    select s.secret_hash into v_hash from public.servers s where s.id = p_server;
    return v_hash is not null and p_secret is not null and v_hash = extensions.crypt(p_secret, v_hash);
end;
$$;
revoke execute on function public.pt_server_ok(uuid, text) from public, anon, authenticated;

-- A development server registers itself (or takes its row back after a restart) on a world that allows it.
create function public.server_register_dev(p_world smallint, p_address text, p_secret text)
    returns uuid
    language plpgsql
    security definer
    set search_path = ''
as $$
declare
    v_id uuid;
begin
    if not exists (select 1 from public.worlds w where w.id = p_world and w.dev_registration) then
        raise exception 'registration_closed';
    end if;
    if p_secret is null or char_length(p_secret) < 24 or p_address is null or char_length(p_address) not between 3 and 100 then
        raise exception 'bad_request';
    end if;
    insert into public.servers (world_id, region, address, secret_hash, last_heartbeat)
    values (p_world, 'dev', p_address, extensions.crypt(p_secret, extensions.gen_salt('bf')), now())
    on conflict (world_id, address) do update
        set secret_hash = excluded.secret_hash, last_heartbeat = now(), players = 0
    returning id into v_id;
    -- A restarted server holds nobody: the sessions it had are over.
    delete from public.sessions where server_id = v_id;
    return v_id;
end;
$$;

-- The heartbeat: keeps the server in play_request's list and answers with the characters that still have their
-- session here (an account that logged in elsewhere lost it: the server sends that player away).
create function public.server_heartbeat(p_server uuid, p_secret text, p_players integer)
    returns jsonb
    language plpgsql
    security definer
    set search_path = ''
as $$
begin
    if not public.pt_server_ok(p_server, p_secret) then
        return null;
    end if;
    update public.servers set last_heartbeat = now(), players = greatest(coalesce(p_players, 0), 0) where id = p_server;
    update public.sessions set last_seen_at = now() where server_id = p_server;
    return coalesce((select jsonb_agg(s.character_id) from public.sessions s where s.server_id = p_server), '[]'::jsonb);
end;
$$;

-- Everything the game needs of a character whose session is on this server. Null for a wrong secret or no session.
create function public.character_load(p_server uuid, p_secret text, p_character uuid)
    returns jsonb
    language plpgsql
    security definer
    set search_path = ''
as $$
declare
    v_out jsonb;
begin
    if not public.pt_server_ok(p_server, p_secret)
       or not exists (select 1 from public.sessions s where s.character_id = p_character and s.server_id = p_server) then
        return null;
    end if;
    select jsonb_build_object(
               'id', c.id, 'name', c.name, 'body', c.body, 'appearance', c.appearance,
               'trainer_level', c.trainer_level, 'money', c.money, 'region', c.region,
               'pos', jsonb_build_array(c.pos_x, c.pos_y, c.pos_z),
               'dex', c.dex, 'flags', c.flags, 'version', c.version, 'staff_role', a.staff_role,
               'creatures', coalesce((select jsonb_agg(jsonb_build_object('place', k.place, 'slot', k.slot, 'data', k.data) order by k.place, k.slot)
                                        from public.creatures k where k.owner_character_id = c.id), '[]'::jsonb),
               'items', coalesce((select jsonb_agg(i.data) from public.items i where i.owner_character_id = c.id), '[]'::jsonb))
      into v_out
      from public.characters c join public.accounts a on a.id = c.account_id
     where c.id = p_character and c.deleted_at is null;
    return v_out;
end;
$$;

-- Saves a character whole, in one transaction, only when p_version is still the stored one (optimistic: two servers
-- can never both write). Returns the new version; raises version_conflict or no_session.
create function public.character_save(p_server uuid, p_secret text, p_character uuid, p_version integer, p_data jsonb)
    returns integer
    language plpgsql
    security definer
    set search_path = ''
as $$
declare
    v_version integer;
begin
    if not public.pt_server_ok(p_server, p_secret)
       or not exists (select 1 from public.sessions s where s.character_id = p_character and s.server_id = p_server) then
        raise exception 'no_session';
    end if;
    update public.characters c
       set trainer_level = coalesce((p_data ->> 'trainer_level')::integer, c.trainer_level),
           money = coalesce((p_data ->> 'money')::bigint, c.money),
           body = coalesce((p_data ->> 'body')::smallint, c.body),
           appearance = coalesce(p_data -> 'appearance', c.appearance),
           region = coalesce(p_data ->> 'region', c.region),
           pos_x = coalesce((p_data -> 'pos' ->> 0)::real, c.pos_x),
           pos_y = coalesce((p_data -> 'pos' ->> 1)::real, c.pos_y),
           pos_z = coalesce((p_data -> 'pos' ->> 2)::real, c.pos_z),
           dex = coalesce(p_data -> 'dex', c.dex),
           flags = coalesce(p_data -> 'flags', c.flags),
           version = c.version + 1
     where c.id = p_character and c.deleted_at is null and c.version = p_version
    returning c.version into v_version;
    if v_version is null then
        raise exception 'version_conflict';
    end if;

    if p_data ? 'creatures' then
        delete from public.creatures k
         where k.owner_character_id = p_character
           and k.instance_id not in (select (e ->> 'id')::uuid from jsonb_array_elements(p_data -> 'creatures') e);
        -- Slots are rewritten in one go: the unique (owner, place, slot) is checked at the end of the transaction.
        insert into public.creatures (instance_id, owner_character_id, place, slot, species_id, nickname, shiny, data, updated_at)
        select (e ->> 'id')::uuid, p_character, (e ->> 'place')::smallint, (e ->> 'slot')::smallint, (e ->> 'species_id')::smallint,
               coalesce(e ->> 'nickname', ''), coalesce((e ->> 'shiny')::boolean, false), coalesce(e -> 'data', '{}'::jsonb), now()
          from jsonb_array_elements(p_data -> 'creatures') e
        on conflict (instance_id) do update
            set owner_character_id = excluded.owner_character_id, place = excluded.place, slot = excluded.slot,
                species_id = excluded.species_id, nickname = excluded.nickname, shiny = excluded.shiny,
                data = excluded.data, updated_at = now();
    end if;

    if p_data ? 'items' then
        delete from public.items i
         where i.owner_character_id = p_character
           and i.instance_id not in (select (e ->> 'id')::uuid from jsonb_array_elements(p_data -> 'items') e);
        insert into public.items (instance_id, owner_character_id, item_id, count, container_kind, slot, data, updated_at)
        select (e ->> 'id')::uuid, p_character, (e ->> 'item_id')::integer, (e ->> 'count')::integer,
               coalesce((e ->> 'container_kind')::smallint, 0), coalesce((e ->> 'slot')::integer, -1), coalesce(e -> 'data', '{}'::jsonb), now()
          from jsonb_array_elements(p_data -> 'items') e
        on conflict (instance_id) do update
            set owner_character_id = excluded.owner_character_id, owner_account_id = null, item_id = excluded.item_id,
                count = excluded.count, container_kind = excluded.container_kind, slot = excluded.slot,
                data = excluded.data, updated_at = now();
    end if;
    return v_version;
end;
$$;

-- The player left: the session ends (the account may log in anywhere again without waiting).
create function public.session_end(p_server uuid, p_secret text, p_character uuid)
    returns boolean
    language plpgsql
    security definer
    set search_path = ''
as $$
begin
    if not public.pt_server_ok(p_server, p_secret) then
        return false;
    end if;
    delete from public.sessions where character_id = p_character and server_id = p_server;
    return found;
end;
$$;

revoke execute on function public.server_register_dev(smallint, text, text) from public, authenticated;
revoke execute on function public.server_heartbeat(uuid, text, integer) from public, authenticated;
revoke execute on function public.character_load(uuid, text, uuid) from public, authenticated;
revoke execute on function public.character_save(uuid, text, uuid, integer, jsonb) from public, authenticated;
revoke execute on function public.session_end(uuid, text, uuid) from public, authenticated;
grant execute on function public.server_register_dev(smallint, text, text) to anon;
grant execute on function public.server_heartbeat(uuid, text, integer) to anon;
grant execute on function public.character_load(uuid, text, uuid) to anon;
grant execute on function public.character_save(uuid, text, uuid, integer, jsonb) to anon;
grant execute on function public.session_end(uuid, text, uuid) to anon;
