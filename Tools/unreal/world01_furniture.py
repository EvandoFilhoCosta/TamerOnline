"""Import the reduced local Center counter and shelf before running world01_build.py.

Stable asset names, replacement imports and rebuilt box collision make reruns idempotent.
All furniture assets stay under /Game/_LocalWorld01/Furniture.
"""
import json
import os

import unreal


PROJECT_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SOURCE = os.path.join(PROJECT_DIR, "Saved", "TripoReduced")
DEST = "/Game/_LocalWorld01/Furniture"
MASTER = "/Game/_LocalNpcModels/M_PT_LocalNpc"
MODELS = (("099_balcao_centro", "CenterCounter"), ("108_estante_vazia", "Shelf"))
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary


def log(message):
    unreal.log(f"[PT] {message}")


def master_material():
    """Use the same parent and texture parameters as local_npc_models.py."""
    if eal.does_asset_exist(MASTER):
        return eal.load_asset(MASTER)
    # Create the shared parent if NPC models have not been imported on this machine.
    folder, name = MASTER.rsplit("/", 1)
    eal.make_directory(folder)
    material = tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    base = mel.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -500, -100)
    base.set_editor_property("parameter_name", "BaseColorTex")
    mel.connect_material_property(base, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    normal = mel.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -500, 200)
    normal.set_editor_property("parameter_name", "NormalTex")
    normal.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    normal.set_editor_property("texture", eal.load_asset("/Engine/EngineMaterials/FlatNormal"))
    mel.connect_material_property(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)
    rough = mel.create_material_expression(material, unreal.MaterialExpressionConstant, -300, 400)
    rough.set_editor_property("r", 0.8)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(material)
    eal.save_loaded_asset(material)
    return material


def import_asset(filename, name, options=None):
    task = unreal.AssetImportTask()
    for field, value in (("filename", filename), ("destination_path", DEST), ("destination_name", name),
                         ("automated", True), ("replace_existing", True),
                         ("replace_existing_settings", True), ("save", True)):
        task.set_editor_property(field, value)
    if options is not None:
        task.set_editor_property("options", options)
    tools.import_asset_tasks([task])
    asset = eal.load_asset(f"{DEST}/{name}")
    if asset is None:
        raise RuntimeError(f"import did not create {DEST}/{name}: {filename}")
    return asset


def import_one(stem, key, parent):
    source = os.path.join(SOURCE, stem)
    with open(source + "_report.json", encoding="utf-8") as stream:
        report = json.load(stream)
    log(f"{stem}: report LOD triangles {report['lod_triangles']}; "
        f"source size {report['source']['dimensions_m']} m; report status {report['status']}")
    if not report.get("budget_pass", False):
        unreal.log_warning(f"[PT] {stem}: reduction report exceeds its LOD budget; importing the requested reduced model")
    options = unreal.FbxImportUI()
    for field, value in (("import_mesh", True), ("import_as_skeletal", False), ("import_materials", False),
                         ("import_textures", False), ("import_animations", False),
                         ("automated_import_should_detect_type", False),
                         ("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)):
        options.set_editor_property(field, value)
    data = options.get_editor_property("static_mesh_import_data")
    for field, value in (("combine_meshes", True), ("import_mesh_lo_ds", True),
                         ("auto_generate_collision", False), ("generate_lightmap_u_vs", False),
                         ("convert_scene", True), ("force_front_x_axis", False)):
        data.set_editor_property(field, value)
    mesh = import_asset(source + ".fbx", f"SM_W01_{key}", options)
    if not isinstance(mesh, unreal.StaticMesh):
        raise RuntimeError(f"{stem}: expected a static mesh")
    textures = []
    for suffix in ("BaseColor", "Normal"):
        texture = import_asset(source + f"_{suffix}.png", f"T_W01_{key}_{suffix}")
        normal = suffix == "Normal"
        texture.set_editor_property("srgb", not normal)
        texture.set_editor_property("max_texture_size", 2048)
        if normal:
            texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            texture.set_editor_property("flip_green_channel", True)
        eal.save_loaded_asset(texture)
        textures.append(texture)
    name = f"MI_W01_{key}"
    instance = eal.load_asset(f"{DEST}/{name}") if eal.does_asset_exist(f"{DEST}/{name}") else tools.create_asset(
        name, DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(instance, parent)
    for parameter, texture in zip(("BaseColorTex", "NormalTex"), textures):
        mel.set_material_instance_texture_parameter_value(instance, parameter, texture)
    eal.save_loaded_asset(instance)
    for slot in range(len(mesh.static_materials)):
        mesh.set_material(slot, instance)
    subsystem = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.get_default_object(unreal.StaticMeshEditorSubsystem)
    subsystem.remove_collisions(mesh)
    if subsystem.add_simple_collisions(mesh, unreal.ScriptingCollisionShapeType.BOX) < 0:
        raise RuntimeError(f"{stem}: could not create box collision")
    mesh.get_editor_property("body_setup").set_editor_property(
        "collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AND_COMPLEX)
    nanite = mesh.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", False)
    mesh.set_editor_property("nanite_settings", nanite)
    bounds = mesh.get_bounds().box_extent
    if min(bounds.x, bounds.y, bounds.z) <= 0.0:
        raise RuntimeError(f"{stem}: invalid mesh bounds")
    eal.save_loaded_asset(mesh, only_if_is_dirty=False)
    log(f"SM_W01_{key}: imported size {(bounds.x * 2, bounds.y * 2, bounds.z * 2)} cm; "
        f"{subsystem.get_lod_count(mesh)} LODs; box collision")


def main():
    # Check all inputs before replacing any assets.
    for stem, _ in MODELS:
        for suffix in (".fbx", "_BaseColor.png", "_Normal.png", "_report.json"):
            path = os.path.join(SOURCE, stem + suffix)
            if not os.path.isfile(path):
                raise RuntimeError(f"missing furniture source: {path}")
    eal.make_directory(DEST)
    parent = master_material()
    for stem, key in MODELS:
        import_one(stem, key, parent)
    log("RESULT: OK")


try:
    main()
except Exception as failure:
    unreal.log_error(f"[PT] furniture import failed: {failure}")
    log("RESULT: FAILED")
    raise
