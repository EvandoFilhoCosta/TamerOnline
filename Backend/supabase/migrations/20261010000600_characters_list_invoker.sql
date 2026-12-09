-- M5 (6): characters-list only reads the caller's own rows, which the RLS policy characters_select_own already allows:
-- it needs no definer rights (security advisor 0029).
-- Applied to the development project (<id-do-projeto>) on 2026-10-10 through the Supabase MCP.
alter function public.characters_list(smallint) security invoker;
