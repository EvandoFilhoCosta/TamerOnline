-- Social, second part: the inner rules. No client role may execute any of these; the doors of social_doors call them.

-- Resolve a living character name in one world. A name is unique there among living characters.
create function public.pt_social_account_by_name(p_world smallint, p_name text)
    returns uuid
    language sql
    stable
    set search_path = ''
as $$
    select c.account_id
      from public.characters c
     where c.world_id = p_world and lower(c.name) = lower(btrim(p_name)) and c.deleted_at is null
     limit 1;
$$;

create function public.pt_friends_request(p_account uuid, p_world smallint, p_name text)
    returns uuid
    language plpgsql
    set search_path = ''
as $$
declare
    v_target uuid := public.pt_social_account_by_name(p_world, p_name);
    v_request uuid;
begin
    if not exists (select 1 from public.characters c where c.account_id = p_account and c.world_id = p_world and c.deleted_at is null) then
        raise exception 'world_missing';
    end if;
    if v_target is null then raise exception 'character_missing'; end if;
    if v_target = p_account then raise exception 'request_self'; end if;
    -- Lock both accounts in UUID order: opposite-direction requests cannot pass each other concurrently.
    perform 1 from public.accounts a where a.id in (p_account, v_target) order by a.id for update;
    if exists (select 1 from public.blocks b where (b.blocker_account_id = p_account and b.blocked_account_id = v_target)
                                                   or (b.blocker_account_id = v_target and b.blocked_account_id = p_account)) then
        raise exception 'blocked';
    end if;
    if exists (select 1 from public.friends f where f.account_low = least(p_account, v_target) and f.account_high = greatest(p_account, v_target)) then
        raise exception 'already_friends';
    end if;
    if exists (select 1 from public.friend_requests r where r.state = 0 and
              ((r.sender_account_id = p_account and r.target_account_id = v_target) or
               (r.sender_account_id = v_target and r.target_account_id = p_account))) then
        raise exception 'request_pending';
    end if;
    insert into public.friend_requests (sender_account_id, target_account_id, world_id)
    values (p_account, v_target, p_world) returning id into v_request;
    return v_request;
end;
$$;

create function public.pt_friends_answer(p_account uuid, p_request uuid, p_accept boolean)
    returns boolean
    language plpgsql
    set search_path = ''
as $$
declare
    v_sender uuid;
begin
    select r.sender_account_id into v_sender
      from public.friend_requests r
     where r.id = p_request and r.target_account_id = p_account and r.state = 0;
    if v_sender is null then raise exception 'request_missing'; end if;
    perform 1 from public.accounts a where a.id in (p_account, v_sender) order by a.id for update;
    perform 1 from public.friend_requests r
     where r.id = p_request and r.target_account_id = p_account and r.state = 0 for update;
    if not found then raise exception 'request_missing'; end if;
    if not coalesce(p_accept, false) then
        update public.friend_requests set state = 2, answered_at = now() where id = p_request;
        return false;
    end if;
    if exists (select 1 from public.blocks b where (b.blocker_account_id = p_account and b.blocked_account_id = v_sender)
                                                   or (b.blocker_account_id = v_sender and b.blocked_account_id = p_account)) then
        raise exception 'blocked';
    end if;
    if (select count(*) from public.friends f where f.account_low = p_account or f.account_high = p_account) >= 100
       or (select count(*) from public.friends f where f.account_low = v_sender or f.account_high = v_sender) >= 100 then
        raise exception 'friends_full';
    end if;
    insert into public.friends (account_low, account_high)
    values (least(p_account, v_sender), greatest(p_account, v_sender));
    update public.friend_requests set state = 1, answered_at = now() where id = p_request;
    return true;
exception when unique_violation then
    raise exception 'already_friends';
end;
$$;

create function public.pt_friends_remove(p_account uuid, p_other uuid)
    returns boolean
    language plpgsql
    set search_path = ''
as $$
begin
    delete from public.friends
     where account_low = least(p_account, p_other) and account_high = greatest(p_account, p_other);
    return found;
end;
$$;

create function public.pt_blocks_add(p_account uuid, p_world smallint, p_name text)
    returns uuid
    language plpgsql
    set search_path = ''
as $$
declare
    v_target uuid := public.pt_social_account_by_name(p_world, p_name);
begin
    if not exists (select 1 from public.characters c where c.account_id = p_account and c.world_id = p_world and c.deleted_at is null) then
        raise exception 'world_missing';
    end if;
    if v_target is null then raise exception 'character_missing'; end if;
    if v_target = p_account then raise exception 'block_self'; end if;
    perform 1 from public.accounts a where a.id in (p_account, v_target) order by a.id for update;
    insert into public.blocks (blocker_account_id, blocked_account_id)
    values (p_account, v_target) on conflict do nothing;
    delete from public.friends where account_low = least(p_account, v_target) and account_high = greatest(p_account, v_target);
    update public.friend_requests set state = 3, answered_at = now()
     where state = 0 and ((sender_account_id = p_account and target_account_id = v_target)
                      or (sender_account_id = v_target and target_account_id = p_account));
    return v_target;
