"""Import the owner's local Tripo NPC GLBs as static meshes.

LOCAL ONLY: source files are under docs/maps and generated assets under /Game/_LocalNpcModels; both are ignored.
Run with the editor closed:
  UnrealEditor-Cmd.exe TamerOnline.uproject -run=pythonscript -script=.../Tools/unreal/local_npc_models.py -unattended -nullrhi

The runtime only knows the folder and SM_Npc_<DialogueId or LookKey> convention. Idempotent; the final log line is
always the machine-readable result required by the Codex brief.
"""
import os

import unreal


PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SOURCE_DIR = os.path.join(PROJECT_DIR, "docs", "maps", "sprits", "ITENS_PARA_TRIPO_148_PNG", "08_Personagens_Completos")
DEST = "/Game/_LocalNpcModels"
REDUCED_DIR = os.path.join(PROJECT_DIR, "Saved", "TripoReduced", "npc")
TARGET_HEIGHT = 180.0
MODELS = (
    ("Professor carvalho.glb", "Professor"),
    ("Mark.glb", "Mart"),
    ("joy.glb", "Healer"),
    ("Comprador de creature.glb", "Buyer"),
)

eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


class ImportFailed(Exception):
    pass


def log(message):
    unreal.log(f"[PT] {message}")


MASTER = f"{DEST}/M_PT_LocalNpc"


def master_material():
    """A plain lit material with a base colour and a normal map (the reduced figures' bakes), made once."""
    if eal.does_asset_exist(MASTER):
        return eal.load_asset(MASTER)
    mel = unreal.MaterialEditingLibrary
    material = tools.create_asset("M_PT_LocalNpc", DEST, unreal.Material, unreal.MaterialFactoryNew())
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


def import_texture(path, name, normal):
    task = unreal.AssetImportTask()
    for field, value in (("filename", path), ("destination_path", DEST), ("destination_name", name), ("automated", True),
                         ("replace_existing", True), ("save", True)):
        task.set_editor_property(field, value)
    tools.import_asset_tasks([task])
    texture = eal.load_asset(f"{DEST}/{name}")
    if texture is None:
        raise ImportFailed(f"texture import failed: {path}")
    texture.set_editor_property("srgb", not normal)
    if normal:
        # The bake is tangent-space OpenGL (+Y): Unreal wants the green channel flipped (docs/pipeline/tripo-reduce.md).
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        texture.set_editor_property("flip_green_channel", True)
    eal.save_loaded_asset(texture)
    return texture


def dress_reduced(mesh, key, fbx):
    """The reduced figure's bakes on a material instance of M_PT_LocalNpc, on every section."""
    stem = os.path.splitext(fbx)[0]
    mel = unreal.MaterialEditingLibrary
    name = f"MI_Npc_{key}"
    path = f"{DEST}/{name}"
    instance = eal.load_asset(path) if eal.does_asset_exist(path) else tools.create_asset(
        name, DEST, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(instance, master_material())
    mel.set_material_instance_texture_parameter_value(instance, "BaseColorTex", import_texture(stem + "_BaseColor.png", f"T_Npc_{key}_BaseColor", False))
    mel.set_material_instance_texture_parameter_value(instance, "NormalTex", import_texture(stem + "_Normal.png", f"T_Npc_{key}_Normal", True))
    eal.save_loaded_asset(instance)
    for index in range(len(mesh.static_materials)):
        mesh.set_material(index, instance)


def import_one(filename, key):
    stem, extension = os.path.splitext(filename)
    posed = os.path.join(SOURCE_DIR, "_posed", f"{stem}_down{extension}")
    source = posed if os.path.isfile(posed) else os.path.join(SOURCE_DIR, filename)
    # The reduced figure (night item 17, Tools/blender/tripo_reduce.py --kind npc: 12,000 triangles and LODs, 1024 textures)
    # when it was made; the 1.5-million-triangle original otherwise.
    reduced = os.path.join(REDUCED_DIR, f"{stem}_down.fbx")
    if os.path.isfile(reduced):
        source = reduced
    if not os.path.isfile(source):
        raise ImportFailed(f"missing source: {source}")
    name = f"SM_Npc_{key}"
    target = f"{DEST}/{name}"
    mesh = eal.load_asset(target) if os.environ.get("PT_NPC_SCALE_ONLY") and eal.does_asset_exist(target) else None
    imported = []
    if not isinstance(mesh, unreal.StaticMesh):
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", source)
        task.set_editor_property("destination_path", DEST)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("replace_existing_settings", True)
        task.set_editor_property("save", True)
        tools.import_asset_tasks([task])
        imported = [eal.load_asset(path) for path in task.get_editor_property("imported_object_paths")]
        meshes = [asset for asset in imported if isinstance(asset, unreal.StaticMesh)]
        mesh = eal.load_asset(target) if eal.does_asset_exist(target) else None
        if not isinstance(mesh, unreal.StaticMesh) and len(meshes) == 1:
            source_path = meshes[0].get_path_name().split(".", 1)[0]
            if source_path != target:
                eal.rename_asset(source_path, target)
            mesh = eal.load_asset(target)
    if not isinstance(mesh, unreal.StaticMesh):
        kinds = ", ".join(type(asset).__name__ for asset in imported if asset) or "nothing"
        raise ImportFailed(f"{filename} did not produce one static mesh ({kinds})")

    # Bake one uniform scale into LOD 0. The GLBs' ground pivot and glTF-to-Unreal axes keep feet at Z=0 and front +X.
    bounds = mesh.get_bounds()
    height = bounds.box_extent.z * 2.0
    if height <= 1.0:
        raise ImportFailed(f"{name} has invalid height {height:.2f} cm")
    # A commandlet has no live editor subsystem instance, but its default object exposes the same non-deprecated API.
    subsystem = unreal.get_default_object(unreal.StaticMeshEditorSubsystem)
    settings = subsystem.get_lod_build_settings(mesh, 0)
    factor = TARGET_HEIGHT / height
    settings.set_editor_property("build_scale3d", unreal.Vector(factor, factor, factor))
    subsystem.set_lod_build_settings(mesh, 0, settings)
    if source.endswith(".fbx"):
        dress_reduced(mesh, key, source)
    eal.save_asset(target, only_if_is_dirty=False)
    variant = "reduced" if source.endswith(".fbx") else "arms-down" if source == posed else "original"
    log(f"{name}: {variant} static mesh, {height * factor:.1f} cm build height, {mesh.get_num_sections(0)} material sections")


def main():
    eal.make_directory(DEST)
    for filename, key in MODELS:
        import_one(filename, key)
    log("RESULT: OK")


try:
    main()
except Exception as exc:
    unreal.log_error(f"[PT] NPC model import failed: {exc}")
    unreal.log("[PT] RESULT: FAILED")
    raise
