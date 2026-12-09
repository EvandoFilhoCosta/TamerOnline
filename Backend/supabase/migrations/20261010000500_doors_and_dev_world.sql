-- M5 (5 of 5): the four doors (characters-list, characters-create, play-request, ticket-redeem), the account row of a
-- new user, and the one development world.
-- Applied to the development project (<id-do-projeto>) on 2026-10-10 through the Supabase MCP.
--
-- PROVISIONAL (docs/testes-pendentes.md, 2026-10-10): ADR-026 puts these doors in Edge Functions. The session that wrote
-- them could apply SQL but not deploy functions, so the doors are database functions called through the API (rpc):
-- the rules are the same and live in one place (the pt_* functions of 20261010000400); an Edge Function, when it
-- comes, only forwards to them. Each door is SECURITY DEFINER with an empty search_path, takes the caller from
-- auth.uid() (never from an argument) and is the only thing a client role may execute.

create schema if not exists extensions;
create extension if not exists pgcrypto with schema extensions;

-- A new Auth user gets its account row.
create function public.pt_on_auth_user_created() returns trigger
    language plpgsql
    security definer
    set search_path = ''
as $$
begin
    insert into public.accounts (id) values (new.id) on conflict (id) do nothing;
    return new;
end;
$$;
revoke execute on function public.pt_on_auth_user_created() from public, anon, authenticated;
create trigger pt_auth_user_created after insert on auth.users
    for each row execute function public.pt_on_auth_user_created();

-- characters-list: the caller's living characters of a world.
create function public.characters_list(p_world smallint)
    returns table (id uuid, name text, body smallint, appearance jsonb, trainer_level integer, last_played_at timestamptz)
    language sql
    stable
    security definer
    set search_path = ''
as $$
    select c.id, c.name, c.body, c.appearance, c.trainer_level, c.last_played_at
      from public.characters c
     where c.account_id = (select auth.uid()) and c.world_id = p_world and c.deleted_at is null
     order by c.created_at;
$$;

-- characters-create: every rule is in pt_create_character.
create function public.characters_create(p_world smallint, p_name text, p_body smallint, p_appearance jsonb)
    returns uuid
    language plpgsql
    security definer
    set search_path = ''
as $$
begin
    if (select auth.uid()) is null then
        raise exception 'not_logged_in';
    end if;
    return public.pt_create_character((select auth.uid()), p_world, p_name, p_body, p_appearance);
end;
$$;

-- characters-delete: the name stays reserved for 30 days.
create function public.characters_delete(p_character uuid)
    returns boolean
    language plpgsql
    security definer
    set search_path = ''
as $$
begin
    if (select auth.uid()) is null then
        raise exception 'not_logged_in';
    end if;
    return public.pt_delete_character((select auth.uid()), p_character);
end;
$$;

-- play-request: picks the least full live server of the character's world and writes the ticket.
create function public.play_request(p_character uuid)
    returns table (ticket uuid, address text, server_id uuid)
    language plpgsql
    security definer
    set search_path = ''
as $$
declare
    v_account uuid := (select auth.uid());
    v_world smallint;
    v_server uuid;
    v_address text;
begin
    if v_account is null then
        raise exception 'not_logged_in';
    end if;
    select c.world_id into v_world from public.characters c where c.id = p_character and c.account_id = v_account and c.deleted_at is null;
    if v_world is null then
        raise exception 'character_missing';
    end if;
    select s.id, s.address into v_server, v_address
      from public.servers s
     where s.world_id = v_world and s.last_heartbeat > now() - interval '2 minutes'
     order by s.players, s.id
     limit 1;
    if v_server is null then
        raise exception 'no_server';
    end if;
    return query select public.pt_request_play(v_account, p_character, v_server), v_address, v_server;
end;
$$;

-- ticket-redeem: called by a game server with its own secret (never a user's token). A wrong secret and a bad ticket
-- give the same answer: null.
create function public.ticket_redeem(p_ticket uuid, p_server uuid, p_secret text)
    returns uuid
    language plpgsql
    security definer
    set search_path = ''
as $$
declare
    v_hash text;
begin
    select s.secret_hash into v_hash from public.servers s where s.id = p_server;
    if v_hash is null or p_secret is null or v_hash <> extensions.crypt(p_secret, v_hash) then
        return null;
    end if;
    return public.pt_redeem_ticket(p_ticket, p_server);
end;
$$;

revoke execute on function public.characters_list(smallint) from public, anon;
revoke execute on function public.characters_create(smallint, text, smallint, jsonb) from public, anon;
revoke execute on function public.characters_delete(uuid) from public, anon;
revoke execute on function public.play_request(uuid) from public, anon;
revoke execute on function public.ticket_redeem(uuid, uuid, text) from public, authenticated;
grant execute on function public.characters_list(smallint) to authenticated;
grant execute on function public.characters_create(smallint, text, smallint, jsonb) to authenticated;
grant execute on function public.characters_delete(uuid) to authenticated;
grant execute on function public.play_request(uuid) to authenticated;
grant execute on function public.ticket_redeem(uuid, uuid, text) to anon;

-- The one world of development: three characters per account (the user's answer of 2026-10-10).
insert into public.worlds (id, name, state, max_characters) values (1, 'Dev', 0, 3);
