-- M5 (2026-10-14): the save has a format number, and it now carries the system mail and the once-per-character records.
-- Applied to the development project (<id-do-projeto>) on 2026-10-14 through the Supabase MCP.
--
-- save_format is written by the game (PTCharacterSnapshot::CurrentFormat). A character saved before this migration has
-- format 1: no mail, no records; the game reads it as it is and saves it back as the current format.

alter table public.characters add column save_format integer not null default 1;
comment on column public.characters.save_format is 'The format of the stored save, written by the game server. 1 = before mail and records were saved.';
alter table public.mail add column data jsonb not null default '{}'::jsonb;

create or replace function public.character_load(p_server uuid, p_secret text, p_character uuid)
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
               'format', c.save_format,
               'mail', coalesce((select jsonb_agg(m.data order by m.sent_at) from public.mail m where m.character_id = c.id and m.claimed_at is null), '[]'::jsonb),
               'records', coalesce((select jsonb_agg(r.record_id order by r.record_id) from public.interaction_records r where r.character_id = c.id), '[]'::jsonb),
               'creatures', coalesce((select jsonb_agg(jsonb_build_object('place', k.place, 'slot', k.slot, 'data', k.data) order by k.place, k.slot)
                                        from public.creatures k where k.owner_character_id = c.id), '[]'::jsonb),
               'items', coalesce((select jsonb_agg(i.data) from public.items i where i.owner_character_id = c.id), '[]'::jsonb))
      into v_out
      from public.characters c join public.accounts a on a.id = c.account_id
     where c.id = p_character and c.deleted_at is null;
    return v_out;
end;
$$;

create or replace function public.character_save(p_server uuid, p_secret text, p_character uuid, p_version integer, p_data jsonb)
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
           save_format = coalesce((p_data ->> 'format')::integer, c.save_format),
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
    -- System mail still waiting (format 2): the list sent is the list kept. A mail's items are ordinary item rows.
    if p_data ? 'mail' then
        delete from public.mail m
         where m.character_id = p_character
           and m.id not in (select (e ->> 'id')::uuid from jsonb_array_elements(p_data -> 'mail') e);
        insert into public.mail (id, character_id, subject_key, money, data)
        select (e ->> 'id')::uuid, p_character, coalesce(e ->> 'subject_key', ''), coalesce((e ->> 'money')::bigint, 0), coalesce(e -> 'data', '{}'::jsonb)
          from jsonb_array_elements(p_data -> 'mail') e
        on conflict (id) do update
            set subject_key = excluded.subject_key, money = excluded.money, data = excluded.data;
    end if;

    -- Once-per-character records (opened chests...; format 2): only ever added.
    if p_data ? 'records' then
        insert into public.interaction_records (character_id, record_id)
        select p_character, r from jsonb_array_elements_text(p_data -> 'records') r
        on conflict do nothing;
    end if;
    return v_version;
end;
$$;
