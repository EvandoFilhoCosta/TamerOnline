"""A TEMPORARY QA helper (2026-10-03): the test healer NPC in L_Dev. Not the creature center of M6.

Idempotent. Committed assets only (the graybox BP_PT_Npc of m2s4_creature_assets.py). Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m3_test_healer.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m3_test_healer.py"

Places one BP_PT_Npc with bHealsTeam = true near the PlayerStarts. Used (IA_Interact), the server heals the player's
whole team through PTPartner::HealTeam (the same service as the staff command PTHealTeam).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

MAP_PATH = "/Game/TamerOnline/Maps/L_Dev"
NPC_BP = "/Game/TamerOnline/Interaction/BP_PT_Npc"
HEALER_TAG = "PT_TestHealer"  # both QA NPCs carry it (the script removes and places them again)
# (label, flag, location): beside the PlayerStarts, on the side AWAY from the dev spawn zone (1500, -1500): a Leader of
# that zone reaches about 1850 cm from its center (zone radius + wander + AggroRadius), and on 2026-10-05 one killed a
# battery bot standing at the first depot spot (750, -250). Facing the starts (the front, +X, is where an NPC is used
# from). The depot point (M3) opens the player's item depot while the trainer stays close.
QA_NPCS = (
    ("Npc_TestHealer", "heals_team", unreal.Vector(-450.0, 450.0, 0.0)),
    ("Npc_TestDepot", "opens_depot", unreal.Vector(-750.0, 200.0, 0.0)),
)
HEALER_YAW = -45.0

eal = unreal.EditorAssetLibrary
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def main():
    result = "OK"
    try:
        bp = eal.load_asset(NPC_BP) if eal.does_asset_exist(NPC_BP) else None
        if bp is None:
            raise StageFailed(f"{NPC_BP} not found: run m2s4_creature_assets.py first")
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        if world is None or world.get_path_name().split(".")[0] != MAP_PATH:
            if not level_sub.load_level(MAP_PATH):
                raise StageFailed(f"could not load {MAP_PATH}")
        removed = 0
        for actor in actors_sub.get_all_level_actors():
            if actor.actor_has_tag(HEALER_TAG):
                actors_sub.destroy_actor(actor)
                removed += 1
        for label, flag, location in QA_NPCS:
            npc = actors_sub.spawn_actor_from_class(bp.generated_class(), location, unreal.Rotator(0, 0, HEALER_YAW))
            if npc is None:
                raise StageFailed(f"could not place {label}")
            npc.set_actor_label(label)
            npc.set_folder_path("QA")
            npc.tags = list(npc.tags) + [HEALER_TAG]
            npc.set_editor_property(flag, True)
            log(f"{label} ({flag}) at {location.x:.0f}, {location.y:.0f}")
        if not level_sub.save_current_level():
            raise StageFailed(f"could not save {MAP_PATH}")
        log(f"removed {removed} of a previous run")
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
