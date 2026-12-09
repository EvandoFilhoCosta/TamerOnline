"""The starting island's town (the owner, 27/10: a first island with the lab, the player's house and the rest): the
buildings of L_World01's Aurora and Verdélia (local, /Game/_LocalWorld01), walked into (an auto door in each doorway,
a roof that hides while its player is inside), with their people: the professor who gives the first creature, the
healer and the creature computer, the shopkeeper, Mom. Local only, like the map.

Not run alone: pirate_map.py calls build_town() on the starting island (pirate_islands.py clears the pirate village
there first). The lab's walls are L_World01's, cut out of Aurora's plain structures by Tools/blender/pirate_lab_extract.py
into Saved/Pirate/SM_PT_PirateLab.fbx; import_lab() brings them in once.
"""
import math
import os
import random

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
TOWN_DIR = "/Game/_LocalPirate/Town"
LAB_FBX = os.path.join(PROJECT_DIR, "Saved", "Pirate", "SM_PT_PirateLab.fbx")
LAB_MESH = f"{TOWN_DIR}/SM_PT_PirateLab"
# Aurora's plain structures: the lab's walls take their materials by slot name.
PALLET_STRUCTURES = "/Game/_LocalWorld01/Aurora/Plain_Structures"
PALLET = "/Game/_LocalWorld01/Aurora"
VIRIDIAN = "/Game/_LocalWorld01/Verdélia"
NPC_BP = "/Game/TamerOnline/Interaction/BP_PT_Npc"
# The lab's plaster: the project's wall material in the cream of L_World01's houses (a local child of it).
LAB_WALL_PARENT = "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Wall"
LAB_WALL = f"{TOWN_DIR}/MI_PT_PirateLabWall"
LAB_WALL_COLOUR = (0.78, 0.72, 0.55)
DOOR_MATERIAL = "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Trunk"
COMPUTER_LOOKS = (("body", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Trunk"), ("screen", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Water"))
DOOR_WIDTH, DOOR_HEIGHT, WALL = 160.0, 240.0, 25.0

