"""The sound classes and the mix the options menu drives (2026-10-14): /Game/TamerOnline/Audio/SC_PT_Master with its two
children SC_PT_Music and SC_PT_Effects, and SM_PT_Options, the mix UPTOptionsSubsystem pushes with the player's three
volumes (UPTAudioSettings). A sound with no class of its own plays in SC_PT_Effects
([/Script/Engine.AudioSettings] DefaultSoundClassName); music sets SC_PT_Music.

Idempotent. Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/audio_classes.py" -unattended -nullrhi
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

FOLDER = "/Game/TamerOnline/Audio"
eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(message):
    unreal.log(f"[PT] {message}")


def make(name, cls, factory):
    path = f"{FOLDER}/{name}"
    asset = eal.load_asset(path) if eal.does_asset_exist(path) else asset_tools.create_asset(name, FOLDER, cls, factory)
    if asset is None:
        raise RuntimeError(f"could not make {path}")
    return asset


def main():
    result = "OK"
    try:
        eal.make_directory(FOLDER)
        master = make("SC_PT_Master", unreal.SoundClass, unreal.SoundClassFactory())
        music = make("SC_PT_Music", unreal.SoundClass, unreal.SoundClassFactory())
        effects = make("SC_PT_Effects", unreal.SoundClass, unreal.SoundClassFactory())
        master.set_editor_property("child_classes", [music, effects])
        for child in (music, effects):
            child.set_editor_property("parent_class", master)
        mix = make("SM_PT_Options", unreal.SoundMix, unreal.SoundMixFactory())
        for asset in (master, music, effects, mix):
            eal.save_loaded_asset(asset, only_if_is_dirty=False)
        log(f"sound classes and the options mix in {FOLDER}")
    except Exception as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
