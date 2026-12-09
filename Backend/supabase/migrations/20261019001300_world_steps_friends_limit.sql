-- Night items 20 and 43 (2026-10-19): the world's Ancient steps, and the friends limit of 50.

-- The twelve Ancient bosses of each world (docs/gdd/ilha-ancestrais.md): each born once; its death opens an island for
-- everyone and sets when the next one is born. Written only by a game server (the doors below).
create table public.world_steps (
    world_id smallint not null references public.worlds (id),
    step smallint not null check (step between 1 and 12),
    boss_key text not null check (char_length(boss_key) between 1 and 64),
    island_key text not null check (char_length(island_key) between 1 and 64),
    next_after_days smallint not null default 7 check (next_after_days between 0 and 365),
    born_at timestamptz,
    killed_at timestamptz,
    primary key (world_id, step)
);
comment on table public.world_steps is 'The Ancient bosses of a world, in order: born once, killed once; a kill opens island_key for everyone.';
alter table public.world_steps enable row level security;
-- No policy: nobody reads or writes the table directly; the doors do.

-- A game server records a kill: once per step; the next step is born next_after_days later.
create function public.pt_world_step_killed(p_world smallint, p_step smallint)
    returns boolean language plpgsql set search_path = ''
as $$
declare
    v_days smallint;
begin
    update public.world_steps set killed_at = now()
     where world_id = p_world and step = p_step and killed_at is null
    returning next_after_days into v_days;
    if not found then return false; end if;
    update public.world_steps set born_at = now() + make_interval(days => v_days)
     where world_id = p_world and step = (select min(s.step) from public.world_steps s where s.world_id = p_world and s.step > p_step)
       and born_at is null;
    return true;
end;
$$;

-- The server doors (the caller has the server id and its secret).
create function public.world_steps_for_server(p_server uuid, p_secret text, p_world smallint)
    returns jsonb language plpgsql stable security definer set search_path = ''
as $$
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    return coalesce((select jsonb_agg(jsonb_build_object('step', s.step, 'boss', s.boss_key, 'island', s.island_key,
                                                         'born_at', s.born_at, 'killed_at', s.killed_at) order by s.step)
                       from public.world_steps s where s.world_id = p_world), '[]'::jsonb);
end;
$$;

create function public.world_step_killed(p_server uuid, p_secret text, p_world smallint, p_step smallint)
    returns boolean language plpgsql security definer set search_path = ''
as $$
begin
    if not public.pt_server_ok(p_server, p_secret) then return null; end if;
    return public.pt_world_step_killed(p_world, p_step);
end;
$$;

-- What a player may know: the islands that are open.
create function public.world_islands(p_world smallint)
    returns table (step smallint, island_key text, opened_at timestamptz)
    language sql stable security definer set search_path = ''
as $$
    select s.step, s.island_key, s.killed_at from public.world_steps s
     where s.world_id = p_world and s.killed_at is not null order by s.step;
$$;

revoke execute on function public.pt_world_step_killed(smallint, smallint) from public, anon, authenticated;
revoke execute on function public.world_steps_for_server(uuid, text, smallint) from public, authenticated;
revoke execute on function public.world_step_killed(uuid, text, smallint, smallint) from public, authenticated;
grant execute on function public.world_steps_for_server(uuid, text, smallint) to anon;
grant execute on function public.world_step_killed(uuid, text, smallint, smallint) to anon;
revoke execute on function public.world_islands(smallint) from public, anon;
grant execute on function public.world_islands(smallint) to authenticated;

-- The first world's first step (a test line, PROVISIONAL like the game's: the island comes with the map).
insert into public.world_steps (world_id, step, boss_key, island_key, born_at)
select w.id, 1, 'Ancient_1', 'Island_Ancient_1', now() from public.worlds w order by w.id limit 1
on conflict do nothing;

-- Friends: 50 at most (the owner, 2026-10-19; requests stay unlimited). The same function with the new limit.
create or replace function public.pt_friends_answer(p_account uuid, p_request uuid, p_accept boolean)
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
    if (select count(*) from public.friends f where f.account_low = p_account or f.account_high = p_account) >= 50
       or (select count(*) from public.friends f where f.account_low = v_sender or f.account_high = v_sender) >= 50 then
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
revoke execute on function public.pt_friends_answer(uuid, uuid, boolean) from public, anon, authenticated;
