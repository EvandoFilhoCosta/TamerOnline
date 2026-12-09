-- Social, third part: the doors. Clients reach the social tables only through these.

-- Authenticated client doors. The account always comes from the token, never from an argument.
create function public.friends_request(p_world smallint, p_name text)
    returns uuid language plpgsql security definer set search_path = ''
as $$ begin if (select auth.uid()) is null then raise exception 'not_logged_in'; end if;
    return public.pt_friends_request((select auth.uid()), p_world, p_name); end; $$;

create function public.friends_answer(p_request uuid, p_accept boolean)
    returns boolean language plpgsql security definer set search_path = ''
as $$ begin if (select auth.uid()) is null then raise exception 'not_logged_in'; end if;
    return public.pt_friends_answer((select auth.uid()), p_request, p_accept); end; $$;

create function public.friends_remove(p_account uuid)
    returns boolean language plpgsql security definer set search_path = ''
as $$ begin if (select auth.uid()) is null then raise exception 'not_logged_in'; end if;
    return public.pt_friends_remove((select auth.uid()), p_account); end; $$;

create function public.friends_list(p_world smallint)
    returns table (account_id uuid, names text[], online boolean)
    language sql stable security definer set search_path = ''
as $$
    select x.account_id,
           array_agg(c.name order by c.name),
           exists (select 1 from public.sessions s join public.characters sc on sc.id = s.character_id
                    where s.account_id = x.account_id and sc.world_id = p_world)
      from (select case when f.account_low = (select auth.uid()) then f.account_high else f.account_low end as account_id
              from public.friends f where f.account_low = (select auth.uid()) or f.account_high = (select auth.uid())) x
      join public.characters c on c.account_id = x.account_id and c.world_id = p_world and c.deleted_at is null
     where (select auth.uid()) is not null
     group by x.account_id order by min(lower(c.name));
$$;

create function public.blocks_add(p_world smallint, p_name text)
    returns uuid language plpgsql security definer set search_path = ''
as $$ begin if (select auth.uid()) is null then raise exception 'not_logged_in'; end if;
    return public.pt_blocks_add((select auth.uid()), p_world, p_name); end; $$;

create function public.blocks_remove(p_account uuid)
    returns boolean language plpgsql security definer set search_path = ''
as $$ begin if (select auth.uid()) is null then raise exception 'not_logged_in'; end if;
    return public.pt_blocks_remove((select auth.uid()), p_account); end; $$;

create function public.blocks_list()
    returns table (account_id uuid, names text[])
    language sql stable security definer set search_path = ''
as $$
    select b.blocked_account_id, coalesce(array_agg(c.name order by c.name) filter (where c.id is not null), '{}'::text[])
      from public.blocks b left join public.characters c on c.account_id = b.blocked_account_id and c.deleted_at is null
     where b.blocker_account_id = (select auth.uid())
     group by b.blocked_account_id order by b.blocked_account_id;
$$;

create function public.party_create(p_character uuid)
    returns uuid language plpgsql security definer set search_path = ''
as $$ begin if (select auth.uid()) is null then raise exception 'not_logged_in'; end if;
    return public.pt_party_create((select auth.uid()), p_character); end; $$;

create function public.party_invite(p_character uuid, p_target_name text)
    returns uuid language plpgsql security definer set search_path = ''
as $$ begin if (select auth.uid()) is null then raise exception 'not_logged_in'; end if;
    return public.pt_party_invite((select auth.uid()), p_character, p_target_name); end; $$;

create function public.party_answer(p_invite uuid, p_accept boolean)
    returns boolean language plpgsql security definer set search_path = ''
as $$ begin if (select auth.uid()) is null then raise exception 'not_logged_in'; end if;
    return public.pt_party_answer((select auth.uid()), p_invite, p_accept); end; $$;

create function public.party_leave(p_character uuid)
    returns boolean language plpgsql security definer set search_path = ''
as $$ begin if (select auth.uid()) is null then raise exception 'not_logged_in'; end if;
    return public.pt_party_leave((select auth.uid()), p_character); end; $$;

create function public.party_kick(p_character uuid, p_target uuid)
    returns boolean language plpgsql security definer set search_path = ''
