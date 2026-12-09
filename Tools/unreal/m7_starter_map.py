"""M7, first step: L_Starter, the first map that is a place and not a test floor (docs/gdd/mundo.md, arte.md section 13).

Everything in it is the project's own: engine shapes with instances of M_PT_Prop. Nothing of a third-party pack (the
dressed variant with the purchased pack would be a local, git-ignored L_Starter_Art; not made here). No Nanite, no
Lumen, no Virtual Shadow Maps (ADR-001): movable sun, a flat sky light, height fog, the mood of the place.

The place, seen from above (x to the right, y down; 1 unit = 1 cm):
- the village (around 0, 0): a square of packed earth, four houses, the healer, the creature and item depot, three
  PlayerStarts (the respawn point), a fence with one gate to the east;
- the route (east of the gate): a dirt path with grass on both sides and three spawn zones, each stronger than the last;
- the lake (south of the route): water you can't walk into, with a shore of sand;
- the forest (the east end): groves of trees with open ground between them (arte.md section 13) and one zone;
- a border of rock all around: nobody walks off the map.
Composition rules of arte.md section 13 with shapes: groves, not an even spread; one tree of another colour per grove;
rock piles; the middle of each area left open.

Run with the editor closed (it builds the navigation synchronously):
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m7_starter_map.py" -unattended -nullrhi
Needs m2s4_creature_assets.py (M_PT_Prop, BP_PT_Npc, BP_Creature_Base) and world_moods.py run before.
To play it: open /Game/TamerOnline/Maps/L_Starter in the editor and press Play (L_Dev stays the default map and the battery's).
Idempotent: every run rebuilds the map. The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import math
import os
import random

import unreal

MAP = "/Game/TamerOnline/Maps/L_Starter"
PROP_DIR = "/Game/TamerOnline/Materials/Props"
PROP_MATERIAL = f"{PROP_DIR}/M_PT_Prop"
SPAWN_DIR = "/Game/TamerOnline/Data/Spawning"
MOODS = "/Game/TamerOnline/World/Moods"
NPC_BP = "/Game/TamerOnline/Interaction/BP_PT_Npc"
CREATURE_CLASS = "/Game/TamerOnline/Core/BP_Creature_Base.BP_Creature_Base_C"
AMBIENT_CUBEMAP = "/Engine/EngineResources/GrayLightTextureCube"
CUBE, SPHERE, CYLINDER, CONE = "/Engine/BasicShapes/Cube", "/Engine/BasicShapes/Sphere", "/Engine/BasicShapes/Cylinder", "/Engine/BasicShapes/Cone"
SEED = 20261012

# The whole map: x from WEST to EAST, y from NORTH to SOUTH.
WEST, EAST, NORTH, SOUTH = -1600.0, 9600.0, -2600.0, 2600.0
VILLAGE = (-1400.0, 1400.0, -1400.0, 1400.0)   # x0, x1, y0, y1
ROUTE = (1400.0, 6600.0, -700.0, 700.0)
LAKE = (2600.0, 5200.0, 1100.0, 2300.0)
FOREST = (6600.0, 9400.0, -2400.0, 2400.0)
PATH_HALF = 160.0

# name: (color, roughness, glow or None)
MATERIALS = {
    "Earth": ((0.36, 0.27, 0.17), 0.95, None),
    "Path": ((0.47, 0.37, 0.24), 0.95, None),
    "Meadow": ((0.21, 0.42, 0.13), 0.95, None),
    "MeadowDark": ((0.14, 0.31, 0.10), 0.95, None),
    "Sand": ((0.72, 0.64, 0.42), 0.9, None),
    "Water": ((0.06, 0.28, 0.46), 0.15, ((0.03, 0.16, 0.26), 0.6)),
    "Cliff": ((0.33, 0.31, 0.29), 0.9, None),
    "Stone": ((0.52, 0.50, 0.47), 0.85, None),
    "Wall": ((0.80, 0.74, 0.62), 0.9, None),
    "RoofRed": ((0.62, 0.18, 0.13), 0.8, None),
    "RoofBlue": ((0.16, 0.30, 0.58), 0.8, None),
    "Fence": ((0.42, 0.29, 0.17), 0.9, None),
    "Trunk": ((0.28, 0.19, 0.11), 0.9, None),
    "Leaves": ((0.13, 0.36, 0.11), 0.9, None),
    "LeavesDeep": ((0.07, 0.26, 0.12), 0.9, None),
    "LeavesGold": ((0.72, 0.56, 0.12), 0.9, None),
    "FlowerRed": ((0.80, 0.14, 0.14), 0.7, None),
    "FlowerYellow": ((0.92, 0.80, 0.16), 0.7, None),
    "FlowerWhite": ((0.90, 0.90, 0.86), 0.7, None),
}
# (label, center x, center y, radius). Who appears in each zone, how many and how often shiny is data:
# Tools/unreal/data/spawn_tables.csv and spawn_entries.csv (table "Starter_<label>"), written into the table assets by
# Tools/unreal/spawn_tables.py. This script only places the zones and points each at its table.
ZONES = (
    ("Route1", 2400.0, -350.0, 380.0),
    ("Route2", 4000.0, 330.0, 380.0),
    ("Shore", 3900.0, 860.0, 240.0),
    ("Route3", 5600.0, -330.0, 380.0),
    ("Forest", 8100.0, 900.0, 520.0),
)
# Buildings one walks into (the user's rule of 2026-10-18, mundo.md): the lab and the home stand in the village, each
# with a doorway in its south wall (a door that swings open by itself) and a roof that hides while the player is
# inside. Nothing teleports: a portal is for another area (a quest, the VIP zone, the trade center).
NORTH_EXT = NORTH
DOOR_W = 150.0
LAB = (0.0, -1020.0)          # the professor's lab, at the north of the village
LAB_SIZE = (900.0, 640.0)     # inside width (x) and depth (y)
HOME = (-950.0, -1000.0)      # the house the character grew up in
HOME_SIZE = (700.0, 560.0)
LAB_IN, HOME_IN = LAB, HOME   # the furniture and the people are placed around the building's center
# label, x, y, yaw; flags = bool properties of APTNpcActor; dialogue = a conversation of dialogues.csv; shop = a shop id;
# dungeon = a dungeon of PTDungeonSettings it keeps (its room is DungeonRoom ahead of it); look = another NPC's look key.
NPCS = (
    dict(label="Npc_Starter_Healer", x=250.0, y=-150.0, yaw=135.0, flags=("heals_team",), dialogue="Healer"),
    dict(label="Npc_Starter_Depot", x=950.0, y=-540.0, yaw=90.0, flags=("opens_depot",), dialogue="Depot"),
    dict(label="Npc_Starter_Guard", x=1230.0, y=290.0, yaw=180.0, dialogue="Guard"),
    dict(label="Npc_Starter_Mart", x=760.0, y=560.0, yaw=-90.0, shop="Mart_Starter", dialogue="Mart"),
    dict(label="Npc_Professor", x=LAB_IN[0], y=LAB_IN[1] - 230.0, yaw=90.0, flags=("offers_starter",), dialogue="Professor"),
    dict(label="Npc_Rival", x=LAB_IN[0] + 300.0, y=LAB_IN[1] + 40.0, yaw=180.0, flags=("rival",), dialogue="Rival"),
    # One keeper per dungeon (2026-10-14), in a row along the forest's west edge, each room a clearing ahead (east).
    dict(label="Npc_Starter_DungeonKeeper", x=FOREST[0] + 200.0, y=-1700.0, yaw=0.0, dialogue="DungeonKeeper", dungeon="Test", look="Guard",
         room=(900.0, 0.0)),
    dict(label="Npc_Starter_DungeonKeeper_Water", x=FOREST[0] + 200.0, y=-1000.0, yaw=0.0, dialogue="DungeonKeeper", dungeon="Water",
         look="Guard", room=(900.0, 0.0)),
    dict(label="Npc_Starter_DungeonKeeper_Grass", x=FOREST[0] + 200.0, y=-300.0, yaw=0.0, dialogue="DungeonKeeper", dungeon="Grass",
         look="Guard", room=(900.0, 0.0)),
    dict(label="Npc_Starter_DungeonKeeper_Electric", x=FOREST[0] + 200.0, y=400.0, yaw=0.0, dialogue="DungeonKeeper", dungeon="Electric",
         look="Guard", room=(900.0, 0.0)),
    dict(label="Npc_Starter_DungeonKeeper_Normal", x=FOREST[0] + 200.0, y=1100.0, yaw=0.0, dialogue="DungeonKeeper", dungeon="Normal",
         look="Guard", room=(900.0, 0.0)),
    dict(label="Npc_Starter_DungeonKeeper_Bug", x=FOREST[0] + 200.0, y=1800.0, yaw=0.0, dialogue="DungeonKeeper", dungeon="Bug",
         look="Guard", room=(900.0, 0.0)),
    # A second keeper in the village square, beside the gate (2026-10-13: the owner could not find the forest one).
    # It opens the fire dungeon (Test); its room is the fire keeper's forest clearing (the offset from where it stands).
    dict(label="Npc_Village_DungeonKeeper", x=620.0, y=420.0, yaw=0.0, dialogue="DungeonKeeper", dungeon="Test", look="Guard",
         room=(FOREST[0] + 200.0 + 900.0 - 620.0, -1700.0 - 420.0)),
    # The trainers of the first map (docs/gdd/treinadores.md): each one's conversation is named like its trainer id.
    dict(label="Npc_Trainer_VillageHelperLia", x=300.0, y=520.0, yaw=-90.0, dialogue="VillageHelperLia", look="Depot"),
    dict(label="Npc_Trainer_RouteScoutBen", x=2000.0, y=300.0, yaw=-90.0, dialogue="RouteScoutBen", look="Rival"),
    dict(label="Npc_Trainer_BugCatcherMilo", x=3100.0, y=-320.0, yaw=90.0, dialogue="BugCatcherMilo", look="Mart"),
    dict(label="Npc_Trainer_PicnickerJune", x=4700.0, y=300.0, yaw=-90.0, dialogue="PicnickerJune", look="Mom"),
    dict(label="Npc_Trainer_YoungsterTheo", x=6100.0, y=-300.0, yaw=90.0, dialogue="YoungsterTheo", look="Rival"),
    dict(label="Npc_Trainer_FisherNina", x=3300.0, y=880.0, yaw=90.0, dialogue="FisherNina", look="Healer"),
    dict(label="Npc_Trainer_ForestKeeperIris", x=7300.0, y=320.0, yaw=180.0, dialogue="ForestKeeperIris", look="Professor"),
    dict(label="Npc_Trainer_ElectricianPax", x=-420.0, y=700.0, yaw=-90.0, dialogue="ElectricianPax", look="Mart"),
    dict(label="Npc_Trainer_HikerBran", x=8800.0, y=-700.0, yaw=180.0, dialogue="HikerBran", look="Guard"),
    dict(label="Npc_Mom", x=HOME_IN[0] - 250.0, y=HOME_IN[1] - 150.0, yaw=90.0, flags=("heals_team",), dialogue="Mom"),
)
# id, destination id, x, y, yaw (the arrival point is 160 cm in front: +x of the portal). None in this map: its
# buildings are walked into. A portal leads to another area.
PORTALS = ()
# label, key of the PTDialogue String Table, x, y, yaw
SIGNS = (
    ("Sign_Starter_Town", "Sign.Town", 260.0, 300.0, 90.0),
    ("Sign_Starter_Lab", "Sign.Lab", 260.0, -610.0, 90.0),
    ("Sign_Starter_Mart", "Sign.Mart", 560.0, 520.0, -90.0),
    ("Sign_Starter_Home", "Sign.Home", -690.0, -620.0, 90.0),
    ("Sign_Starter_Mailbox", "Sign.Mailbox", -1110.0, -620.0, 90.0),
)
# label, x, y, yaw
CHESTS = (
    ("Chest_Starter_Home", HOME_IN[0] + 200.0, HOME_IN[1] - 200.0, 90.0),
    ("Chest_Starter_Village", -700.0, 930.0, -90.0),
)
# Choice chests (interacao.md section 6): label, x, y, yaw, group of [/Script/PTGameplay.PTChestSettings], index in it.
# The lake vault: three chests on the east shore, facing the water; a character takes one, once.
CHOICE_CHESTS = (
    ("Chest_LakeVault_0", 5460.0, 1760.0, 180.0, "LakeVault", 0),
    ("Chest_LakeVault_1", 5460.0, 1910.0, 180.0, "LakeVault", 1),
    ("Chest_LakeVault_2", 5460.0, 2060.0, 180.0, "LakeVault", 2),
)
# The town's mirror (ui.md 6.4): label, x, y, yaw (it faces its +X).
MIRRORS = (("Mirror_Starter_Village", -300.0, 1150.0, -90.0),)
# The creature computer beside the healer (the owner, 18/10: creatures are kept at a computer, items at the guard).
# Also placed alone, without rebuilding the map, by place_creature_computer.py.
COMPUTERS = (("Computer_Starter_Creatures", 470.0, -330.0, 135.0),)
SIGN_BP = "/Game/TamerOnline/Interaction/BP_PT_Sign"
CHEST_BP = "/Game/TamerOnline/Interaction/BP_PT_Chest"
PLAYER_STARTS = ((-200.0, 250.0), (0.0, 400.0), (200.0, 250.0))

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
rng = random.Random(SEED)
counts = {}
mats = {}


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def new_or_existing(path, cls, factory):
    existing = eal.load_asset(path) if eal.does_asset_exist(path) else None
    if existing is not None:
        return existing
    folder, name = path.rsplit("/", 1)
    created = asset_tools.create_asset(name, folder, cls, factory)
    if created is None:
        raise StageFailed(f"could not create {path}")
    return created


def build_materials():
    master = eal.load_asset(PROP_MATERIAL) if eal.does_asset_exist(PROP_MATERIAL) else None
    if master is None:
        raise StageFailed(f"{PROP_MATERIAL} not found: run m2s4_creature_assets.py first")
    for name, (color, roughness, glow) in MATERIALS.items():
        path = f"{PROP_DIR}/MI_PT_Starter_{name}"
        instance = new_or_existing(path, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(instance, master)
        mel.set_material_instance_vector_parameter_value(instance, "BaseColor", unreal.LinearColor(*color, 1.0))
        mel.set_material_instance_scalar_parameter_value(instance, "Roughness", roughness)
        glow_color, strength = glow if glow else ((0.0, 0.0, 0.0), 0.0)
        mel.set_material_instance_vector_parameter_value(instance, "EmissiveColor", unreal.LinearColor(*glow_color, 1.0))
        mel.set_material_instance_scalar_parameter_value(instance, "EmissiveStrength", strength)
        mel.update_material_instance(instance)
        eal.save_asset(path, only_if_is_dirty=False)
        mats[name] = instance


def shape(mesh, material, x, y, z, scale, folder, collides=False, walkable=False, yaw=0.0, hidden=False):
    """An engine shape (100 cm, pivot at its center) with its center at z."""
    actor = actors_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x, y, z), unreal.Rotator(0.0, 0.0, yaw))
    if actor is None:
        raise StageFailed(f"could not place a shape in {folder}")
    component = actor.static_mesh_component
    component.set_static_mesh(eal.load_asset(mesh))
    component.set_material(0, mats[material])
    component.set_mobility(unreal.ComponentMobility.STATIC)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    component.set_collision_profile_name("BlockAll" if collides else "NoCollision")
    # Ground is walked on and feeds the navmesh; an obstacle cuts a hole in it; dressing does neither.
    component.set_editor_property("can_ever_affect_navigation", bool(collides or walkable))
    if hidden:
        actor.set_actor_hidden_in_game(True)
    actor.set_folder_path(folder)
    counts[folder] = counts.get(folder, 0) + 1
    return actor


def ground(material, x0, x1, y0, y1, folder, top=0.0, thickness=20.0):
    """A walkable slab whose top is at z = top."""
    return shape(CUBE, material, (x0 + x1) / 2.0, (y0 + y1) / 2.0, top - thickness / 2.0, ((x1 - x0) / 100.0, (y1 - y0) / 100.0, thickness / 100.0), folder,
                 collides=True, walkable=True)


def wall(material, x0, x1, y0, y1, height, folder, hidden=False):
    return shape(CUBE, material, (x0 + x1) / 2.0, (y0 + y1) / 2.0, height / 2.0, ((x1 - x0) / 100.0, (y1 - y0) / 100.0, height / 100.0), folder, collides=True, hidden=hidden)


def tree(x, y, folder, leaves="Leaves", size=1.0):
    height = 260.0 * size
    shape(CYLINDER, "Trunk", x, y, height / 2.0, (0.45 * size, 0.45 * size, height / 100.0), folder, collides=True)
    shape(SPHERE, leaves, x, y, height + 110.0 * size, (3.0 * size, 3.0 * size, 2.5 * size), folder)
    shape(SPHERE, leaves, x + 70.0 * size, y - 50.0 * size, height + 40.0 * size, (2.0 * size, 2.0 * size, 1.7 * size), folder)


def pine(x, y, folder, leaves="LeavesDeep", size=1.0):
    shape(CYLINDER, "Trunk", x, y, 70.0 * size, (0.35 * size, 0.35 * size, 1.4 * size), folder, collides=True)
    shape(CONE, leaves, x, y, 110.0 * size, (2.6 * size, 2.6 * size, 3.2 * size), folder)
    shape(CONE, leaves, x, y, 280.0 * size, (1.9 * size, 1.9 * size, 2.4 * size), folder)


def rock_pile(x, y, folder):
    shape(SPHERE, "Stone", x, y, 30.0, (1.3, 1.1, 0.8), folder, collides=True, yaw=rng.uniform(0, 360))
    for _ in range(rng.randint(2, 4)):
        angle, distance = rng.uniform(0, math.tau), rng.uniform(70.0, 130.0)
        size = rng.uniform(0.35, 0.7)
        shape(SPHERE, "Stone", x + math.cos(angle) * distance, y + math.sin(angle) * distance, 12.0, (size, size * 0.9, size * 0.6), folder, yaw=rng.uniform(0, 360))


def flower_patch(x, y, color, folder, count=14, radius=150.0):
    for _ in range(count):
        angle, distance = rng.uniform(0, math.tau), radius * math.sqrt(rng.random())
        shape(SPHERE, color, x + math.cos(angle) * distance, y + math.sin(angle) * distance, 9.0, (0.16, 0.16, 0.16), folder)


def grass_tufts(x0, x1, y0, y1, count, folder, keep_out=()):
    placed = 0
    while placed < count:
        x, y = rng.uniform(x0, x1), rng.uniform(y0, y1)
        if any(a <= x <= b and c <= y <= d for a, b, c, d in keep_out):
            continue
        size = rng.uniform(0.35, 0.7)
        shape(CONE, "MeadowDark" if rng.random() < 0.6 else "Leaves", x, y, 0.0, (size * 0.5, size * 0.5, size), folder, yaw=rng.uniform(0, 360))
        placed += 1


def house(x, y, roof, folder, wide=420.0, deep=340.0):
    wall("Wall", x - wide / 2.0, x + wide / 2.0, y - deep / 2.0, y + deep / 2.0, 240.0, folder)
    # The roof: one cone stretched over the footprint (1.45 x: an ellipse that covers the corners). The engine cone's
    # pivot is its center, so it sits half its height above the walls.
    shape(CONE, roof, x, y, 240.0 + 80.0, (wide / 100.0 * 1.45, deep / 100.0 * 1.45, 1.6), folder)
    shape(CUBE, "Fence", x, y + deep / 2.0 + 4.0, 95.0, (0.9, 0.08, 1.9), folder)  # the door, on the south wall


def building(center, size, roof, folder, label):
    """A building one walks into: floor, four walls with a doorway in the south one, a door and a roof that hides."""
    cx, cy = center
    wide, deep = size
    x0, x1, y0, y1 = cx - wide / 2.0, cx + wide / 2.0, cy - deep / 2.0, cy + deep / 2.0
    thick, height = 30.0, 240.0
    ground("Path", x0, x1, y0, y1, folder, top=2.0, thickness=4.0)
    wall("Wall", x0 - thick, x1 + thick, y0 - thick, y0, height, folder)
    wall("Wall", x0 - thick, x0, y0, y1, height, folder)
    wall("Wall", x1, x1 + thick, y0, y1, height, folder)
    wall("Wall", x0 - thick, cx - DOOR_W / 2.0, y1, y1 + thick, height, folder)
    wall("Wall", cx + DOOR_W / 2.0, x1 + thick, y1, y1 + thick, height, folder)
    shape(CUBE, "Wall", cx, y1 + thick / 2.0, height - 20.0, (DOOR_W / 100.0, thick / 100.0, 0.4), folder)  # over the doorway
    # The door: only what is seen (it never blocks); it swings inwards while a character is near.
    door = actors_sub.spawn_actor_from_class(unreal.PTAutoDoor, unreal.Vector(cx - DOOR_W / 2.0, y1 + thick / 2.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
    if door is None:
        raise StageFailed(f"could not place the door of {label}")
    door.set_actor_label(f"Door_{label}")
    door.set_folder_path(folder)
    door.set_editor_property("width", DOOR_W)
    door.set_editor_property("height", 200.0)
    door.get_editor_property("panel").set_material(0, mats["Fence"])
    # The roof: the same stretched cone as the other houses, hidden on a machine while its player is inside.
    top = actors_sub.spawn_actor_from_class(unreal.PTRoofActor, unreal.Vector(cx, cy, height + 80.0), unreal.Rotator(0.0, 0.0, 0.0))
    if top is None:
        raise StageFailed(f"could not place the roof of {label}")
    top.set_actor_label(f"Roof_{label}")
    top.set_folder_path(folder)
    mesh = top.get_editor_property("mesh")
    mesh.set_static_mesh(eal.load_asset(CONE))
    mesh.set_material(0, mats[roof])
    top.set_actor_scale3d(unreal.Vector(wide / 100.0 * 1.18, deep / 100.0 * 1.18, 1.6))
    top.set_editor_property("inside_extent", unreal.Vector2D(wide / 2.0 + thick, deep / 2.0 + thick))
    counts[folder] = counts.get(folder, 0) + 2


def fence(x0, x1, y0, y1, folder):
    wall("Fence", x0, x1, y0, y1, 70.0, folder)


def build_village():
    folder = "Starter/Village"
    x0, x1, y0, y1 = VILLAGE
    ground("Earth", x0, x1, y0, y1, folder)
    # The square in the middle and the way to the gate.
    ground("Path", -520.0, 520.0, -120.0, 520.0, folder, top=1.0, thickness=4.0)
    ground("Path", 520.0, x1, -PATH_HALF, PATH_HALF, folder, top=1.0, thickness=4.0)
    # The home and the professor's lab (a golden roof) are walked into: see build_interiors for what is inside.
    building(HOME, HOME_SIZE, "RoofRed", folder, "Home")
    building(LAB, LAB_SIZE, "LeavesGold", folder, "Lab")
    house(-1000.0, -150.0, "RoofBlue", folder, wide=520.0)  # the healer's
    house(950.0, -760.0, "RoofRed", folder, wide=520.0)     # the depot's
    # A mailbox by the home (a sign for now: mail is read in the bag).
    shape(CUBE, "Fence", -1110.0, -660.0, 50.0, (0.12, 0.12, 1.0), folder)
    shape(CUBE, "RoofRed", -1110.0, -660.0, 112.0, (0.45, 0.3, 0.26), folder)
    house(-950.0, 780.0, "RoofBlue", folder)
    house(880.0, 800.0, "RoofBlue", folder, wide=380.0)     # the Mart (2026-10-13): the shopkeeper stands in front, with a stall
    shape(CUBE, "Fence", 760.0, 500.0, 40.0, (1.6, 0.6, 0.8), folder, collides=True)
    shape(CUBE, "RoofBlue", 760.0, 500.0, 84.0, (1.7, 0.7, 0.08), folder)
    # The fence, with the gate to the east where the path leaves.
    fence(x0, x1, y0, y0 + 30.0, folder)
    fence(x0, x1, y1 - 30.0, y1, folder)
    fence(x0, x0 + 30.0, y0, y1, folder)
    fence(x1 - 30.0, x1, y0, -PATH_HALF - 60.0, folder)
    fence(x1 - 30.0, x1, PATH_HALF + 60.0, y1, folder)
    for side in (-1.0, 1.0):  # gate posts
        shape(CYLINDER, "Stone", x1 - 15.0, side * (PATH_HALF + 60.0), 90.0, (0.5, 0.5, 1.8), folder, collides=True)
    # Green corners: a grove of two or three trees in each, one of them golden; flowers by the houses.
    for cx, cy, gold in ((1120.0, -1190.0, False), (-1160.0, 1150.0, False), (1150.0, 1180.0, True)):
        ground("Meadow", cx - 230.0, cx + 230.0, cy - 200.0, cy + 200.0, folder, top=1.5, thickness=4.0)
        tree(cx - 70.0, cy + 30.0, folder)
        tree(cx + 110.0, cy - 60.0, folder, leaves="LeavesGold" if gold else "Leaves", size=0.85)
        shape(SPHERE, "LeavesDeep", cx + 20.0, cy + 140.0, 35.0, (1.1, 1.1, 0.8), folder)
    flower_patch(-760.0, 60.0, "FlowerRed", folder, count=10, radius=90.0)
    flower_patch(900.0, 560.0, "FlowerYellow", folder, count=10, radius=90.0)
    rock_pile(-300.0, 900.0, folder)
    # A well in the square.
    shape(CYLINDER, "Stone", 0.0, 60.0, 40.0, (1.5, 1.5, 0.8), folder, collides=True)
    shape(CYLINDER, "Water", 0.0, 60.0, 78.0, (1.25, 1.25, 0.05), folder)


def build_interiors():
    folder = "Starter/Interiors"
    # The lab: the table with the three balls, shelves along the back wall, a rug.
    lx, ly = LAB_IN
    ground("Meadow", lx - 260.0, lx + 260.0, ly - 60.0, ly + 220.0, folder, top=1.5, thickness=4.0)
    shape(CUBE, "Fence", lx, ly - 120.0, 40.0, (2.6, 0.7, 0.8), folder, collides=True)
    for offset in (-80.0, 0.0, 80.0):
        shape(SPHERE, "FlowerRed", lx + offset, ly - 120.0, 96.0, (0.3, 0.3, 0.3), folder)
        shape(CYLINDER, "FlowerWhite", lx + offset, ly - 120.0, 82.0, (0.2, 0.2, 0.04), folder)
    for offset in (-370.0, -255.0, 255.0, 370.0):
        shape(CUBE, "Trunk", lx + offset, ly - LAB_SIZE[1] / 2.0 + 40.0, 100.0, (1.0, 0.5, 2.0), folder, collides=True)
        shape(CUBE, "RoofBlue", lx + offset, ly - LAB_SIZE[1] / 2.0 + 70.0, 150.0, (0.8, 0.1, 0.5), folder)
    shape(CUBE, "Stone", lx - 350.0, ly + 120.0, 45.0, (1.2, 0.7, 0.9), folder, collides=True)   # a machine
    shape(SPHERE, "Water", lx - 350.0, ly + 120.0, 120.0, (0.5, 0.5, 0.5), folder)
    # Home: a bed, a table, a rug; the chest by the bed is the character's.
    hx, hy = HOME_IN
    ground("Sand", hx - 220.0, hx + 220.0, hy - 40.0, hy + 220.0, folder, top=1.5, thickness=4.0)
    shape(CUBE, "RoofBlue", hx + 270.0, hy - 80.0, 35.0, (1.1, 2.0, 0.5), folder, collides=True)   # the bed
    shape(CUBE, "FlowerWhite", hx + 270.0, hy - 150.0, 68.0, (0.8, 0.4, 0.12), folder)
    shape(CUBE, "Fence", hx - 120.0, hy + 60.0, 40.0, (1.4, 0.9, 0.8), folder, collides=True)      # the table
    shape(CYLINDER, "FlowerYellow", hx - 120.0, hy + 60.0, 88.0, (0.25, 0.25, 0.16), folder)


def build_route():
    folder = "Starter/Route"
    x0, x1, y0, y1 = ROUTE
    ground("Meadow", x0, x1, y0, y1, folder)
    # The path bends a little: short pieces that follow a sine.
    steps = 26
    for index in range(steps):
        x = x0 + (index + 0.5) * (x1 - x0) / steps
        y = 120.0 * math.sin((x - x0) / 820.0)
        half = PATH_HALF * rng.uniform(0.85, 1.15)
        ground("Path", x - 115.0, x + 115.0, y - half, y + half, folder, top=1.0, thickness=4.0)
    # Meadow dressing in groups, away from the path.
    for cx, cy, color in ((2000.0, 430.0, "FlowerYellow"), (3100.0, -480.0, "FlowerWhite"), (4700.0, -470.0, "FlowerRed"), (5300.0, 470.0, "FlowerYellow"), (6200.0, 380.0, "FlowerWhite")):
        flower_patch(cx, cy, color, folder)
    for cx, cy in ((1800.0, -520.0), (3300.0, 500.0), (4900.0, 520.0), (6300.0, -520.0)):
        rock_pile(cx, cy, folder)
    for cx, cy, gold in ((2950.0, 560.0, False), (3700.0, -560.0, True), (5200.0, -580.0, False), (6050.0, 580.0, True)):
        tree(cx, cy, folder, size=0.9)
        tree(cx + 170.0, cy + (40.0 if cy < 0 else -40.0), folder, leaves="LeavesGold" if gold else "LeavesDeep", size=0.75)
    grass_tufts(x0 + 40.0, x1 - 40.0, y0 + 40.0, y1 - 40.0, 420, folder, keep_out=((x0, x1, -PATH_HALF - 150.0, PATH_HALF + 150.0),))


def build_lake():
    folder = "Starter/Lake"
    x0, x1, y0, y1 = LAKE
    # The meadow between the route and the lake, the sand around the water, the water itself (no walking into it).
    ground("Meadow", x0 - 500.0, x1 + 500.0, ROUTE[3], y1 + 250.0, folder)
    ground("Sand", x0 - 170.0, x1 + 170.0, y0 - 170.0, y1 + 170.0, folder, top=1.0, thickness=4.0)
    shape(CUBE, "Water", (x0 + x1) / 2.0, (y0 + y1) / 2.0, 3.0, ((x1 - x0) / 100.0, (y1 - y0) / 100.0, 0.04), folder)
    # The blocker: invisible in the game, cuts the navmesh. Tall, so its own top is no place to stand or to path to.
    wall("Water", x0, x1, y0, y1, 600.0, folder, hidden=True)
    # A box is hollow for the navmesh (its inside would be a walkable island): a null area removes the lake from it.
    hole = actors_sub.spawn_actor_from_class(unreal.NavModifierVolume, unreal.Vector((x0 + x1) / 2.0, (y0 + y1) / 2.0, 100.0))
    hole.set_actor_label("NavHole_Lake")
    hole.set_folder_path(folder)
    hole.set_actor_scale3d(unreal.Vector((x1 - x0 + 60.0) / 200.0, (y1 - y0 + 60.0) / 200.0, 3.0))
    hole.set_editor_property("area_class", unreal.NavArea_Null)
    for cx, cy in ((x0 - 60.0, y0 + 200.0), (x1 + 70.0, y1 - 260.0), ((x0 + x1) / 2.0, y1 + 90.0)):
        rock_pile(cx, cy, folder)
    for cx, cy in ((x0 - 330.0, y0 + 500.0), (x1 + 330.0, y0 + 300.0)):
        tree(cx, cy, folder)
        tree(cx + 90.0, cy + 190.0, folder, leaves="LeavesDeep", size=0.8)
    # Reeds on the shore: thin cones in two clumps.
    for cx, cy in ((x0 + 260.0, y0 - 60.0), (x1 - 380.0, y1 + 60.0)):
        for _ in range(12):
            shape(CONE, "LeavesDeep", cx + rng.uniform(-120.0, 120.0), cy + rng.uniform(-40.0, 40.0), 0.0, (0.12, 0.12, rng.uniform(0.8, 1.4)), folder)
    flower_patch(x0 - 300.0, y1 - 100.0, "FlowerWhite", folder)
    grass_tufts(x0 - 480.0, x1 + 480.0, ROUTE[3] + 40.0, y1 + 230.0, 260, folder, keep_out=((x0 - 190.0, x1 + 190.0, y0 - 190.0, y1 + 190.0),))


def build_forest():
    folder = "Starter/Forest"
    x0, x1, y0, y1 = FOREST
    ground("MeadowDark", x0, x1, y0, y1, folder)
    ground("Path", x0, x0 + 900.0, -PATH_HALF, PATH_HALF, folder, top=1.0, thickness=4.0)
    ground("Path", x0 + 800.0, x0 + 1100.0, -PATH_HALF, 700.0, folder, top=1.0, thickness=4.0)  # it turns south to the clearing
    zone = next(z for z in ZONES if z[0] == "Forest")
    clearing = (zone[1], zone[2], zone[3] + 150.0)
    groves, tries = [], 0
    while len(groves) < 13 and tries < 2000:
        tries += 1
        gx, gy = rng.uniform(x0 + 250.0, x1 - 250.0), rng.uniform(y0 + 250.0, y1 - 250.0)
        on_path = (gx < x0 + 1250.0 and abs(gy) < PATH_HALF + 260.0) or (x0 + 650.0 < gx < x0 + 1250.0 and -PATH_HALF < gy < 950.0)
        if on_path or math.hypot(gx - clearing[0], gy - clearing[1]) < clearing[2] + 240.0 or any(math.hypot(gx - a, gy - b) < 620.0 for a, b in groves):
            continue
        groves.append((gx, gy))
    for index, (gx, gy) in enumerate(groves):
        accent = rng.randrange(4) if index % 2 == 0 else -1
        members = []
        for member in range(rng.randint(4, 6)):
            for _ in range(20):
                angle, distance = rng.uniform(0, math.tau), 240.0 * math.sqrt(rng.random())
                tx, ty = gx + math.cos(angle) * distance, gy + math.sin(angle) * distance
                if all(math.hypot(tx - a, ty - b) > 170.0 for a, b in members):
                    members.append((tx, ty))
                    builder = pine if index % 3 == 2 else tree
                    builder(tx, ty, folder, leaves="LeavesGold" if member == accent else ("LeavesDeep" if index % 3 == 2 else "Leaves"), size=rng.uniform(0.85, 1.15))
                    break
        for _ in range(rng.randint(2, 4)):  # bushes at the grove's edge
            angle = rng.uniform(0, math.tau)
            shape(SPHERE, "LeavesDeep", gx + math.cos(angle) * 320.0, gy + math.sin(angle) * 320.0, 30.0, (1.0, 1.0, 0.7), folder)
    for gx, gy in rng.sample(groves, 4):
        rock_pile(gx + 330.0, gy - 120.0, folder)
    for color in ("FlowerRed", "FlowerYellow", "FlowerWhite", "FlowerYellow"):
        angle = rng.uniform(0, math.tau)
        flower_patch(clearing[0] + math.cos(angle) * (clearing[2] - 80.0), clearing[1] + math.sin(angle) * (clearing[2] - 80.0), color, folder)
    grass_tufts(x0 + 40.0, x1 - 40.0, y0 + 40.0, y1 - 40.0, 520, folder, keep_out=((x0, x0 + 1150.0, -PATH_HALF - 60.0, PATH_HALF + 60.0), (x0 + 780.0, x0 + 1120.0, -PATH_HALF, 720.0)))


def build_borders():
    folder = "Starter/Border"
    thick, height = 220.0, 260.0
    # The outline of everything walkable: the village, the route with the lake's meadow under it, the forest.
    lake_south = LAKE[3] + 250.0
    pieces = (
        (VILLAGE[0] - thick, VILLAGE[1], VILLAGE[2] - thick, VILLAGE[2]), (VILLAGE[0] - thick, VILLAGE[1], VILLAGE[3], VILLAGE[3] + thick),
        (VILLAGE[0] - thick, VILLAGE[0], VILLAGE[2], VILLAGE[3]),
        (ROUTE[0], ROUTE[1], ROUTE[2] - thick, ROUTE[2]),
        (ROUTE[0], LAKE[0] - 500.0, ROUTE[3], ROUTE[3] + thick), (LAKE[1] + 500.0, ROUTE[1], ROUTE[3], ROUTE[3] + thick),
        (LAKE[0] - 500.0 - thick, LAKE[0] - 500.0, ROUTE[3], lake_south), (LAKE[1] + 500.0, LAKE[1] + 500.0 + thick, ROUTE[3], lake_south),
        (LAKE[0] - 500.0 - thick, LAKE[1] + 500.0 + thick, lake_south, lake_south + thick),
        (FOREST[0] - thick, FOREST[0], FOREST[2], ROUTE[2]), (FOREST[0] - thick, FOREST[0], ROUTE[3], FOREST[3]),
        (FOREST[0] - thick, FOREST[1] + thick, FOREST[2] - thick, FOREST[2]), (FOREST[0] - thick, FOREST[1] + thick, FOREST[3], FOREST[3] + thick),
        (FOREST[1], FOREST[1] + thick, FOREST[2], FOREST[3]),
    )
    for x0, x1, y0, y1 in pieces:
        wall("Cliff", x0, x1, y0, y1, height, folder)
        # Broken up on top so it reads as rock, not as a wall.
        for _ in range(int(max(x1 - x0, y1 - y0) / 420.0) + 1):
            size = rng.uniform(1.6, 2.6)
            shape(SPHERE, "Cliff", rng.uniform(x0, x1), rng.uniform(y0, y1), height, (size, size, size * 0.7), folder, yaw=rng.uniform(0, 360))


def build_lighting():
    sun = actors_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1500), unreal.Rotator(0.0, -58.0, -35.0))
    sun.set_actor_label("Sun")
    sun_component = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sun_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sun_component.set_editor_property("intensity", 11.0)
    sky = actors_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 800))
    sky.set_actor_label("SkyLight")
    sky_component = sky.get_component_by_class(unreal.SkyLightComponent)
    sky_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky_component.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
    sky_component.set_editor_property("cubemap", unreal.load_asset(AMBIENT_CUBEMAP))
    sky_component.set_editor_property("real_time_capture", False)
    sky_component.set_editor_property("intensity", 1.7)
    fog = actors_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0))
    fog.set_actor_label("Mood_HeightFog")
    fog_component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fog_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    fog_component.set_editor_property("fog_density", 0.006)
    fog_component.set_editor_property("fog_height_falloff", 0.2)
    grade = actors_sub.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 300))
    grade.set_actor_label("Mood_Grade")
    grade.set_editor_property("unbound", True)
    settings = grade.get_editor_property("settings")
    settings.set_editor_property("override_auto_exposure_method", True)
    settings.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
    settings.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
    settings.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
    settings.set_editor_property("override_auto_exposure_bias", True)
    settings.set_editor_property("auto_exposure_bias", -2.0)
    grade.set_editor_property("settings", settings)
    for actor in (sun, sky, fog, grade):
        actor.set_folder_path("Starter/Lighting")
    # One mood for the whole map: the daytime forest (no day and night cycle, ADR-025 section 10).
    mood = eal.load_asset(f"{MOODS}/DA_PT_Mood_Forest") if eal.does_asset_exist(f"{MOODS}/DA_PT_Mood_Forest") else None
    if mood is None:
        raise StageFailed("DA_PT_Mood_Forest not found: run world_moods.py first")
    volume = actors_sub.spawn_actor_from_class(unreal.PTMoodVolume, unreal.Vector((WEST + EAST) / 2.0, (NORTH_EXT + SOUTH) / 2.0, 300.0))
    volume.set_actor_label("Mood_Starter")
    volume.set_folder_path("Starter/Lighting")
    volume.set_actor_scale3d(unreal.Vector((EAST - WEST + 1200.0) / 1000.0, (SOUTH - NORTH_EXT + 1200.0) / 1000.0, 3.0))
    volume.set_editor_property("mood", mood)
    volume.set_editor_property("priority", 0)


def place_computer(label, x, y, yaw, folder):
    """A creature computer (APTCreatureComputerActor), in the project's materials."""
    computer = actors_sub.spawn_actor_from_class(unreal.PTCreatureComputerActor, unreal.Vector(x, y, 0.0), unreal.Rotator(0.0, 0.0, yaw))
    if computer is None:
        raise StageFailed(f"could not place {label}")
    computer.set_actor_label(label)
    computer.set_folder_path(folder)
    for component, look in ((computer.get_editor_property("body"), "Trunk"), (computer.get_editor_property("screen"), "Water")):
        material = eal.load_asset(f"{PROP_DIR}/MI_PT_Starter_{look}")
        if material is not None:
            component.set_material(0, material)
    return computer


