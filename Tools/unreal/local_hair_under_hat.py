"""Local only: under a hat, each hair of the character pack is drawn as the short buzzcut (2026-10-19, F32).

build_modular_studio_assets.py sets FPTBodyPartEntry::UnderHatPart when it makes the catalog; this pass writes the
same into an existing local part catalog without making everything again. Idempotent. Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/local_hair_under_hat.py" -unattended -nullrhi
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

PARTS = "/Game/_LocalModularCharacter/DA_DevelopmentParts"
# The buzzcut of each body (build_modular_studio_assets.py HAIR_IDS): male body 3, female body 4.
BUZZCUT = {3: 4, 4: 7}


def main():
    result = "OK"
    parts = unreal.EditorAssetLibrary.load_asset(PARTS) if unreal.EditorAssetLibrary.does_asset_exist(PARTS) else None
    if parts is None:
        unreal.log_error(f"[PT] {PARTS} not found: run build_modular_studio_assets.py first")
        result = "FAILED"
    else:
        rows = list(parts.get_editor_property("parts"))
        changed = 0
        for index, row in enumerate(rows):
            if row.get_editor_property("type") != unreal.PTBodyPart.HAIR:
                continue
            under = BUZZCUT.get(row.get_editor_property("body_id"), 0)
            if row.get_editor_property("part_id") == under:
                under = 0  # the buzzcut is itself
            if row.get_editor_property("under_hat_part") != under:
                row.set_editor_property("under_hat_part", under)
                rows[index] = row
                changed += 1
        parts.set_editor_property("parts", rows)
        unreal.EditorAssetLibrary.save_loaded_asset(parts, only_if_is_dirty=False)
        unreal.log(f"[PT] {PARTS}: {changed} hairs draw the buzzcut under a hat")
    unreal.log(f"[PT] RESULT: {result}")


main()