as $$ begin if (select auth.uid()) is null then raise exception 'not_logged_in'; end if;
    return public.pt_party_kick((select auth.uid()), p_character, p_target); end; $$;

create function public.party_get(p_character uuid)
    returns table (party_id uuid, character_id uuid, name text, is_leader boolean, joined_at timestamptz)
    language sql stable security definer set search_path = ''
as $$
    select p.id, member.id, member.name, p.leader_character_id = member.id, m.joined_at
      from public.party_members mine
      join public.characters owner on owner.id = mine.character_id
      join public.parties p on p.id = mine.party_id
      join public.party_members m on m.party_id = p.id
      join public.characters member on member.id = m.character_id and member.deleted_at is null
     where mine.character_id = p_character and owner.account_id = (select auth.uid())
     order by m.joined_at, m.character_id;
$$;

create function public.chat_send(p_character uuid, p_channel text, p_target_name text, p_text text)
    returns bigint language plpgsql security definer set search_path = ''
as $$ begin if (select auth.uid()) is null then raise exception 'not_logged_in'; end if;
    return public.pt_chat_send((select auth.uid()), p_character, p_channel, p_target_name, p_text); end; $$;

create function public.chat_recent(p_character uuid, p_channel text, p_after timestamptz)
    returns table (id bigint, created_at timestamptz, sender_character_id uuid, sender_name text,
                   target_account_id uuid, text text)
    language plpgsql stable security definer set search_path = ''
as $$
declare
    v_account uuid := (select auth.uid());
    v_world smallint;
    v_party uuid;
    v_joined timestamptz;
    v_channel text := lower(btrim(p_channel));
    v_after timestamptz := greatest(coalesce(p_after, now() - interval '7 days'), now() - interval '7 days');
begin
    select c.world_id into v_world from public.characters c
     where c.id = p_character and c.account_id = v_account and c.deleted_at is null;
    if v_world is null then raise exception 'character_missing'; end if;
    if v_channel not in ('world', 'party', 'whisper') then raise exception 'channel_invalid'; end if;
    if v_channel = 'party' then
        select m.party_id, m.joined_at into v_party, v_joined from public.party_members m where m.character_id = p_character;
        if v_party is null then raise exception 'not_party_member'; end if;
        v_after := greatest(v_after, v_joined);
    end if;
    return query
    with chosen as (
        select m.id, m.created_at, m.sender_character_id, c.name as sender_name, m.target_account_id, m.text
          from public.chat_messages m join public.characters c on c.id = m.sender_character_id
         where m.channel = v_channel and m.created_at > v_after and
               ((v_channel = 'world' and m.world_id = v_world) or
                (v_channel = 'party' and m.party_id = v_party) or
                (v_channel = 'whisper' and m.world_id = v_world and
                 (c.account_id = v_account or m.target_account_id = v_account)))
         order by m.created_at desc, m.id desc limit 50
    )
    select chosen.id, chosen.created_at, chosen.sender_character_id, chosen.sender_name,
           chosen.target_account_id, chosen.text
      from chosen order by chosen.created_at, chosen.id;
end;
$$;

revoke execute on function public.friends_request(smallint, text) from public, anon;
revoke execute on function public.friends_answer(uuid, boolean) from public, anon;
revoke execute on function public.friends_remove(uuid) from public, anon;
revoke execute on function public.friends_list(smallint) from public, anon;
revoke execute on function public.blocks_add(smallint, text) from public, anon;
revoke execute on function public.blocks_remove(uuid) from public, anon;
revoke execute on function public.blocks_list() from public, anon;
revoke execute on function public.party_create(uuid) from public, anon;
revoke execute on function public.party_invite(uuid, text) from public, anon;
revoke execute on function public.party_answer(uuid, boolean) from public, anon;
revoke execute on function public.party_leave(uuid) from public, anon;
revoke execute on function public.party_kick(uuid, uuid) from public, anon;
revoke execute on function public.party_get(uuid) from public, anon;
revoke execute on function public.chat_send(uuid, text, text, text) from public, anon;
revoke execute on function public.chat_recent(uuid, text, timestamptz) from public, anon;
grant execute on function public.friends_request(smallint, text) to authenticated;
grant execute on function public.friends_answer(uuid, boolean) to authenticated;
grant execute on function public.friends_remove(uuid) to authenticated;
grant execute on function public.friends_list(smallint) to authenticated;
grant execute on function public.blocks_add(smallint, text) to authenticated;
grant execute on function public.blocks_remove(uuid) to authenticated;
grant execute on function public.blocks_list() to authenticated;
grant execute on function public.party_create(uuid) to authenticated;
grant execute on function public.party_invite(uuid, text) to authenticated;
grant execute on function public.party_answer(uuid, boolean) to authenticated;
grant execute on function public.party_leave(uuid) to authenticated;
grant execute on function public.party_kick(uuid, uuid) to authenticated;
grant execute on function public.party_get(uuid) to authenticated;
grant execute on function public.chat_send(uuid, text, text, text) to authenticated;
grant execute on function public.chat_recent(uuid, text, timestamptz) to authenticated;