def build_gameplay():
    folder = "Starter/Gameplay"
    for index, (x, y) in enumerate(PLAYER_STARTS, start=1):
        start = actors_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(x, y, 100.0), unreal.Rotator(0.0, 0.0, 0.0))
        start.set_actor_label(f"PlayerStart_{index}")
        start.set_folder_path(folder)
    npc_bp = eal.load_asset(NPC_BP) if eal.does_asset_exist(NPC_BP) else None
    if npc_bp is None:
        raise StageFailed(f"{NPC_BP} not found: run m2s4_creature_assets.py first")
    for spec in NPCS:
        npc = actors_sub.spawn_actor_from_class(npc_bp.generated_class(), unreal.Vector(spec["x"], spec["y"], 0.0), unreal.Rotator(0.0, 0.0, spec["yaw"]))
        if npc is None:
            raise StageFailed(f"could not place {spec['label']}")
        npc.set_actor_label(spec["label"])
        npc.set_folder_path(folder)
        for flag in spec.get("flags", ()):
            npc.set_editor_property(flag, True)
        if spec.get("dialogue"):
            npc.set_editor_property("dialogue_id", spec["dialogue"])
        if spec.get("shop"):
            npc.set_editor_property("shop_id", spec["shop"])
        if spec.get("dungeon"):
            npc.set_editor_property("dungeon_id", spec["dungeon"])
        if spec.get("room"):
            npc.set_editor_property("dungeon_room", unreal.Vector(spec["room"][0], spec["room"][1], 0.0))
        if spec.get("look"):
            npc.set_editor_property("look_key", spec["look"])
    # Doors: a portal at each end (APTPortal; the server places the trainer at the other end's arrival point).
    ids = {portal[0] for portal in PORTALS}
    for portal_id, destination, x, y, yaw in PORTALS:
        if destination not in ids:
            raise StageFailed(f"portal {portal_id} leads to {destination}, which is not in the map")
        portal = actors_sub.spawn_actor_from_class(unreal.PTPortal, unreal.Vector(x, y, 0.0), unreal.Rotator(0.0, 0.0, yaw))
        if portal is None:
            raise StageFailed(f"could not place the portal {portal_id}")
        portal.set_actor_label(f"Portal_{portal_id}")
        portal.set_folder_path(folder)
        portal.set_editor_property("portal_id", portal_id)
        portal.set_editor_property("destination_id", destination)
    sign_bp = eal.load_asset(SIGN_BP) if eal.does_asset_exist(SIGN_BP) else None
    chest_bp = eal.load_asset(CHEST_BP) if eal.does_asset_exist(CHEST_BP) else None
    if sign_bp is None or chest_bp is None:
        raise StageFailed(f"{SIGN_BP} or {CHEST_BP} not found")
    for label, key, x, y, yaw in SIGNS:
        sign = actors_sub.spawn_actor_from_class(sign_bp.generated_class(), unreal.Vector(x, y, 0.0), unreal.Rotator(0.0, 0.0, yaw))
        if sign is None:
            raise StageFailed(f"could not place {label}")
        sign.set_actor_label(label)
        sign.set_folder_path(folder)
        sign.set_editor_property("sign_key", key)
    for label, x, y, yaw in CHESTS:
        chest = actors_sub.spawn_actor_from_class(chest_bp.generated_class(), unreal.Vector(x, y, 0.0), unreal.Rotator(0.0, 0.0, yaw))
        if chest is None:
            raise StageFailed(f"could not place {label}")
        chest.set_actor_label(label)   # the label is the actor's name in the record a character keeps of it
        chest.set_folder_path(folder)
    for label, x, y, yaw, group, index in CHOICE_CHESTS:
        chest = actors_sub.spawn_actor_from_class(chest_bp.generated_class(), unreal.Vector(x, y, 0.0), unreal.Rotator(0.0, 0.0, yaw))
        if chest is None:
            raise StageFailed(f"could not place {label}")
        chest.set_actor_label(label)
        chest.set_folder_path(folder)
        chest.set_editor_property("choice_group", group)
        chest.set_editor_property("choice_index", index)
    for label, x, y, yaw in MIRRORS:
        mirror = actors_sub.spawn_actor_from_class(unreal.PTMirrorActor, unreal.Vector(x, y, 0.0), unreal.Rotator(0.0, 0.0, yaw))
        if mirror is None:
            raise StageFailed(f"could not place {label}")
        mirror.set_actor_label(label)
        mirror.set_folder_path(folder)
        for component, look in ((mirror.get_editor_property("frame"), "Trunk"), (mirror.get_editor_property("glass"), "Water")):
            material = eal.load_asset(f"{PROP_DIR}/MI_PT_Starter_{look}")
            if material is not None:
                component.set_material(0, material)
    for label, x, y, yaw in COMPUTERS:
        place_computer(label, x, y, yaw, folder)
    # The village is a safe area: nothing wild chooses a target that stands in it.
    vx0, vx1, vy0, vy1 = VILLAGE
    town = actors_sub.spawn_actor_from_class(unreal.PTZoneRulesVolume, unreal.Vector((vx0 + vx1) / 2.0, (vy0 + vy1) / 2.0, 200.0))
    if town is None:
        raise StageFailed("could not place the town zone")
    town.set_actor_label("Zone_Town_Starter")
    town.set_folder_path(folder)
    town.set_actor_scale3d(unreal.Vector((vx1 - vx0) / 1000.0, (vy1 - vy0) / 1000.0, 2.0))
    rules = unreal.PTZoneRules()
    rules.set_editor_property("sanctuary", True)
    town.set_editor_property("rules", rules)
    # The gate: a trainer with no creature is turned back (the server decides; APTGateVolume).
    gate = actors_sub.spawn_actor_from_class(unreal.PTGateVolume, unreal.Vector(vx1 + 50.0, 0.0, 150.0))
    if gate is None:
        raise StageFailed("could not place the gate")
    gate.set_actor_label("Gate_Starter_NeedsPartner")
    gate.set_folder_path(folder)
    gate.set_actor_scale3d(unreal.Vector(0.5, (PATH_HALF + 60.0) / 300.0, 1.0))
    gate.set_editor_property("return_offset", unreal.Vector(-360.0, 0.0, 0.0))
    creature_class = unreal.load_class(None, CREATURE_CLASS)
    if creature_class is None:
        raise StageFailed(f"{CREATURE_CLASS} not found")
    for label, x, y, radius in ZONES:
        path = f"{SPAWN_DIR}/DA_PT_Spawn_Starter_{label}"
        table = eal.load_asset(path) if eal.does_asset_exist(path) else None
        if table is None:
            raise StageFailed(f"{path} not found: run Tools/unreal/spawn_tables.py first")
        zone = actors_sub.spawn_actor_from_class(unreal.PTSpawnZone, unreal.Vector(x, y, 0.0))
        if zone is None:
            raise StageFailed(f"could not place the zone {label}")
        zone.set_actor_label(f"SpawnZone_Starter_{label}")
        zone.set_folder_path(folder)
        zone.set_editor_property("table", table)
        zone.set_editor_property("creature_class", creature_class)
        zone.set_editor_property("radius", radius)