end;
$$;

create function public.pt_blocks_remove(p_account uuid, p_other uuid)
    returns boolean
    language plpgsql
    set search_path = ''
as $$
begin
    delete from public.blocks where blocker_account_id = p_account and blocked_account_id = p_other;
    return found;
end;
$$;

create function public.pt_party_create(p_account uuid, p_character uuid)
    returns uuid
    language plpgsql
    set search_path = ''
as $$
declare
    v_world smallint;
    v_party uuid;
begin
    select c.world_id into v_world from public.characters c
     where c.id = p_character and c.account_id = p_account and c.deleted_at is null for update;
    if v_world is null then raise exception 'character_missing'; end if;
    if exists (select 1 from public.party_members m where m.character_id = p_character) then raise exception 'already_in_party'; end if;
    insert into public.parties (world_id, leader_character_id) values (v_world, p_character) returning id into v_party;
    insert into public.party_members (party_id, character_id) values (v_party, p_character);
    return v_party;
end;
$$;

create function public.pt_party_invite(p_account uuid, p_character uuid, p_target_name text)
    returns uuid
    language plpgsql
    set search_path = ''
as $$
declare
    v_party uuid;
    v_world smallint;
    v_target uuid;
    v_invite uuid;
begin
    select p.id, p.world_id into v_party, v_world
      from public.parties p join public.characters c on c.id = p.leader_character_id
     where p.leader_character_id = p_character and c.account_id = p_account and c.deleted_at is null
     for update of p;
    if v_party is null then raise exception 'not_party_leader'; end if;
    if (select count(*) from public.party_members m where m.party_id = v_party) >= 4 then raise exception 'party_full'; end if;
    select c.id into v_target from public.characters c
     where c.world_id = v_world and lower(c.name) = lower(btrim(p_target_name)) and c.deleted_at is null;
    if v_target is null then raise exception 'character_missing'; end if;
    if v_target = p_character then raise exception 'invite_self'; end if;
    if exists (select 1 from public.party_members m where m.character_id = v_target) then raise exception 'already_in_party'; end if;
    update public.party_invites set state = 2, answered_at = now()
     where target_character_id = v_target and state = 0 and expires_at <= now();
    begin
        insert into public.party_invites (party_id, inviter_character_id, target_character_id)
        values (v_party, p_character, v_target) returning id into v_invite;
    exception when unique_violation then
        raise exception 'invite_pending';
    end;
    return v_invite;
end;
$$;

create function public.pt_party_answer(p_account uuid, p_invite uuid, p_accept boolean)
    returns boolean
    language plpgsql
    set search_path = ''
as $$
declare
    v_party uuid;
    v_target uuid;
    v_party_world smallint;
    v_target_world smallint;
begin
    select i.party_id, i.target_character_id, p.world_id, c.world_id
      into v_party, v_target, v_party_world, v_target_world
      from public.party_invites i
      join public.parties p on p.id = i.party_id
      join public.characters c on c.id = i.target_character_id
     where i.id = p_invite and i.state = 0 and i.expires_at > now()
       and c.account_id = p_account and c.deleted_at is null
     for update of i, p;
    if v_party is null then raise exception 'invite_missing'; end if;
    if not coalesce(p_accept, false) then
        update public.party_invites set state = 2, answered_at = now() where id = p_invite;
        return false;
    end if;
    if v_target_world <> v_party_world then raise exception 'world_mismatch'; end if;
    if exists (select 1 from public.party_members m where m.character_id = v_target) then raise exception 'already_in_party'; end if;
    if (select count(*) from public.party_members m where m.party_id = v_party) >= 4 then raise exception 'party_full'; end if;
    insert into public.party_members (party_id, character_id) values (v_party, v_target);
    update public.party_invites set state = 1, answered_at = now() where id = p_invite;
    return true;
exception when unique_violation then
    raise exception 'already_in_party';
end;
$$;

create function public.pt_party_leave(p_account uuid, p_character uuid)
    returns boolean
    language plpgsql
    set search_path = ''
as $$
declare
    v_party uuid;
    v_leader uuid;
    v_next uuid;
begin
    select m.party_id, p.leader_character_id into v_party, v_leader
      from public.party_members m join public.parties p on p.id = m.party_id
      join public.characters c on c.id = m.character_id
     where m.character_id = p_character and c.account_id = p_account
     for update of p;
    if v_party is null then return false; end if;
    if v_leader = p_character then
        select m.character_id into v_next from public.party_members m
         where m.party_id = v_party and m.character_id <> p_character
         order by m.joined_at, m.character_id limit 1;
        if v_next is null then
            delete from public.parties where id = v_party;
            return true;
        end if;
        update public.parties set leader_character_id = v_next where id = v_party;
    end if;
    delete from public.party_members where party_id = v_party and character_id = p_character;
    return true;
