"""Import the three Saved/FishingProps FBX meshes into /Game/TamerOnline/World/Fishing.

Idempotent: replace the same assets, preserve FBX vertex colours and materials, disable collision.
Run after the C++ build, before m10_dev_field_pieces.py and world01_build.py.
Last line on success: "[PT] RESULT: OK".
"""
import os
import unreal

SOURCE = os.path.join(os.path.dirname(__file__), "..", "..", "Saved", "FishingProps")
DEST = "/Game/TamerOnline/World/Fishing"
NAMES = ("SM_PT_FishingRod", "SM_PT_FishingFloat", "SM_PT_FishingSpotMarker")
eal = unreal.EditorAssetLibrary


def log(message):
    unreal.log(f"[PT] {message}")


def main():
    for name in NAMES:
        if not os.path.isfile(os.path.join(SOURCE, name + ".fbx")):
            raise RuntimeError(f"missing fishing source: {name}.fbx")
    mesh_sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    for name in NAMES:
        options = unreal.FbxImportUI()
        for key, value in (("import_mesh", True), ("import_as_skeletal", False),
                           ("import_materials", True), ("import_textures", True),
                           ("import_animations", False), ("automated_import_should_detect_type", False),
                           ("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)):
            options.set_editor_property(key, value)
        data = options.get_editor_property("static_mesh_import_data")
        for key, value in (("combine_meshes", True), ("auto_generate_collision", False),
                           ("generate_lightmap_u_vs", False), ("convert_scene", True),
                           ("force_front_x_axis", False),
                           ("vertex_color_import_option", unreal.VertexColorImportOption.REPLACE)):
            data.set_editor_property(key, value)
        task = unreal.AssetImportTask()
        for key, value in (("filename", os.path.abspath(os.path.join(SOURCE, name + ".fbx"))),
                           ("destination_path", DEST), ("destination_name", name),
                           ("automated", True), ("replace_existing", True),
                           ("replace_existing_settings", True), ("save", True), ("options", options)):
            task.set_editor_property(key, value)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        mesh = eal.load_asset(f"{DEST}/{name}")
        if not isinstance(mesh, unreal.StaticMesh):
            raise RuntimeError(f"could not import static mesh {name}")
        if mesh_sub is not None:
            mesh_sub.remove_collisions(mesh)
        else:
            unreal.EditorStaticMeshLibrary.remove_collisions(mesh)
        body = mesh.get_editor_property("body_setup")
        if body is None:
            raise RuntimeError(f"{name}: no body setup for collision settings")
        body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
        profile = body.get_editor_property("default_instance")
        profile.set_editor_property("collision_profile_name", "NoCollision")
        profile.set_editor_property("collision_enabled", unreal.CollisionEnabled.NO_COLLISION)
        body.set_editor_property("default_instance", profile)
        if not eal.save_loaded_asset(mesh, only_if_is_dirty=False):
            raise RuntimeError(f"could not save {name}")
        log(f"{DEST}/{name}: static mesh, FBX colours/materials, no collision")
    if not eal.save_directory(DEST, only_if_is_dirty=False, recursive=True):
        raise RuntimeError(f"could not save materials/textures in {DEST}")


try:
    main()
    log("RESULT: OK")
except Exception as error:
    unreal.log_error(f"[PT] {error}")
    log("RESULT: FAILED")