def build_navigation():
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    nav = actors_sub.spawn_actor_from_class(unreal.NavMeshBoundsVolume, unreal.Vector((WEST + EAST) / 2.0, (NORTH_EXT + SOUTH) / 2.0, 300.0))
    if nav is None:
        raise StageFailed("could not place the nav bounds")
    nav.set_actor_label("NavMeshBounds_Starter")
    nav.set_folder_path("Starter/Gameplay")
    nav.set_actor_scale3d(unreal.Vector((EAST - WEST + 800.0) / 200.0, (SOUTH - NORTH_EXT + 800.0) / 200.0, 1000.0 / 200.0))
    nav_sys = unreal.NavigationSystemV1.get_navigation_system(world)
    if nav_sys is None:
        raise StageFailed("no navigation system in the editor world")
    nav_sys.on_navigation_bounds_updated(nav)
    for navmesh in actors_sub.get_all_level_actors():
        if isinstance(navmesh, unreal.RecastNavMesh) and navmesh.get_editor_property("fixed_tile_pool_size"):
            navmesh.set_editor_property("fixed_tile_pool_size", False)
    if not unreal.PTEditorLevelLibrary.build_navigation_now(world):
        raise StageFailed("could not build the navigation")
    # The places that must be reachable: the starts, each NPC's front, each zone's center, and NOT the lake.
    def on_navmesh(x, y):
        projected = unreal.NavigationSystemV1.project_point_to_navigation(world, unreal.Vector(x, y, 0.0), None, None, unreal.Vector(60.0, 60.0, 200.0))
        return projected is not None and (projected[0] if isinstance(projected, tuple) else projected) is not None
    missing = [f"{x:.0f},{y:.0f}" for x, y in list(PLAYER_STARTS) + [(z[1], z[2]) for z in ZONES] + [(n["x"] + 150.0 * math.cos(math.radians(n["yaw"])), n["y"] + 150.0 * math.sin(math.radians(n["yaw"]))) for n in NPCS] + [(p[2] + 160.0 * math.cos(math.radians(p[4])), p[3] + 160.0 * math.sin(math.radians(p[4]))) for p in PORTALS] + [(FOREST[0] + 300.0, 0.0)] if not on_navmesh(x, y)]
    if missing:
        raise StageFailed(f"no navmesh at {missing}")
    if on_navmesh((LAKE[0] + LAKE[1]) / 2.0, (LAKE[2] + LAKE[3]) / 2.0):
        raise StageFailed("the lake is walkable: its blocker did not cut the navmesh")
    # A building is walked into: from the square there is a whole path to the middle of each (through its doorway).
    start = unreal.Vector(PLAYER_STARTS[0][0], PLAYER_STARTS[0][1], 0.0)
    for name, (bx, by) in (("the lab", (LAB[0], LAB[1] + 150.0)), ("the home", (HOME[0], HOME[1] + 150.0))):
        path = unreal.NavigationSystemV1.find_path_to_location_synchronously(world, start, unreal.Vector(bx, by, 0.0))
        if path is None or not path.is_valid() or path.is_partial():
            raise StageFailed(f"no way on foot from the square into {name}")
    log(f"navmesh: the starts, the NPCs and the {len(ZONES)} zones are reachable; the lab and the home are walked into; the lake is not walkable")


