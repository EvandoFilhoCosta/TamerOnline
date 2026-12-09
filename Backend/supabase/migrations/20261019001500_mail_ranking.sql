-- Night items 23 and 24 (2026-10-19): mail between players and the level ranking (docs/gdd/guildas.md).

-- Mail between players ------------------------------------------------------------------------------------------------
create table public.player_mail (
    id uuid primary key default gen_random_uuid(),
    world_id smallint not null references public.worlds (id),
    from_character_id uuid references public.characters (id) on delete set null,
    to_character_id uuid not null references public.characters (id) on delete cascade,
    subject text not null check (char_length(subject) between 1 and 40),
    body text not null default '' check (char_length(body) <= 500),
    money bigint not null default 0 check (money >= 0),
    items jsonb not null default '[]'::jsonb check (jsonb_typeof(items) = 'array'),
    sent_at timestamptz not null default now(),
    read_at timestamptz,
    taken_at timestamptz,
    expires_at timestamptz not null default now() + interval '30 days'
);
create index player_mail_inbox on public.player_mail (to_character_id, sent_at desc);
alter table public.player_mail enable row level security;

create function public.mail_inbox(p_character uuid)
    returns table (mail_id uuid, from_name text, subject text, body text, money bigint, items jsonb, sent_at timestamptz,
                   read_at timestamptz, taken_at timestamptz)
    language plpgsql stable security definer set search_path = ''
as $$
begin
    perform public.pt_own_character((select auth.uid()), p_character);
    return query
        select m.id, coalesce(c.name, ''), m.subject, m.body, m.money, m.items, m.sent_at, m.read_at, m.taken_at
          from public.player_mail m left join public.characters c on c.id = m.from_character_id
         where m.to_character_id = p_character and m.expires_at > now()
         order by m.sent_at desc limit 100;
end;
$$;

create function public.mail_read(p_character uuid, p_mail uuid)
    returns boolean language plpgsql security definer set search_path = ''
as $$
begin
    perform public.pt_own_character((select auth.uid()), p_character);
    update public.player_mail set read_at = coalesce(read_at, now()) where id = p_mail and to_character_id = p_character;
    return found;
end;
$$;

-- The game server sends (it has already taken the money and the items out of the sender) and hands out (once).
create function public.mail_send_for_server(p_server uuid, p_secret text, p_from uuid, p_to_name text, p_subject text, p_body text,
                                            p_money bigint, p_items jsonb)
    returns uuid language plpgsql security definer set search_path = ''
as $$
declare
    v_world smallint; v_to uuid; v_mail uuid;
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    select c.world_id into v_world from public.characters c where c.id = p_from and c.deleted_at is null;
    select c.id into v_to from public.characters c
     where c.world_id = v_world and lower(c.name) = lower(btrim(p_to_name)) and c.deleted_at is null;
    if v_to is null then raise exception 'player_not_found'; end if;
    if (select count(*) from public.player_mail m where m.to_character_id = v_to and m.expires_at > now() and m.taken_at is null) >= 100 then
        raise exception 'inbox_full';
    end if;
    insert into public.player_mail (world_id, from_character_id, to_character_id, subject, body, money, items)
    values (v_world, p_from, v_to, btrim(p_subject), coalesce(p_body, ''), greatest(coalesce(p_money, 0), 0), coalesce(p_items, '[]'::jsonb))
    returning id into v_mail;
    return v_mail;
end;
$$;

create function public.mail_take_for_server(p_server uuid, p_secret text, p_character uuid, p_mail uuid)
    returns jsonb language plpgsql security definer set search_path = ''
as $$
declare
    v_money bigint; v_items jsonb;
begin
    if not public.pt_server_ok(p_server, p_secret)
       or not exists (select 1 from public.sessions s where s.server_id = p_server and s.character_id = p_character) then
        return null;
    end if;
    update public.player_mail set taken_at = now(), read_at = coalesce(read_at, now())
     where id = p_mail and to_character_id = p_character and taken_at is null and expires_at > now()
    returning money, items into v_money, v_items;
    if not found then return null; end if;
    return jsonb_build_object('money', v_money, 'items', v_items);
end;
$$;

-- The level ranking ---------------------------------------------------------------------------------------------------
create function public.ranking_levels(p_world smallint, p_limit integer default 50)
    returns table (place bigint, name text, trainer_level integer, trainer_xp bigint, guild_tag text)
    language sql stable security definer set search_path = ''
as $$
    select row_number() over (order by c.trainer_level desc, c.trainer_xp desc, lower(c.name)),
           c.name, c.trainer_level, c.trainer_xp, g.tag
      from public.characters c
      left join public.guild_members m on m.character_id = c.id
      left join public.guilds g on g.id = m.guild_id
     where c.world_id = p_world and c.deleted_at is null
     order by c.trainer_level desc, c.trainer_xp desc, lower(c.name)
     limit least(greatest(coalesce(p_limit, 50), 1), 100);
$$;

-- Who may call what.
revoke execute on function public.mail_inbox(uuid) from public, anon;
revoke execute on function public.mail_read(uuid, uuid) from public, anon;
revoke execute on function public.ranking_levels(smallint, integer) from public, anon;
grant execute on function public.mail_inbox(uuid) to authenticated;
grant execute on function public.mail_read(uuid, uuid) to authenticated;
grant execute on function public.ranking_levels(smallint, integer) to authenticated;
revoke execute on function public.mail_send_for_server(uuid, text, uuid, text, text, text, bigint, jsonb) from public, authenticated;
revoke execute on function public.mail_take_for_server(uuid, text, uuid, uuid) from public, authenticated;
grant execute on function public.mail_send_for_server(uuid, text, uuid, text, text, text, bigint, jsonb) to anon;
grant execute on function public.mail_take_for_server(uuid, text, uuid, uuid) to anon;
