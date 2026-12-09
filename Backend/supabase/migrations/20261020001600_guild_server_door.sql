-- Night item 14 (2026-10-20): the game server looks up guild membership to deliver guild chat.
create function public.guild_members_for_server(p_server uuid, p_secret text, p_characters uuid[])
    returns table (character_id uuid, guild_id uuid, guild_tag text, rank smallint)
    language plpgsql stable security definer set search_path = ''
as $$
begin
    if not public.pt_server_ok(p_server, p_secret) then return; end if;
    return query
        select m.character_id, m.guild_id, g.tag, m.rank
          from public.guild_members m join public.guilds g on g.id = m.guild_id
         where m.character_id = any(p_characters);
end;
$$;

revoke execute on function public.guild_members_for_server(uuid, text, uuid[]) from public, authenticated;
grant execute on function public.guild_members_for_server(uuid, text, uuid[]) to anon;