def main():
    result = "OK"
    try:
        if eal.does_asset_exist(MAP):
            if not level_sub.load_level(MAP):
                raise StageFailed(f"could not open {MAP}")
            for actor in actors_sub.get_all_level_actors():
                if not isinstance(actor, (unreal.WorldSettings, unreal.Brush)) or isinstance(actor, unreal.NavMeshBoundsVolume):
                    actors_sub.destroy_actor(actor)
        elif not level_sub.new_level(MAP):
            raise StageFailed(f"could not create {MAP}")
        build_materials()
        build_lighting()
        build_village()
        build_interiors()
        build_route()
        build_lake()
        build_forest()
        build_borders()
        build_gameplay()
        build_navigation()
        if not level_sub.save_current_level():
            raise StageFailed(f"could not save {MAP}")
        log(f"{MAP}: {sum(counts.values())} shapes ({', '.join(f'{k} {v}' for k, v in sorted(counts.items()))}), {len(ZONES)} spawn zones, {len(NPCS)} NPCs, {len(PORTALS)} portals, {len(SIGNS)} signs, {len(CHESTS) + len(CHOICE_CHESTS)} chests")
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


# place_creature_computer.py imports this file for its placement only.
if not os.environ.get("PT_STARTER_IMPORT_ONLY"):
    main()
