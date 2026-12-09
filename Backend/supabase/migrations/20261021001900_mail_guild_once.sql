-- Week list item 7 (2026-10-21): mail between players through the game server, and the guild's level and donations
-- (docs/gdd/guildas.md). Same recovery as the Market (20261021001800): every call that moves money or items carries a
-- request id the game server writes down first; the same id asked again answers the same, and after a crash
-- server_request_result tells what an unanswered request did.

-- Mail sent and taken through the game server, once per request.
create table public.server_requests (
    request_id uuid primary key,
    kind text not null check (kind in ('mail_send', 'mail_take')),
    character_id uuid not null references public.characters (id) on delete cascade,
    result jsonb not null,
    created_at timestamptz not null default now()
);
create index server_requests_character on public.server_requests (character_id, created_at);
comment on table public.server_requests is 'One row per mail call that reached the record: an asked-again request answers the same.';
alter table public.server_requests enable row level security;
create policy server_requests_no_client on public.server_requests
    for all to anon, authenticated using (false) with check (false);
revoke all on table public.server_requests from public, anon, authenticated;

-- The guild's experience (its level is the game's table, UPTGuildSettings) and each member's guild points.
alter table public.guilds add column xp bigint not null default 0 check (xp >= 0);
alter table public.guild_members add column points bigint not null default 0 check (points >= 0);
comment on column public.guilds.xp is 'Guild experience from donations; the level thresholds are game data (PROVISIONAL).';

create table public.guild_donations (
    request_id uuid primary key,
    guild_id uuid not null references public.guilds (id) on delete cascade,
    character_id uuid not null references public.characters (id) on delete cascade,
    tier smallint not null check (tier between 0 and 9),
    money bigint not null check (money >= 0),
    guild_xp bigint not null check (guild_xp >= 0),
    points bigint not null check (points >= 0),
    day date not null default ((now() at time zone 'utc')::date),
    created_at timestamptz not null default now()
);
create index guild_donations_member_day on public.guild_donations (character_id, day, tier);
create index guild_donations_guild_time on public.guild_donations (guild_id, created_at);
comment on table public.guild_donations is 'Each donation once (request id); its numbers come from the game server''s settings.';
alter table public.guild_donations enable row level security;
create policy guild_donations_no_client on public.guild_donations
    for all to anon, authenticated using (false) with check (false);
revoke all on table public.guild_donations from public, anon, authenticated;

create function public.mail_send_once(p_server uuid, p_secret text, p_request uuid, p_from uuid, p_to_name text, p_subject text,
    p_body text, p_money bigint, p_items jsonb)
    returns uuid language plpgsql security definer set search_path = ''
as $$
declare
    v_done public.server_requests%rowtype;
    v_mail uuid;
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    if p_request is null then raise exception 'invalid_request'; end if;
    select * into v_done from public.server_requests r where r.request_id = p_request;
    if found then
        if v_done.kind <> 'mail_send' or v_done.character_id <> p_from then raise exception 'request_mismatch'; end if;
        return (v_done.result ->> 'mail')::uuid;
    end if;
    v_mail := public.mail_send_for_server(p_server, p_secret, p_from, p_to_name, p_subject, p_body, p_money, p_items);
    if v_mail is null then raise exception 'mail_refused'; end if;
    insert into public.server_requests (request_id, kind, character_id, result)
    values (p_request, 'mail_send', p_from, jsonb_build_object('mail', v_mail));
    return v_mail;
end;
$$;

-- What a taken mail gave ({money, items}); the same request asked again gives it again (granted once by the server).
create function public.mail_take_once(p_server uuid, p_secret text, p_request uuid, p_character uuid, p_mail uuid)
    returns jsonb language plpgsql security definer set search_path = ''
as $$
declare
    v_done public.server_requests%rowtype;
    v_taken jsonb;
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    if p_request is null then raise exception 'invalid_request'; end if;
    select * into v_done from public.server_requests r where r.request_id = p_request;
    if found then
        if v_done.kind <> 'mail_take' or v_done.character_id <> p_character then raise exception 'request_mismatch'; end if;
        return v_done.result;
    end if;
    v_taken := public.mail_take_for_server(p_server, p_secret, p_character, p_mail);
    if v_taken is null then raise exception 'mail_not_found'; end if;
    insert into public.server_requests (request_id, kind, character_id, result)
    values (p_request, 'mail_take', p_character, v_taken);
    return v_taken;
end;
$$;