-- Server doors: the caller has the server id and its secret, like character_load.
create function public.chat_purge_old(p_server uuid, p_secret text)
    returns bigint language plpgsql security definer set search_path = ''
as $$
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    return public.pt_chat_purge_old();
end;
$$;

create function public.party_members_for_server(p_server uuid, p_secret text, p_character uuid)
    returns jsonb language plpgsql stable security definer set search_path = ''
as $$
declare
    v_party uuid;
begin
    if not public.pt_server_ok(p_server, p_secret)
       or not exists (select 1 from public.sessions s where s.server_id = p_server and s.character_id = p_character) then
        return null;
    end if;
    select m.party_id into v_party from public.party_members m where m.character_id = p_character;
    if v_party is null then return '[]'::jsonb; end if;
    return coalesce((select jsonb_agg(m.character_id order by m.joined_at, m.character_id)
                     from public.party_members m where m.party_id = v_party), '[]'::jsonb);
end;
$$;

revoke execute on function public.chat_purge_old(uuid, text) from public, authenticated;
revoke execute on function public.party_members_for_server(uuid, text, uuid) from public, authenticated;
grant execute on function public.chat_purge_old(uuid, text) to anon;
grant execute on function public.party_members_for_server(uuid, text, uuid) to anon;

-- Added in the review (2026-10-12): what the Invites screen lists. The draft had no way to see what waits for an answer.
-- The pending friend requests of this account, both ways: who asked, or whom it asked.
create function public.friend_requests_list(p_world smallint)
    returns table (request_id uuid, account_id uuid, names text[], incoming boolean, created_at timestamptz)
    language sql stable security definer set search_path = ''
as $$
    select r.id, x.other,
           coalesce(array_agg(c.name order by c.name) filter (where c.id is not null), '{}'::text[]),
           r.target_account_id = (select auth.uid()), r.created_at
      from public.friend_requests r
      cross join lateral (select case when r.target_account_id = (select auth.uid())
                                      then r.sender_account_id else r.target_account_id end as other) x
      left join public.characters c on c.account_id = x.other and c.world_id = p_world and c.deleted_at is null
     where r.state = 0 and r.world_id = p_world
       and (r.target_account_id = (select auth.uid()) or r.sender_account_id = (select auth.uid()))
     group by r.id, x.other, r.target_account_id, r.created_at
     order by r.created_at;
$$;

-- The party invites waiting for one of this account's characters.
create function public.party_invites_list(p_character uuid)
    returns table (invite_id uuid, party_id uuid, inviter_name text, expires_at timestamptz)
    language sql stable security definer set search_path = ''
as $$
    select i.id, i.party_id, inviter.name, i.expires_at
      from public.party_invites i
      join public.characters me on me.id = i.target_character_id
      join public.characters inviter on inviter.id = i.inviter_character_id
     where i.target_character_id = p_character and me.account_id = (select auth.uid()) and me.deleted_at is null
       and i.state = 0 and i.expires_at > now()
     order by i.created_at;
$$;

revoke execute on function public.friend_requests_list(smallint) from public, anon;
revoke execute on function public.party_invites_list(uuid) from public, anon;
grant execute on function public.friend_requests_list(smallint) to authenticated;
grant execute on function public.party_invites_list(uuid) to authenticated;