# A building: label, mesh, scale (x, y, z), its front ("+Y" for L_World01's copied buildings, "-X" for the lab),
# depth (cm, front wall to back wall), roofs [(mesh, offset in the building's frame cm, scale)], where it wants to be
# (bearing from the plaza in degrees, 0 = inland, away from the sea; distance cm) and its people [(kind, dialogue, flags, shop, ahead cm, aside cm)]:
# kind "npc" or "computer"; ahead is from the building's middle towards its door. Offsets and scales are L_World01's
# (Saved/World01/<Area>/placements.json: each roof's place in its building's frame).
LAB_RIBS = ((0.0, 1031.2), (129.7, 979.7), (181.2, 850.0), (129.7, 720.3), (0.0, 668.8), (-129.7, 720.3), (-181.2, 850.0), (-129.7, 979.7))
BUILDINGS = (
    ("Lab", LAB_MESH, (1.0, 1.0, 1.0), "-X", 1600.0,
     [(f"{PALLET}/Roof_V05_Laboratory_roof", (0.0, 0.0, 636.5), (1.0, 1.0, 1.0)),
      (f"{PALLET}/Roof_V05_Laboratory_dome", (340.0, 850.0, 822.5), (1.0, 1.0, 1.0))]
     + [(f"{PALLET}/Roof_V05_lab_dome_rib" + ("" if i == 0 else f"_{i:03d}"), (340.0 + dx, dy, 822.5), (1.0, 1.0, 1.0))
        for i, (dx, dy) in enumerate(LAB_RIBS)],
     (0.0, 2600.0),
     [("npc", "Professor", ("offers_starter",), None, 0.0, 0.0), ("npc", "Healer", ("heals_team",), None, 0.0, -350.0)]),
    ("Center", f"{VIRIDIAN}/Asset_v_center", (17.357, 17.357, 15.621), "+Y", 1680.0,
     [(f"{VIRIDIAN}/Asset_v_center_roof", (0.0, 0.0, 433.7), (18.293, 20.434, 18.293))],
     (75.0, 2600.0),
     [("npc", "Healer", ("heals_team",), None, -250.0, 0.0), ("computer", None, (), None, -250.0, 450.0)]),
    ("Mart", f"{VIRIDIAN}/Asset_v_mart", (14.283, 14.283, 10.712), "+Y", 1400.0,
     [(f"{VIRIDIAN}/Asset_v_mart_roof", (0.0, 0.0, 397.6), (15.062, 16.613, 11.447))],
     (120.0, 2800.0),
     [("npc", "Mart", (), "Mart_Starter", -200.0, 0.0)]),
    ("PlayerHouse", f"{PALLET}/Asset_house_pallet", (7.404, 7.404, 7.404), "+Y", 640.0,
     [(f"{PALLET}/Asset_house_roof", (-0.5, -14.4, 297.5), (7.726, 8.181, 7.758))],
     (-75.0, 2400.0),
     [("npc", "Mom", ("heals_team",), None, 0.0, 0.0)]),
    ("NeighbourHouse", f"{VIRIDIAN}/Asset_v05_house_1", (12.256, 12.256, 12.256), "+Y", 1060.0,
     [(f"{VIRIDIAN}/Asset_v05_house_1_roof", (-0.8, -23.9, 492.5), (12.789, 13.542, 12.842))],
     (-125.0, 2600.0),
     [("npc", "Citizen", (), None, 0.0, 0.0)]),
)
# A building's spot: looked for on this grid around where it wants to be, out to SEARCH; its ground may climb this
# much under its footprint (cm, the floor stands on the highest point, sunk by SINK), and keeps MARGIN to the others.
SEARCH, STEP, MAX_CLIMB, SINK, MARGIN = 6000.0, 250.0, 50.0, 15.0, 400.0
# Under every building a stone foundation down to the lowest ground of its footprint (cm below the floor beyond that):
# on a slope no wall hangs in the air (the owner, 28/10: houses and the lab were flying).
FOUNDATION_EXTRA = 60.0
FOUNDATION_MESH = "/Engine/BasicShapes/Cube"
FOUNDATION_LOOKS = ("/Game/_LocalWorld01/Look/MI_W01_Stone", "/Game/TamerOnline/Materials/Props/MI_PT_Starter_Rock")
# L_World01's building looks (tiles drawn over the colour atlas, Look/MI_W01_V05_building_*) on the roofs only: on
# the walls they make the plaster dark grey (L_World01 turned them off for that).
WORLD01_LOOK = "/Game/_LocalWorld01/Look"
ABOVE_SEA = 80.0
# How far inland of the old village's middle the town's square is (cm).
PLAZA_INLAND = 2500.0

# The town's dressing: grass tufts and flowers over its open ground and round oaks on its edge (SoStylized, local),
# never on a building, nor on the path from the square to a door. (mesh, count, scale range, reach from the square cm,
# walked through or not); the grass wears pirate_look.py's deeper green.
SO = "/Game/SoStylized/Environment"
GRASS_LOOK = "/Game/_LocalPirate/Look/MI_PT_PirateGrass"
DRESSING = ((f"{SO}/Foliage/SM_Grass1", 700, (0.55, 0.9), (0.0, 5200.0), False, GRASS_LOOK),
            (f"{SO}/Foliage/SM_Grass2", 700, (0.55, 0.9), (0.0, 5200.0), False, GRASS_LOOK),
            (f"{SO}/Foliage/SM_Flower_Daisies1", 90, (0.8, 1.2), (600.0, 4200.0), False, None),
            (f"{SO}/Foliage/SM_Flower_TulipsRed", 50, (0.7, 1.0), (600.0, 4200.0), False, None),
            (f"{SO}/Foliage/SM_Flower_TulipsYellow", 50, (0.7, 1.0), (600.0, 4200.0), False, None),
            (f"{SO}/Foliage/SM_Bush1", 40, (0.8, 1.2), (2500.0, 5200.0), True, None),
            (f"{SO}/Trees/Oak/SM_OakTree1", 6, (0.8, 1.0), (4200.0, 6200.0), True, None),
            (f"{SO}/Trees/Oak/SM_OakTree3", 6, (0.8, 1.0), (4200.0, 6200.0), True, None),
            (f"{SO}/Trees/Oak/SM_OakTree4", 6, (0.8, 1.0), (4200.0, 6200.0), True, None))
