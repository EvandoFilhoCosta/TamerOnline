-- Night item 22 (2026-10-19): guilds (docs/gdd/guildas.md).
-- Clients reach these tables only through the doors; the account always comes from the token.

-- Guilds ------------------------------------------------------------------------------------------------------------
create table public.guilds (
    id uuid primary key default gen_random_uuid(),
    world_id smallint not null references public.worlds (id),
    name text not null check (char_length(name) between 3 and 20),
    tag text not null check (char_length(tag) between 2 and 4),
    created_at timestamptz not null default now()
);
create unique index guilds_world_name on public.guilds (world_id, lower(name));
create unique index guilds_world_tag on public.guilds (world_id, lower(tag));

-- rank: 0 member, 1 officer, 2 leader (one leader per guild).
create table public.guild_members (
    guild_id uuid not null references public.guilds (id) on delete cascade,
    character_id uuid not null references public.characters (id) on delete cascade,
    rank smallint not null default 0 check (rank between 0 and 2),
    joined_at timestamptz not null default now(),
    primary key (guild_id, character_id)
);
create unique index guild_members_one_guild on public.guild_members (character_id);
create unique index guild_members_one_leader on public.guild_members (guild_id) where rank = 2;

create table public.guild_invites (
    id uuid primary key default gen_random_uuid(),
    guild_id uuid not null references public.guilds (id) on delete cascade,
    character_id uuid not null references public.characters (id) on delete cascade,
    by_character_id uuid not null references public.characters (id) on delete cascade,
    expires_at timestamptz not null default now() + interval '7 days',
    unique (guild_id, character_id)
);
alter table public.guilds enable row level security;
alter table public.guild_members enable row level security;
alter table public.guild_invites enable row level security;

-- The caller's own living character, or an exception.
create function public.pt_own_character(p_account uuid, p_character uuid)
    returns smallint language plpgsql stable set search_path = ''
as $$
declare
    v_world smallint;
begin
    select c.world_id into v_world from public.characters c
     where c.id = p_character and c.account_id = p_account and c.deleted_at is null;
    if v_world is null then raise exception 'not_your_character'; end if;
    return v_world;
end;
$$;

create function public.pt_guild_rank(p_character uuid, out o_guild uuid, out o_rank smallint)
    language sql stable set search_path = ''
as $$ select m.guild_id, m.rank from public.guild_members m where m.character_id = p_character; $$;

create function public.guild_create(p_character uuid, p_name text, p_tag text)
    returns uuid language plpgsql security definer set search_path = ''
as $$
declare
    v_world smallint := public.pt_own_character((select auth.uid()), p_character);
    v_guild uuid;
begin
    if exists (select 1 from public.guild_members m where m.character_id = p_character) then raise exception 'already_in_guild'; end if;
    insert into public.guilds (world_id, name, tag) values (v_world, btrim(p_name), upper(btrim(p_tag))) returning id into v_guild;
    insert into public.guild_members (guild_id, character_id, rank) values (v_guild, p_character, 2);
    return v_guild;
exception when unique_violation then
    raise exception 'name_taken';
end;
$$;

create function public.guild_invite(p_character uuid, p_target_name text)
    returns uuid language plpgsql security definer set search_path = ''
as $$
declare
    v_world smallint := public.pt_own_character((select auth.uid()), p_character);
    v_guild uuid; v_rank smallint; v_target uuid; v_invite uuid;
begin
    select o_guild, o_rank into v_guild, v_rank from public.pt_guild_rank(p_character);
    if v_guild is null or v_rank < 1 then raise exception 'not_officer'; end if;
    if (select count(*) from public.guild_members m where m.guild_id = v_guild) >= 50 then raise exception 'guild_full'; end if;
    select c.id into v_target from public.characters c
     where c.world_id = v_world and lower(c.name) = lower(btrim(p_target_name)) and c.deleted_at is null;
    if v_target is null then raise exception 'player_not_found'; end if;
    if exists (select 1 from public.guild_members m where m.character_id = v_target) then raise exception 'target_in_guild'; end if;
    insert into public.guild_invites (guild_id, character_id, by_character_id) values (v_guild, v_target, p_character)
    on conflict (guild_id, character_id) do update set expires_at = now() + interval '7 days', by_character_id = excluded.by_character_id
    returning id into v_invite;
    return v_invite;
end;
$$;

create function public.guild_answer(p_character uuid, p_invite uuid, p_accept boolean)
    returns boolean language plpgsql security definer set search_path = ''
as $$
declare
    v_guild uuid;
begin
    perform public.pt_own_character((select auth.uid()), p_character);
    select i.guild_id into v_guild from public.guild_invites i
     where i.id = p_invite and i.character_id = p_character and i.expires_at > now();
    if v_guild is null then raise exception 'invite_missing'; end if;
    delete from public.guild_invites where id = p_invite;
    if not coalesce(p_accept, false) then return false; end if;
    if exists (select 1 from public.guild_members m where m.character_id = p_character) then raise exception 'already_in_guild'; end if;
    if (select count(*) from public.guild_members m where m.guild_id = v_guild) >= 50 then raise exception 'guild_full'; end if;
    insert into public.guild_members (guild_id, character_id, rank) values (v_guild, p_character, 0);
    return true;
end;
$$;

