"""Local only: the new character's emotes and its NPCs' standing gestures (2026-10-14).

The old "Cheer" montage belongs to the gray trainer's skeleton and does not play on the modular bodies. This script
makes, from the standing animations retarget_modular_idles.py brought over (Prepared/Animations/<M or F>/Idles), one
montage per emote and per body, an emote set per body (DA_PT_Emotes_<M or F>), and writes into the local development
catalog, for the male and the female body: EmoteSet (what a trainer of that body plays) and IdleGestures (what its NPCs
play now and then between idle loops). Never committed (it lives in /Game/_LocalModularCharacter).

Emote ids are the PTUI String Table names "Emote.<Id>"; index 0 is the quick emote (the emote key tapped).
build_modular_studio_assets.py runs this at its end (it remakes the catalog's bodies). Idempotent. Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/local_trainer_emotes.py" -unattended -nullrhi
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

DEST = '/Game/_LocalModularCharacter'
CATALOG = DEST + '/DA_DevelopmentCatalog'
A = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
BODIES = {3: 'M', 4: 'F'}  # body id -> folder (build_modular_studio_assets.py MALE, FEMALE)
# emote id -> the standing animation it plays, by body folder (names after NPC_ in Prepared/Animations/<x>/Idles)
EMOTES = (
    ('Laugh', {'M': 'A_Male_Pose_Vilain', 'F': 'A_Female_Pose_Vilain'}),
    ('Phone', {'M': 'A_Male_Pose_Phone', 'F': 'A_Female_Pose_Phone_Standing'}),
    ('Backpack', {'M': 'A_Male_Pose_Backpack', 'F': 'A_Female_Pose_BackPack'}),
    # The female Pose was a relaxed idle like Relax (the owner, 18/10: "Pose and Relax play the same"): another stance.
    ('Pose', {'M': 'A_Male_Pose_Fashion', 'F': 'A_Female_ThirdPersonIdle'}),
    ('Relax', {'M': 'A_Male_ThirdPersonIdle_Relaxed_alt', 'F': 'A_Idle_relaxed_Female'}),
)
# A pose of the pack is one frame: its montage lasted 0.03 s and the emote "did not play" (the owner, 18/10: Laugh, Phone
# and Backpack). A clip shorter than this is held, slowed down to last HOLD_SECONDS.
SHORT_CLIP_SECONDS = 0.5
HOLD_SECONDS = 3.0
# what an NPC of the body does now and then
GESTURES = {
    'M': ('A_Male_ThirdPersonIdle_Relaxed_alt', 'A_Male_ThirdPersonIdle_Relaxed_with_blink', 'A_Male_ThirdPerson_Idle_Original_Slouched',
          'A_Male_Pose_Phone'),
    'F': ('A_Idle_relaxed_Female', 'A_Female_ThirdPersonIdle', 'A_Female_Idle', 'A_Female_Pose_Phone_Standing'),
}


def log(message):
    unreal.log(f'[PT] {message}')


def idle(folder, name):
    asset = A.load_asset(f'{DEST}/Prepared/Animations/{folder}/Idles/NPC_{name}')
    if asset is not None:
        # An emote plays in place (CLAUDE.md): root motion off, root locked.
        asset.set_editor_property('enable_root_motion', False)
        asset.set_editor_property('force_root_lock', True)
        A.save_loaded_asset(asset, only_if_is_dirty=True)
    return asset


def montage(folder, emote_id, sequence):
    # Named after its source too: a montage still held by the emote set cannot be deleted in an unattended run, so a
    # changed source makes a new montage instead of keeping the old one.
    name = f'AM_{folder}_{emote_id}_{sequence.get_name()}'
    path = f'{DEST}/Prepared/Emotes/{name}'
    if A.does_asset_exist(path):
        A.delete_asset(path)  # made again from the current sequence
    if A.does_asset_exist(path):
        # Still referenced (an emote set holds it, and an unattended run cannot confirm the delete): kept as it is.
        return A.load_asset(path)
    factory = unreal.AnimMontageFactory()
    factory.set_editor_property('source_animation', sequence)
    factory.set_editor_property('target_skeleton', sequence.get_editor_property('skeleton'))
    made = TOOLS.create_asset(name, f'{DEST}/Prepared/Emotes', unreal.AnimMontage, factory)
    if made is None:
        raise RuntimeError(f'could not make {path}')
    A.save_loaded_asset(made, only_if_is_dirty=False)
    return made


def hold(made):
    """A one-frame pose is held for HOLD_SECONDS (a slower rate); a real clip keeps its own speed."""
    length = made.get_play_length() * made.get_editor_property('rate_scale')
    rate = max(length, 1.0 / 30.0) / HOLD_SECONDS if length < SHORT_CLIP_SECONDS else 1.0
    if abs(made.get_editor_property('rate_scale') - rate) > 1e-6:
        made.set_editor_property('rate_scale', rate)
        A.save_loaded_asset(made, only_if_is_dirty=False)
    return made


def emote_set(folder, montages):
    path = f'{DEST}/Prepared/Emotes/DA_PT_Emotes_{folder}'
    data = A.load_asset(path)
    if data is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property('data_asset_class', unreal.PTEmoteSet)
        data = TOOLS.create_asset(f'DA_PT_Emotes_{folder}', f'{DEST}/Prepared/Emotes', unreal.PTEmoteSet, factory)
    entries = []
    for emote_id, made in montages:
        entry = unreal.PTEmoteDefinition()
        entry.set_editor_property('id', emote_id)
        entry.set_editor_property('montage', made)
        entries.append(entry)
    data.set_editor_property('emotes', entries)
    A.save_loaded_asset(data, only_if_is_dirty=False)
    return data


def apply(catalog=None):
    catalog = catalog or A.load_asset(CATALOG)
    if catalog is None:
        raise RuntimeError(f'{CATALOG} not found: run build_modular_studio_assets.py first')
    sets, gestures = {}, {}
    for folder in sorted(set(BODIES.values())):
        made = []
        for emote_id, sources in EMOTES:
            sequence = idle(folder, sources[folder])
            if sequence is None:
                unreal.log_warning(f'[PT] {folder}: no NPC_{sources[folder]} (run retarget_modular_idles.py); emote {emote_id} left out')
                continue
            made.append((emote_id, hold(montage(folder, emote_id, sequence))))
        sets[folder] = emote_set(folder, made)
        gestures[folder] = [g for g in (idle(folder, name) for name in GESTURES[folder]) if g is not None]
        log(f'{folder}: {len(made)} emotes, {len(gestures[folder])} NPC gestures')
    bodies = list(catalog.get_editor_property('bodies'))
    for index, body in enumerate(bodies):
        folder = BODIES.get(body.get_editor_property('body_id'))
        if folder:
            body.set_editor_property('emote_set', sets[folder])
            body.set_editor_property('idle_gestures', gestures[folder])
            bodies[index] = body
    catalog.set_editor_property('bodies', bodies)
    A.save_loaded_asset(catalog, only_if_is_dirty=False)


def main():
    result = 'OK'
    try:
        apply()
    except Exception as failure:
        unreal.log_error(f'[PT] {failure}')
        result = 'FAILED'
    log(f'RESULT: {result}')


if __name__ == '__main__':
    main()