PATH_HALF = 220.0

eal = unreal.EditorAssetLibrary
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def lab_wall():
    """MI_PT_PirateLabWall: the wall material, every colour parameter cream."""
    mel = unreal.MaterialEditingLibrary
    look = eal.load_asset(LAB_WALL) if eal.does_asset_exist(LAB_WALL) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        LAB_WALL.rsplit("/", 1)[1], TOWN_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(look, eal.load_asset(LAB_WALL_PARENT))
    mel.set_material_instance_vector_parameter_value(look, "BaseColor", unreal.LinearColor(*LAB_WALL_COLOUR, 1.0))
    mel.update_material_instance(look)
    eal.save_loaded_asset(look, False)
    return look


def import_lab():
    """The lab's walls as a static mesh (imported again on every run), with Aurora's materials by slot name and
    per-triangle collision."""
    lab_wall()
    if not os.path.exists(LAB_FBX):
        raise RuntimeError(f"no {LAB_FBX}: run Tools/blender/pirate_lab_extract.py")
    options = unreal.FbxImportUI()
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    options.set_editor_property("import_animations", False)
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    data = options.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("generate_lightmap_u_vs", False)
    data.set_editor_property("convert_scene", True)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", LAB_FBX)
    task.set_editor_property("destination_path", TOWN_DIR)
    task.set_editor_property("destination_name", LAB_MESH.rsplit("/", 1)[1])
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = eal.load_asset(LAB_MESH)
    box = mesh.get_bounding_box() if mesh else None
    if box is None or box.max.z - box.min.z < 100.0:
        raise RuntimeError(f"{LAB_FBX} came in empty or flat")
    source = eal.load_asset(PALLET_STRUCTURES)
    by_slot = {str(m.get_editor_property("material_slot_name")): m.get_editor_property("material_interface")
               for m in source.get_editor_property("static_materials")} if source else {}
    materials = mesh.get_editor_property("static_materials")
    for entry in materials:
        slot = str(entry.get_editor_property("material_slot_name"))
        # The walls cut out of the plain structures read a dark corner of their colour atlas: plain plaster instead.
        found = eal.load_asset(LAB_WALL) if "building" in slot else by_slot.get(slot)
        if found is not None:
            entry.set_editor_property("material_interface", found)
    mesh.set_editor_property("static_materials", materials)
    body = mesh.get_editor_property("body_setup")
    if body is not None:
        body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    eal.save_loaded_asset(mesh, only_if_is_dirty=False)
    return mesh


def dress_building(component):
    """L_World01's building look on the slots that have one (WORLD01_LOOK)."""
    for slot in range(component.get_num_materials()):
        current = component.get_material(slot)
        name = current.get_name() if current else ""
        look = f"{WORLD01_LOOK}/MI_W01_{name}"
        if name.startswith("V05_building_") and eal.does_asset_exist(look):
            component.set_material(slot, eal.load_asset(look))


def axes(front, yaw):
    """(across, front) of a building turned by yaw, as unit vectors across the ground."""
    a = math.radians(yaw)
    x_axis = unreal.Vector(math.cos(a), math.sin(a), 0.0)
    y_axis = unreal.Vector(-math.sin(a), math.cos(a), 0.0)
    if front == "+Y":
        return x_axis, y_axis
    return y_axis, x_axis * -1.0  # the lab: its front is local -X, its doorway runs along local Y


def local_to_world(at, yaw, offset):
    a = math.radians(yaw)
    return unreal.Vector(at.x + offset[0] * math.cos(a) - offset[1] * math.sin(a),
                         at.y + offset[0] * math.sin(a) + offset[1] * math.cos(a), at.z + offset[2])


