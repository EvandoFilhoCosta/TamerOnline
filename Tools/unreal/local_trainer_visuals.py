"""The trainer's male and female models from the local character pack (2026-10-19; docs/pipeline/external-art.md).

Writes /Game/_LocalPlaceholder/DA_PT_LocalTrainerVisuals (UPTLocalTrainerVisuals; git-ignored, never committed): body 1
of the appearance catalog shows the pack's male, body 2 its tall female, each put together from the pack's parts (a
head as the leader of the pose, clothes, hands, hair) with the pack's own animation Blueprint. Nothing of the pack is
copied or changed. Without the pack (Content/Action_Male_and_Female, copied from docs/maps) it only says so.
Delete the asset to get the gray bodies back.

Idempotent. Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/local_trainer_visuals.py" -unattended -nullrhi
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

PACK = "/Game/Action_Male_and_Female"
ASSET_DIR = "/Game/_LocalPlaceholder"
ASSET = f"{ASSET_DIR}/DA_PT_LocalTrainerVisuals"
# body id of DA_PT_AppearanceCatalog: (the leader, the parts, the animation Blueprint)
BODIES = {
    1: ("Meshes/Bodies/Male/SK_Male_Head_White",
        ("Meshes/Clothes/Male/SK_Male_Upper_Hoodie", "Meshes/Clothes/Male/SK_Male_Pants_Jeans", "Meshes/Clothes/Male/SK_Male_Shoes_Sneakers",
         "Meshes/Bodies/Male/SK_Male_Body_Hands", "Meshes/Head_Attachments/Male/SK_Male_Hair_001_Default"),
        "Animations/Male/ABP_ThirdPerson_Male"),
    2: ("Meshes/Bodies/Tall_Female/SK_Female_Head_White",
        ("Meshes/Clothes/Tall_Female/SK_Female_Upper_Hoodie", "Meshes/Clothes/Tall_Female/SK_Female_Pants_Jeans", "Meshes/Clothes/Tall_Female/SK_Female_Shoes_Sneakers",
         "Meshes/Bodies/Tall_Female/SK_Female_Body_Hands", "Meshes/Head_Attachments/Tall_Female/SK_Female_Hair_002_Medium"),
        "Animations/Tall_Female/ABP_ThirdPerson_Female_Tall"),
}

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[PT] {msg}")


def describe(mesh):
    text = unreal.PTPlaceholderImportLibrary.describe_skeletal_mesh(mesh)
    return dict(line.split("=", 1) for line in text.splitlines() if "=" in line)


def main():
    if not eal.does_directory_exist(PACK):
        log(f"{PACK} is not on this machine: nothing written (the trainers keep the gray bodies)")
        log("RESULT: OK")
        return
    entries = []
    for body_id, (leader, parts, anim) in sorted(BODIES.items()):
        paths = [f"{PACK}/{leader}"] + [f"{PACK}/{part}" for part in parts]
        missing = [path for path in paths + [f"{PACK}/{anim}"] if not eal.does_asset_exist(path)]
        if missing:
            unreal.log_error(f"[PT] body {body_id}: not in the pack: {missing}")
            log("RESULT: FAILED")
            return
        meshes = [eal.load_asset(path) for path in paths]
        triangles = sum(int(describe(mesh).get("tris_lod0", "0")) for mesh in meshes)
        blueprint = eal.load_asset(f"{PACK}/{anim}")
        entry = unreal.PTLocalTrainerBody()
        entry.set_editor_property("body_id", body_id)
        entry.set_editor_property("body", meshes[0])
        entry.set_editor_property("parts", meshes[1:])
        entry.set_editor_property("anim_class", blueprint.generated_class())
        entries.append(entry)
        log(f"body {body_id}: {len(meshes)} parts, {triangles} triangles at LOD0 (budget 12,000 to 20,000), {describe(meshes[0]).get('bones', '?')} bones, animation {anim}")
    eal.make_directory(ASSET_DIR)
    visuals = eal.load_asset(ASSET) if eal.does_asset_exist(ASSET) else None
    if visuals is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.PTLocalTrainerVisuals)
        visuals = asset_tools.create_asset("DA_PT_LocalTrainerVisuals", ASSET_DIR, unreal.PTLocalTrainerVisuals, factory)
    visuals.set_editor_property("bodies", entries)
    eal.save_asset(ASSET, only_if_is_dirty=False)
    log(f"{ASSET}: {len(entries)} bodies")
    log("RESULT: OK")


main()