-- Leaving: a leader with members hands the lead to the oldest officer (else the oldest member) first; the last one
-- out ends the guild.
create function public.guild_leave(p_character uuid)
    returns boolean language plpgsql security definer set search_path = ''
as $$
declare
    v_guild uuid; v_rank smallint; v_next uuid;
begin
    perform public.pt_own_character((select auth.uid()), p_character);
    select o_guild, o_rank into v_guild, v_rank from public.pt_guild_rank(p_character);
    if v_guild is null then raise exception 'not_in_guild'; end if;
    delete from public.guild_members where guild_id = v_guild and character_id = p_character;
    if not exists (select 1 from public.guild_members m where m.guild_id = v_guild) then
        delete from public.guilds where id = v_guild;
        return true;
    end if;
    if v_rank = 2 then
        select m.character_id into v_next from public.guild_members m where m.guild_id = v_guild
         order by m.rank desc, m.joined_at, m.character_id limit 1;
        update public.guild_members set rank = 2 where guild_id = v_guild and character_id = v_next;
    end if;
    return true;
end;
$$;

-- Officers and the leader remove members; only the leader removes officers.
create function public.guild_kick(p_character uuid, p_target uuid)
    returns boolean language plpgsql security definer set search_path = ''
as $$
declare
    v_guild uuid; v_rank smallint; v_target_rank smallint;
begin
    perform public.pt_own_character((select auth.uid()), p_character);
    select o_guild, o_rank into v_guild, v_rank from public.pt_guild_rank(p_character);
    select m.rank into v_target_rank from public.guild_members m where m.guild_id = v_guild and m.character_id = p_target;
    if v_guild is null or v_target_rank is null then raise exception 'not_in_guild'; end if;
    if p_target = p_character or v_rank < 1 or v_target_rank >= v_rank then raise exception 'not_allowed'; end if;
    delete from public.guild_members where guild_id = v_guild and character_id = p_target;
    return true;
end;
$$;

-- Only the leader names officers (1), takes it back (0) or hands the lead (2: the leader becomes an officer).
create function public.guild_set_rank(p_character uuid, p_target uuid, p_rank smallint)
    returns boolean language plpgsql security definer set search_path = ''
as $$
declare
    v_guild uuid; v_rank smallint;
begin
    perform public.pt_own_character((select auth.uid()), p_character);
    select o_guild, o_rank into v_guild, v_rank from public.pt_guild_rank(p_character);
    if v_guild is null or v_rank <> 2 or p_target = p_character or p_rank not between 0 and 2 then raise exception 'not_allowed'; end if;
    if not exists (select 1 from public.guild_members m where m.guild_id = v_guild and m.character_id = p_target) then raise exception 'not_in_guild'; end if;
    if p_rank = 2 then
        update public.guild_members set rank = 1 where guild_id = v_guild and character_id = p_character;
    end if;
    update public.guild_members set rank = p_rank where guild_id = v_guild and character_id = p_target;
    return true;
end;
$$;

create function public.guild_mine(p_character uuid)
    returns jsonb language plpgsql stable security definer set search_path = ''
as $$
declare
    v_guild uuid;
begin
    perform public.pt_own_character((select auth.uid()), p_character);
    select m.guild_id into v_guild from public.guild_members m where m.character_id = p_character;
    if v_guild is null then
        return jsonb_build_object('invites', coalesce((select jsonb_agg(jsonb_build_object('invite', i.id, 'guild', g.name, 'tag', g.tag))
            from public.guild_invites i join public.guilds g on g.id = i.guild_id
           where i.character_id = p_character and i.expires_at > now()), '[]'::jsonb));
    end if;
    return (select jsonb_build_object('guild', g.id, 'name', g.name, 'tag', g.tag,
        'members', (select jsonb_agg(jsonb_build_object('character', m.character_id, 'name', c.name, 'rank', m.rank,
                                                        'level', c.trainer_level,
                                                        'online', exists (select 1 from public.sessions s where s.character_id = m.character_id))
                                     order by m.rank desc, lower(c.name))
                      from public.guild_members m join public.characters c on c.id = m.character_id
                     where m.guild_id = g.id))
      from public.guilds g where g.id = v_guild);
end;
$$;

-- Who may call what.
revoke execute on function public.pt_own_character(uuid, uuid) from public, anon, authenticated;
revoke execute on function public.pt_guild_rank(uuid) from public, anon, authenticated;
revoke execute on function public.guild_create(uuid, text, text) from public, anon;
revoke execute on function public.guild_invite(uuid, text) from public, anon;
revoke execute on function public.guild_answer(uuid, uuid, boolean) from public, anon;
revoke execute on function public.guild_leave(uuid) from public, anon;
revoke execute on function public.guild_kick(uuid, uuid) from public, anon;
revoke execute on function public.guild_set_rank(uuid, uuid, smallint) from public, anon;
revoke execute on function public.guild_mine(uuid) from public, anon;
grant execute on function public.guild_create(uuid, text, text) to authenticated;
grant execute on function public.guild_invite(uuid, text) to authenticated;
grant execute on function public.guild_answer(uuid, uuid, boolean) to authenticated;
grant execute on function public.guild_leave(uuid) to authenticated;
grant execute on function public.guild_kick(uuid, uuid) to authenticated;
grant execute on function public.guild_set_rank(uuid, uuid, smallint) to authenticated;
grant execute on function public.guild_mine(uuid) to authenticated;
