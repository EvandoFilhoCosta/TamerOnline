"""Field pieces of the battery's map (L_Dev): a pool of deep water (Surf, night item 1), the three choice chests of the
LakeVault group and a mirror (night item 17), so their battery steps run where the bots are.
FishingSpot_Dev (night item 3) and HeadbuttTree_Dev (night item 4) exercise the field encounters.

Idempotent (the pieces carry a tag and are placed again). Committed assets and engine shapes only. Run with the
editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m10_dev_field_pieces.py" -unattended -nullrhi
Last line: "[PT] RESULT: OK".
"""
import unreal

MAP_PATH = "/Game/TamerOnline/Maps/L_Dev"
CHEST_BP = "/Game/TamerOnline/Interaction/BP_PT_Chest"
WATER_MATERIAL = "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Water"
TAG = "PT_DevFieldPieces"
# Away from the dev spawn zone (1500, -1500) and the QA NPCs (-450, 450), (-750, 200).
POOL = (-1300.0, -900.0, 500.0, 300.0)   # centre x, y, half size, depth (cm): the top is 150 cm above the floor
CHESTS = (("ChoiceChest_Dev_0", -600.0, -500.0, 0), ("ChoiceChest_Dev_1", -600.0, -650.0, 1), ("ChoiceChest_Dev_2", -600.0, -800.0, 2))
CHOICE_GROUP = "LakeVault"
MIRROR = ("Mirror_Dev", -350.0, -650.0, 180.0)

eal = unreal.EditorAssetLibrary
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def log(message):
    unreal.log(f"[PT] {message}")


def tagged(actor):
    actor.tags = list(actor.tags) + [TAG]
    actor.set_folder_path("FieldPieces")
    return actor


def place_encounters(x, y, half, top):
    fishing_table = eal.load_asset("/Game/TamerOnline/Data/Spawning/DA_PT_Spawn_Fishing_Calm")
    tree_table = eal.load_asset("/Game/TamerOnline/Data/Spawning/DA_PT_Spawn_Headbutt_Route")
    marker = eal.load_asset("/Game/TamerOnline/World/Fishing/SM_PT_FishingSpotMarker")
    if fishing_table is None or tree_table is None or marker is None:
        raise RuntimeError("run spawn_tables.py and fishing_assets.py before placing field encounters")
    where = unreal.Vector(x + half - 150.0, y, top)
    spot = actors_sub.spawn_actor_from_class(unreal.PTFishingSpot, where)
    if spot is None:
        raise RuntimeError("could not place FishingSpot_Dev")
    tagged(spot)
    spot.set_actor_label("FishingSpot_Dev")
    spot.set_editor_property("table", fishing_table)
    spot.set_editor_property("marker_mesh", marker)
    float_mesh = eal.load_asset("/Game/TamerOnline/World/Fishing/SM_PT_FishingFloat")
    if float_mesh is not None:
        spot.set_editor_property("float_mesh", float_mesh)
    spot.set_editor_property("land_offset", unreal.Vector(250.0, 0.0, -top))
    log(f"FishingSpot_Dev: ({where.x}, {where.y}, {where.z}); land ({where.x + 250.0}, {y}, 0)")
    tree = actors_sub.spawn_actor_from_class(unreal.PTHeadbuttTree, unreal.Vector(-800.0, 300.0, 0.0))
    if tree is None:
        raise RuntimeError("could not place HeadbuttTree_Dev")
    tagged(tree)
    tree.set_actor_label("HeadbuttTree_Dev")
    tree.set_editor_property("table", tree_table)
    tree.set_editor_property("tree_scale", 1.0)
    log("HeadbuttTree_Dev: (-800, 300, 0); engine shape")


NPC_BP = "/Game/TamerOnline/Interaction/BP_PT_Npc"
CITIZEN = ("Npc_Citizen_Dev", -150.0, 300.0, 225.0, "Dev", "Npc_TestHealer")   # label, x, y, yaw, city, its Center


def place_citizen():
    """The registrar (ADR-035 decision 10): sells the Dev city's citizenship; its Center is the test healer."""
    label, cx, cy, yaw, city, center_label = CITIZEN
    center = next((a for a in actors_sub.get_all_level_actors() if a.get_actor_label() == center_label), None)
    bp = eal.load_asset(NPC_BP)
    if center is None or bp is None:
        raise RuntimeError(f"{center_label} or {NPC_BP} missing: run m3_test_healer.py first")
    npc = actors_sub.spawn_actor_from_class(bp.generated_class(), unreal.Vector(cx, cy, 0.0), unreal.Rotator(0.0, 0.0, yaw))
    tagged(npc)
    npc.set_actor_label(label)
    npc.set_editor_property("dialogue_id", "Citizen")
    npc.set_editor_property("citizenship_city", city)
    npc.set_editor_property("citizenship_center", center)
    log(f"{label}: ({cx}, {cy}); city {city}, Center {center_label}")


def main():
    result = "OK"
    try:
        if not level_sub.load_level(MAP_PATH):
            raise RuntimeError(f"could not open {MAP_PATH}")
        for actor in actors_sub.get_all_level_actors():
            if TAG in [str(t) for t in actor.tags]:
                actors_sub.destroy_actor(actor)
        x, y, half, depth = POOL
        top = 150.0
        volume = actors_sub.spawn_actor_from_class(unreal.PTWaterVolume, unreal.Vector(x, y, top - depth / 2.0))
        volume.set_actor_scale3d(unreal.Vector(half / 100.0, half / 100.0, depth / 200.0))
        volume.set_actor_label("WaterVolume_Dev")
        tagged(volume)
        # The surface the eye sees (no collision: the bots walk on the floor under it until they swim).
        surface = actors_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x, y, top))
        mesh = surface.get_editor_property("static_mesh_component")
        mesh.set_static_mesh(eal.load_asset("/Engine/BasicShapes/Plane"))
        mesh.set_collision_profile_name("NoCollision")
        if eal.does_asset_exist(WATER_MATERIAL):
            mesh.set_material(0, eal.load_asset(WATER_MATERIAL))
        surface.set_actor_scale3d(unreal.Vector(half / 50.0, half / 50.0, 1.0))
        surface.set_actor_label("WaterSurface_Dev")
        tagged(surface)
        chest_bp = eal.load_asset(CHEST_BP)
        for label, cx, cy, index in CHESTS:
            chest = actors_sub.spawn_actor_from_class(chest_bp.generated_class(), unreal.Vector(cx, cy, 0.0), unreal.Rotator(0.0, 0.0, 180.0))
            chest.set_actor_label(label)
            chest.set_editor_property("choice_group", CHOICE_GROUP)
            chest.set_editor_property("choice_index", index)
            tagged(chest)
        label, mx, my, yaw = MIRROR
        mirror = actors_sub.spawn_actor_from_class(unreal.PTMirrorActor, unreal.Vector(mx, my, 0.0), unreal.Rotator(0.0, 0.0, yaw))
        mirror.set_actor_label(label)
        tagged(mirror)
        place_encounters(x, y, half, top)
        place_citizen()
        if not level_sub.save_current_level():
            raise RuntimeError(f"could not save {MAP_PATH}")
        log(f"{MAP_PATH}: a deep pool, {len(CHESTS)} choice chests ({CHOICE_GROUP}) a mirror, a fishing spot and a headbutt tree")
    except Exception as error:
        unreal.log_error(f"[PT] {error}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