-- A donation of one tier: the server took the money first; the numbers are its settings'. Answers the guild's xp.
create function public.guild_donate_once(p_server uuid, p_secret text, p_request uuid, p_character uuid, p_tier smallint,
    p_money bigint, p_guild_xp bigint, p_points bigint, p_per_day int)
    returns bigint language plpgsql security definer set search_path = ''
as $$
declare
    v_guild uuid;
    v_xp bigint;
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    if p_request is null then raise exception 'invalid_request'; end if;
    if exists (select 1 from public.guild_donations d where d.request_id = p_request) then
        select g.xp into v_xp from public.guild_donations d join public.guilds g on g.id = d.guild_id
         where d.request_id = p_request and d.character_id = p_character;
        if not found then raise exception 'request_mismatch'; end if;
        return v_xp;
    end if;
    if p_tier is null or p_money is null or p_money < 0 or p_guild_xp is null or p_guild_xp < 0 or p_points is null
       or p_points < 0 or p_per_day is null or p_per_day < 1 then
        raise exception 'invalid_donation';
    end if;
    select m.guild_id into v_guild from public.guild_members m where m.character_id = p_character for update;
    if v_guild is null then raise exception 'not_in_guild'; end if;
    if (select count(*) from public.guild_donations d
         where d.character_id = p_character and d.tier = p_tier and d.day = (now() at time zone 'utc')::date) >= p_per_day then
        raise exception 'donation_limit';
    end if;
    insert into public.guild_donations (request_id, guild_id, character_id, tier, money, guild_xp, points)
    values (p_request, v_guild, p_character, p_tier, p_money, p_guild_xp, p_points);
    update public.guild_members set points = points + p_points where guild_id = v_guild and character_id = p_character;
    update public.guilds set xp = xp + p_guild_xp where id = v_guild returning xp into v_xp;
    return v_xp;
end;
$$;

-- After a crash: what an unanswered request did ({"kind", ...}), or null when it never reached the record.
create function public.server_request_result(p_server uuid, p_secret text, p_request uuid)
    returns jsonb language plpgsql stable security definer set search_path = ''
as $$
declare
    v_result jsonb;
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    select jsonb_build_object('kind', r.kind) || r.result into v_result from public.server_requests r where r.request_id = p_request;
    if v_result is not null then return v_result; end if;
    select jsonb_build_object('kind', 'guild_donate', 'money', d.money) into v_result
      from public.guild_donations d where d.request_id = p_request;
    return v_result;
end;
$$;

-- guild_mine (20261019001400) also tells the guild's xp, each member's points and gift of the week, and what this
-- character gave today by tier (the game's daily limit).
create or replace function public.guild_mine(p_character uuid)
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
    return (select jsonb_build_object('guild', g.id, 'name', g.name, 'tag', g.tag, 'xp', g.xp,
        'today', coalesce((select jsonb_object_agg(t.tier::text, t.n) from (
                  select d.tier, count(*) as n from public.guild_donations d
                   where d.character_id = p_character and d.day = (now() at time zone 'utc')::date group by d.tier) t), '{}'::jsonb),
        'members', (select jsonb_agg(jsonb_build_object('character', m.character_id, 'name', c.name, 'rank', m.rank,
                                                        'level', c.trainer_level, 'points', m.points,
                                                        'week', coalesce((select sum(d.money) from public.guild_donations d
                                                                           where d.guild_id = g.id and d.character_id = m.character_id
                                                                             and d.created_at > now() - interval '7 days'), 0),
                                                        'online', exists (select 1 from public.sessions s where s.character_id = m.character_id))
                                     order by m.rank desc, lower(c.name))
                      from public.guild_members m join public.characters c on c.id = m.character_id
                     where m.guild_id = g.id))
      from public.guilds g where g.id = v_guild);
end;
$$;

revoke execute on function public.mail_send_once(uuid, text, uuid, uuid, text, text, text, bigint, jsonb) from public, anon, authenticated;
revoke execute on function public.mail_take_once(uuid, text, uuid, uuid, uuid) from public, anon, authenticated;
revoke execute on function public.guild_donate_once(uuid, text, uuid, uuid, smallint, bigint, bigint, bigint, int) from public, anon, authenticated;
revoke execute on function public.server_request_result(uuid, text, uuid) from public, anon, authenticated;
grant execute on function public.mail_send_once(uuid, text, uuid, uuid, text, text, text, bigint, jsonb) to anon;
grant execute on function public.mail_take_once(uuid, text, uuid, uuid, uuid) to anon;
grant execute on function public.guild_donate_once(uuid, text, uuid, uuid, smallint, bigint, bigint, bigint, int) to anon;
grant execute on function public.server_request_result(uuid, text, uuid) to anon;