def inland_bearing(world, plaza, sea, landscape, trace):
    """The direction (degrees) from the plaza with the most dry land of the island ahead."""
    def dry(angle):
        count = 0
        for reach in (2000.0, 3500.0, 5000.0, 6500.0):
            x = plaza.x + reach * math.cos(math.radians(angle))
            y = plaza.y + reach * math.sin(math.radians(angle))
            hit = trace(world, x, y)
            count += 1 if hit and hit[2] == landscape and hit[0] > sea + ABOVE_SEA else 0
        return count
    scores = {angle: dry(angle) for angle in range(0, 360, 15)}
    # Smoothed over the neighbours, so a narrow strip of land does not win.
    return max(scores, key=lambda a: scores[a] * 2 + scores[(a + 15) % 360] + scores[(a - 15) % 360])


def off_path(x, y, plaza, doors):
    """Not on the straight path from the square to a door (PATH_HALF either side)."""
    for door in doors:
        dx, dy = door.x - plaza.x, door.y - plaza.y
        length = dx * dx + dy * dy
        t = max(0.0, min(1.0, ((x - plaza.x) * dx + (y - plaza.y) * dy) / length)) if length > 0 else 0.0
        if math.hypot(x - (plaza.x + t * dx), y - (plaza.y + t * dy)) < PATH_HALF:
            return False
    return True


def dress_town(world, plaza, taken, doors, sea, landscape, trace):
    """Grass, flowers, bushes and oaks around the town (instanced, one actor per kind); returns their actors."""
    rng = random.Random(27)
    placed = []
    for mesh_path, count, (low, high), (near, far), solid, look in DRESSING:
        mesh = eal.load_asset(mesh_path)
        if mesh is None:
            raise RuntimeError(f"no {mesh_path}")
        transforms = []
        for _ in range(count * 3):
            if len(transforms) >= count:
                break
            angle, reach = rng.uniform(0.0, 2.0 * math.pi), math.sqrt(rng.uniform(near * near, far * far))
            x, y = plaza.x + reach * math.cos(angle), plaza.y + reach * math.sin(angle)
            margin = 900.0 if solid else 250.0
            if any(math.hypot(x - tx, y - ty) < tr + margin for tx, ty, tr in taken) or not off_path(x, y, plaza, doors):
                continue
            hit = trace(world, x, y)
            if not hit or hit[2] != landscape or hit[0] < sea + ABOVE_SEA or hit[1] < 0.85:
                continue
            size = rng.uniform(low, high)
            transforms.append(unreal.Transform(unreal.Vector(x, y, hit[0] - 5.0), unreal.Rotator(0.0, 0.0, rng.uniform(0.0, 360.0)), unreal.Vector(size, size, size)))
        if not transforms:
            continue
        actor = unreal.PTEditorLevelLibrary.spawn_instances(world, mesh, transforms, f"Town_{mesh_path.rsplit('/', 1)[1]}", solid, not solid)
        if actor is None:
            raise RuntimeError(f"could not place {mesh_path}")
        if look:
            component = actor.get_component_by_class(unreal.HierarchicalInstancedStaticMeshComponent)
            material = eal.load_asset(look)
            for slot in range(component.get_num_materials() if component and material else 0):
                component.set_material(slot, material)
        placed.append(actor)
    unreal.log(f"[PT] town: dressed with {len(placed)} kinds of plants and trees")
    return placed


