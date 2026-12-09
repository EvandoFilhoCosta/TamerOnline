-- M5, ADR-026 section 5 (4 of 4): the atomic pieces behind the four doors (20261010000500).
-- Applied to the development project (<id-do-projeto>) on 2026-10-10 through the Supabase MCP.
-- Each one is a single transaction. None is callable by a client role: execute is revoked from public, anon and
-- authenticated, and the Edge Functions call them as service_role.

-- Creates a character with every rule checked in one place: the name (3 to 16 letters and single spaces), the reserved
-- names of the world, the unique name among the living, the slots of the account in that world.
create function public.pt_create_character(p_account uuid, p_world smallint, p_name text, p_body smallint, p_appearance jsonb)
    returns uuid
    language plpgsql
    set search_path = ''
as $$
declare
    v_name text := btrim(regexp_replace(p_name, '\s+', ' ', 'g'));
    v_limit smallint;
    v_count integer;
    v_id uuid;
begin
    if v_name !~ '^[[:alpha:]]+( [[:alpha:]]+)*$' or char_length(v_name) not between 3 and 16 then
        raise exception 'name_invalid';
    end if;
    select max_characters into v_limit from public.worlds where id = p_world and state <> 2;
    if v_limit is null then
        raise exception 'world_closed';
    end if;
    -- One creation at a time per account: the slot count below can't race.
    perform 1 from public.accounts where id = p_account and deleted_at is null for update;
    if not found then
        raise exception 'account_missing';
    end if;
    select count(*) into v_count from public.characters where account_id = p_account and world_id = p_world and deleted_at is null;
    if v_count >= v_limit then
        raise exception 'no_slot';
    end if;
    if exists (select 1 from public.reserved_names where world_id = p_world and name = lower(v_name) and until > now()) then
        raise exception 'name_taken';
    end if;
    begin
        insert into public.characters (account_id, world_id, name, body, appearance)
        values (p_account, p_world, v_name, p_body, coalesce(p_appearance, '{}'::jsonb))
        returning id into v_id;
    exception when unique_violation then
        raise exception 'name_taken';
    end;
    return v_id;
end;
$$;

-- "Play": drops the account's earlier session and writes a ticket for one character on one server, good for 60 s.
create function public.pt_request_play(p_account uuid, p_character uuid, p_server uuid)
    returns uuid
    language plpgsql
    set search_path = ''
as $$
declare
    v_ticket uuid;
begin
    perform 1 from public.characters where id = p_character and account_id = p_account and deleted_at is null;
    if not found then
        raise exception 'character_missing';
    end if;
    delete from public.sessions where account_id = p_account;
    delete from public.play_tickets where character_id in (select id from public.characters where account_id = p_account);
    insert into public.play_tickets (character_id, server_id, expires_at)
    values (p_character, p_server, now() + interval '60 seconds')
    returning id into v_ticket;
    return v_ticket;
end;
$$;

-- The game server redeems a ticket in PreLogin: once, in time, and only on the server it was written for. Returns the
-- character, or null when the ticket is unknown, used, expired or for another server.
create function public.pt_redeem_ticket(p_ticket uuid, p_server uuid)
    returns uuid
    language plpgsql
    set search_path = ''
as $$
declare
    v_character uuid;
    v_account uuid;
begin
    update public.play_tickets
       set redeemed_at = now()
     where id = p_ticket and server_id = p_server and redeemed_at is null and expires_at > now()
    returning character_id into v_character;
    if v_character is null then
        return null;
    end if;
    select account_id into v_account from public.characters where id = v_character;
    insert into public.sessions (account_id, character_id, server_id)
    values (v_account, v_character, p_server)
    on conflict (account_id) do update
        set character_id = excluded.character_id, server_id = excluded.server_id, started_at = now(), last_seen_at = now();
    update public.characters set last_played_at = now() where id = v_character;
    return v_character;
end;
$$;

revoke execute on function public.pt_create_character(uuid, smallint, text, smallint, jsonb) from public, anon, authenticated;
revoke execute on function public.pt_request_play(uuid, uuid, uuid) from public, anon, authenticated;
revoke execute on function public.pt_redeem_ticket(uuid, uuid) from public, anon, authenticated;
revoke execute on function public.pt_forbid_change() from public, anon, authenticated;

-- Deleting a character keeps its row (the logs point at it) and holds its name for 30 days.
create function public.pt_delete_character(p_account uuid, p_character uuid)
    returns boolean
    language plpgsql
    set search_path = ''
as $$
declare
    v_world smallint;
    v_name text;
begin
    update public.characters set deleted_at = now()
     where id = p_character and account_id = p_account and deleted_at is null
    returning world_id, name into v_world, v_name;
    if v_world is null then
        return false;
    end if;
    delete from public.sessions where character_id = p_character;
    delete from public.play_tickets where character_id = p_character;
    insert into public.reserved_names (world_id, name, until)
    values (v_world, lower(v_name), now() + interval '30 days')
    on conflict (world_id, name) do update set until = excluded.until;
    return true;
end;
$$;
revoke execute on function public.pt_delete_character(uuid, uuid) from public, anon, authenticated;