end;
$$;

create function public.pt_party_kick(p_account uuid, p_character uuid, p_target uuid)
    returns boolean
    language plpgsql
    set search_path = ''
as $$
declare
    v_party uuid;
begin
    select p.id into v_party from public.parties p join public.characters c on c.id = p.leader_character_id
     where p.leader_character_id = p_character and c.account_id = p_account for update of p;
    if v_party is null then raise exception 'not_party_leader'; end if;
    if p_target = p_character then raise exception 'kick_self'; end if;
    delete from public.party_members where party_id = v_party and character_id = p_target;
    if not found then raise exception 'not_party_member'; end if;
    update public.party_invites set state = 2, answered_at = now()
     where party_id = v_party and target_character_id = p_target and state = 0;
    return true;
end;
$$;

create function public.pt_chat_send(p_account uuid, p_character uuid, p_channel text, p_target_name text, p_text text)
    returns bigint
    language plpgsql
    set search_path = ''
as $$
declare
    v_channel text := lower(btrim(p_channel));
    v_text text := btrim(p_text);
    v_world smallint;
    v_party uuid;
    v_target uuid;
    v_id bigint;
begin
    select c.world_id into v_world from public.characters c
     where c.id = p_character and c.account_id = p_account and c.deleted_at is null for update;
    if v_world is null then raise exception 'character_missing'; end if;
    if v_channel not in ('world', 'party', 'whisper') then raise exception 'channel_invalid'; end if;
    if v_text is null or char_length(v_text) not between 1 and 200 then raise exception 'message_invalid'; end if;
    if v_channel = 'world' then
        if exists (select 1 from public.chat_messages m where m.sender_character_id = p_character and m.channel = 'world'
                   and m.created_at > now() - interval '2 seconds') then raise exception 'rate_limited'; end if;
    else
        if (select count(*) from public.chat_messages m where m.sender_character_id = p_character and m.channel = v_channel
            and m.created_at > now() - interval '10 seconds') >= 5 then raise exception 'rate_limited'; end if;
    end if;
    if v_channel = 'party' then
        select m.party_id into v_party from public.party_members m where m.character_id = p_character;
        if v_party is null then raise exception 'not_party_member'; end if;
    elsif v_channel = 'whisper' then
        v_target := public.pt_social_account_by_name(v_world, p_target_name);
        if v_target is null then raise exception 'character_missing'; end if;
        if v_target = p_account then raise exception 'whisper_self'; end if;
        perform 1 from public.accounts a where a.id in (p_account, v_target) order by a.id for update;
        if exists (select 1 from public.blocks b where (b.blocker_account_id = p_account and b.blocked_account_id = v_target)
                                                       or (b.blocker_account_id = v_target and b.blocked_account_id = p_account)) then
            raise exception 'blocked';
        end if;
    end if;
    insert into public.chat_messages (world_id, sender_character_id, channel, party_id, target_account_id, text)
    values (v_world, p_character, v_channel, v_party, v_target, v_text) returning id into v_id;
    return v_id;
end;
$$;

create function public.pt_chat_purge_old()
    returns bigint
    language plpgsql
    set search_path = ''
as $$
declare
    v_count bigint;
begin
    delete from public.chat_messages where created_at < now() - interval '7 days';
    get diagnostics v_count = row_count;
    return v_count;
end;
$$;

revoke execute on function public.pt_social_account_by_name(smallint, text) from public, anon, authenticated;
revoke execute on function public.pt_friends_request(uuid, smallint, text) from public, anon, authenticated;
revoke execute on function public.pt_friends_answer(uuid, uuid, boolean) from public, anon, authenticated;
revoke execute on function public.pt_friends_remove(uuid, uuid) from public, anon, authenticated;
revoke execute on function public.pt_blocks_add(uuid, smallint, text) from public, anon, authenticated;
revoke execute on function public.pt_blocks_remove(uuid, uuid) from public, anon, authenticated;
revoke execute on function public.pt_party_create(uuid, uuid) from public, anon, authenticated;
revoke execute on function public.pt_party_invite(uuid, uuid, text) from public, anon, authenticated;
revoke execute on function public.pt_party_answer(uuid, uuid, boolean) from public, anon, authenticated;
revoke execute on function public.pt_party_leave(uuid, uuid) from public, anon, authenticated;
revoke execute on function public.pt_party_kick(uuid, uuid, uuid) from public, anon, authenticated;
revoke execute on function public.pt_chat_send(uuid, uuid, text, text, text) from public, anon, authenticated;
revoke execute on function public.pt_chat_purge_old() from public, anon, authenticated;
