"""UI: the fonts of the canvas as Font Face assets (docs/gdd/idioma.md, docs/pipeline/external-art.md).

Source: Art/UI/Fonts/<Family>/<Family>-<Weight>.ttf (Google Fonts, SIL Open Font License 1.1; fetched by
Tools/ui/fetch_fonts.py, licence texts next to the files). Writes /Game/TamerOnline/UI/Fonts/FF_<Family>_<Weight>, each with
the file's bytes inside it. The game finds them through [/Script/PTUI.PTUIFontSettings] in DefaultGame.ini.

Idempotent. Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/ui_import_fonts.py" -unattended -nullrhi
"""
import glob
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SOURCE = os.path.join(PROJECT_DIR, "Art", "UI", "Fonts")
DEST = "/Game/TamerOnline/UI/Fonts"


def log(msg):
    unreal.log(f"[PT] {msg}")


def main():
    files = sorted(glob.glob(os.path.join(SOURCE, "*", "*.ttf")))
    if not files:
        unreal.log_error(f"[PT] no .ttf under {SOURCE}: run Tools/ui/fetch_fonts.py first")
        log("RESULT: FAILED")
        return
    unreal.EditorAssetLibrary.make_directory(DEST)
    failed = []
    for path in files:
        name = "FF_" + os.path.splitext(os.path.basename(path))[0].replace("-", "_")
        if unreal.PTEditorLevelLibrary.import_font_face(path.replace("\\", "/"), f"{DEST}/{name}"):
            log(f"{DEST}/{name} <- {os.path.basename(path)}")
        else:
            failed.append(name)
    for name in failed:
        unreal.log_error(f"[PT] {name} could not be written")
    log(f"{len(files) - len(failed)} of {len(files)} font faces")
    log(f"RESULT: {'FAILED' if failed else 'OK'}")


main()