def build_town(world, plaza, sea, landscape, trace, spawn):
    """The town around plaza on landscape. trace(world, x, y, top) -> (z, normal z, actor) or None; spawn(cls, label,
    where, rotation) places an actor in the map's own folder. Returns ([(x, y, radius)] of the buildings' footprints,
    the square's middle)."""
    lab = import_lab()
    npc_bp = eal.load_asset(NPC_BP)
    taken = []
    min_heights = {}
    door_spots = []
    doors = people = 0
    inland = inland_bearing(world, plaza, sea, landscape, trace)
    # The town's square stands inland of the old village's middle (that was on the beach); the buildings ring it.
    plaza = unreal.Vector(plaza.x + PLAZA_INLAND * math.cos(math.radians(inland)), plaza.y + PLAZA_INLAND * math.sin(math.radians(inland)), 0.0)
    unreal.log(f"[PT] town: inland is {inland} degrees, the square at ({plaza.x:.0f}, {plaza.y:.0f})")
    for label, mesh_path, scale, front, depth, roofs, (bearing, distance), residents in BUILDINGS:
        mesh = lab if mesh_path == LAB_MESH else eal.load_asset(mesh_path)
        if mesh is None:
            raise RuntimeError(f"{label}: no {mesh_path} (L_World01's local buildings)")
        box = mesh.get_bounding_box()
        half_x = (box.max.x - box.min.x) * 0.5 * scale[0]
        half_y = (box.max.y - box.min.y) * 0.5 * scale[1]
        middle_x = (box.max.x + box.min.x) * 0.5 * scale[0]
        middle_y = (box.max.y + box.min.y) * 0.5 * scale[1]
        radius = math.hypot(half_x, half_y)
        heading = math.radians(inland + bearing)
        want = unreal.Vector(plaza.x + distance * math.cos(heading), plaza.y + distance * math.sin(heading), 0.0)
        best = None
        steps = int(SEARCH / STEP)
        candidates = sorted(((want.x + i * STEP, want.y + j * STEP) for i in range(-steps, steps + 1) for j in range(-steps, steps + 1)),
                            key=lambda p: math.hypot(p[0] - want.x, p[1] - want.y))
        for cx, cy in candidates:
            # Its door towards the plaza, on one of the four quarters.
            facing = math.degrees(math.atan2(plaza.y - cy, plaza.x - cx))
            yaw = round((facing - (90.0 if front == "+Y" else 180.0)) / 90.0) * 90.0
            centre = local_to_world(unreal.Vector(cx, cy, 0.0), yaw, (middle_x, middle_y, 0.0))
            if any(math.hypot(centre.x - tx, centre.y - ty) < radius + tr + MARGIN for tx, ty, tr in taken):
                continue
            heights = []
            for fx in (-1.0, 0.0, 1.0):
                for fy in (-1.0, 0.0, 1.0):
                    p = local_to_world(unreal.Vector(cx, cy, 0.0), yaw, (middle_x + fx * half_x, middle_y + fy * half_y, 0.0))
                    hit = trace(world, p.x, p.y)
                    if not hit or hit[2] != landscape or hit[0] < sea + ABOVE_SEA:
                        heights = None
                        break
                    heights.append(hit[0])
                if heights is None:
                    break
            if heights and max(heights) - min(heights) <= MAX_CLIMB:
                best = (cx, cy, max(heights) - SINK, yaw, centre)
                min_heights[(cx, cy, yaw)] = min(heights)
                break
        if best is None:
            unreal.log_warning(f"[PT] town: no flat spot for {label} near bearing {bearing}")
            continue
        cx, cy, floor, yaw, centre = best
        taken.append((centre.x, centre.y, radius))
        at = unreal.Vector(cx, cy, floor)
        building = spawn(unreal.StaticMeshActor, f"Town_{label}", at, unreal.Rotator(0.0, 0.0, yaw))
        building.static_mesh_component.set_static_mesh(mesh)
        building.set_actor_scale3d(unreal.Vector(*scale))
        if mesh_path == LAB_MESH:
            # The lab's walls: the cream plaster on the placed building (the imported mesh keeps the engine's grid).
            for slot_index in range(building.static_mesh_component.get_num_materials()):
                building.static_mesh_component.set_material(slot_index, eal.load_asset(LAB_WALL))
        lowest = min_heights[(cx, cy, yaw)]
        foundation = spawn(unreal.StaticMeshActor, f"Town_{label}_Foundation", unreal.Vector(centre.x, centre.y, 0.0), unreal.Rotator(0.0, 0.0, yaw))
        depth = floor - lowest + FOUNDATION_EXTRA
        foundation.static_mesh_component.set_static_mesh(eal.load_asset(FOUNDATION_MESH))
        foundation.set_actor_scale3d(unreal.Vector(half_x * 2.0 / 100.0 + 0.3, half_y * 2.0 / 100.0 + 0.3, depth / 100.0))
        foundation.set_actor_location(unreal.Vector(centre.x, centre.y, floor - 2.0 - depth * 0.5), False, False)
        stone = next((eal.load_asset(p) for p in FOUNDATION_LOOKS if eal.does_asset_exist(p)), None)
        if stone is not None:
            foundation.static_mesh_component.set_material(0, stone)
        for index, (roof_path, offset, roof_scale) in enumerate(roofs):
            roof_mesh = eal.load_asset(roof_path)
            if roof_mesh is None:
                raise RuntimeError(f"{label}: no roof {roof_path}")
            roof = spawn(unreal.PTRoofActor, f"Town_{label}_Roof_{index}", local_to_world(at, yaw, offset), unreal.Rotator(0.0, 0.0, yaw))
            roof.set_actor_scale3d(unreal.Vector(*roof_scale))
            component = roof.get_editor_property("mesh")
            component.set_static_mesh(roof_mesh)
            dress_building(component)
            component.set_collision_profile_name("NoCollision")
            # Hidden while its player stands inside the building (the footprint, in the map's axes).
            quarter = int(round(yaw / 90.0)) % 2 == 1
            roof.set_editor_property("inside_extent", unreal.Vector2D(half_y if quarter else half_x, half_x if quarter else half_y))
        across, front_axis = axes(front, yaw)
        middle = local_to_world(at, yaw, (middle_x, middle_y, 0.0))
        # The doorway is depth/2 from the building's own place (L_World01's rule), on its front wall.
        door = at + front_axis * (depth * 0.5 - WALL * 0.5)
        door_hit = trace(world, door.x, door.y, floor + 300.0)
        door.z = door_hit[0] if door_hit else floor
        door_actor = spawn(unreal.PTAutoDoor, f"Town_{label}_Door", door - across * (DOOR_WIDTH * 0.5),
                           unreal.Rotator(0.0, 0.0, math.degrees(math.atan2(across.y, across.x))))
        door_actor.set_editor_property("width", DOOR_WIDTH)
        door_actor.set_editor_property("height", DOOR_HEIGHT)
        material = eal.load_asset(DOOR_MATERIAL)
        if material is not None:
            door_actor.get_editor_property("panel").set_material(0, material)
        doors += 1
        door_spots.append(door)
        for kind, dialogue, flags, shop, ahead, aside in residents:
            spot = middle + front_axis * ahead + across * aside
            spot_hit = trace(world, spot.x, spot.y, floor + 300.0)
            where = unreal.Vector(spot.x, spot.y, (spot_hit[0] if spot_hit else floor) + 5.0)
            facing = unreal.Rotator(0.0, 0.0, math.degrees(math.atan2(front_axis.y, front_axis.x)))
            if kind == "computer":
                actor = spawn(unreal.PTCreatureComputerActor, f"Town_{label}_Computer", where, facing)
                for component_name, look in COMPUTER_LOOKS:
                    look_material = eal.load_asset(look)
                    if look_material is not None:
                        actor.get_editor_property(component_name).set_material(0, look_material)
            else:
                actor = spawn(npc_bp.generated_class(), f"Town_{label}_{dialogue}", where, facing)
                for flag in flags:
                    actor.set_editor_property(flag, True)
                actor.set_editor_property("dialogue_id", dialogue)
                if shop:
                    actor.set_editor_property("shop_id", shop)
            people += 1
        unreal.log(f"[PT] town: {label} at ({cx:.0f}, {cy:.0f}, {floor:.0f}) turned {yaw:.0f}")
    unreal.log(f"[PT] town: {len(taken)} buildings, {doors} doors, {people} people")
    return taken, plaza, door_spots
