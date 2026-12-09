"""Local only: standing animations for the NPCs, retargeted from the older character pack onto the modular bodies.

The modular bodies have one idle (the mannequin's, retarget_modular_character_sample.py). The older pack on this machine
(/Game/Action_Male_and_Female, bought, never committed) has relaxed idles and standing poses: this script retargets
them onto the male and the female modular body, into /Game/_LocalModularCharacter/Prepared/Animations/<M or F>/Idles,
named NPC_<source name>. build_modular_studio_assets.py then gives one to each NPC look.

Needs retarget_modular_character_sample.py run first (it makes IK_M and IK_F). Idempotent: what exists is kept.
Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/retarget_modular_idles.py" -unattended -nullrhi
"""
import unreal

PACK = '/Game/Action_Male_and_Female'
DEST = '/Game/_LocalModularCharacter/Prepared'
ASSETS = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()

# body -> (the source body mesh of the older pack, the animations wanted, by asset name)
SOURCES = {
    'M': (PACK + '/Meshes/Bodies/Male/SK_Male_Body_Headless',
          ('A_Male_ThirdPersonIdle_Relaxed_alt', 'A_Male_ThirdPersonIdle_Relaxed_with_blink',
           'A_Male_ThirdPersonIdle_Relaxed_with_blink_Fists', 'A_Male_ThirdPerson_Idle_Original_Slouched',
           'A_Male_Pose_Phone', 'A_Male_Pose_Fashion', 'A_Male_Pose_Vilain', 'A_Male_Pose_Backpack')),
    'F': (PACK + '/Meshes/Bodies/Tall_Female/SK_Female_Body_Headless',
          ('A_Female_Idle', 'A_Idle_relaxed_Female', 'A_Female_ThirdPersonIdle',
           'A_Female_ThirdPersonIdle_Relaxed_with_blink_Fists', 'A_Female_Pose_Phone_Standing', 'A_Female_Pose_Vilain',
           'A_Female_Pose_BackPack')),
}


def make(name, cls, factory):
    path = DEST + '/' + name
    obj = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset(name, DEST, cls, factory)
    if obj is None:
        raise ValueError('Could not create ' + path)
    return obj


def find_animations(names):
    wanted = set(names)
    found = {}
    for path in ASSETS.list_assets(PACK + '/Animations', recursive=True):
        short = path.split('/')[-1].split('.')[0]
        if short in wanted:
            found[short] = path.split('.')[0]
    return found


def run():
    made = 0
    for gender, (source_path, names) in SOURCES.items():
        source = unreal.load_asset(source_path)
        body = unreal.load_asset(DEST + '/' + gender + '_Base')
        target_rig = unreal.load_asset(DEST + '/IK_' + gender)
        if source is None:
            unreal.log_warning('[PT] The older character pack is not on this machine: no NPC idles for ' + gender)
            continue
        if body is None or target_rig is None:
            raise ValueError('Run retarget_modular_character_sample.py first (no body or IK rig for ' + gender + ')')

        source_rig = make('IK_IdleSource_' + gender, unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
        rig_controller = unreal.IKRigController.get_controller(source_rig)
        if not rig_controller.set_skeletal_mesh(source):
            raise ValueError('IK mesh rejected ' + source_path)
        # The older pack's bodies are on a mannequin skeleton the engine knows: its own definition gives the chains
        # the names the modular rig's hand-made chains use.
        if not rig_controller.apply_auto_generated_retarget_definition():
            raise ValueError('The engine has no retarget definition for ' + source_path)
        ASSETS.save_loaded_asset(source_rig)

        retarget = make('RTG_Idles_' + gender, unreal.IKRetargeter, unreal.IKRetargetFactory())
        controller = unreal.IKRetargeterController.get_controller(retarget)
        controller.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE, source_rig)
        controller.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET, target_rig)
        controller.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE, source)
        controller.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET, body)
        controller.remove_all_ops()
        pelvis = controller.get_op_controller(controller.add_retarget_op('/Script/IKRig.IKRetargetPelvisMotionOp'))
        settings = pelvis.get_settings()
        settings.set_editor_property('scale_horizontal', 0.0)  # a standing figure never travels
        pelvis.set_settings(settings)
        controller.add_retarget_op('/Script/IKRig.IKRetargetFKChainsOp')
        controller.auto_map_chains(unreal.AutoMapChainType.FUZZY, True)
        # The default retarget pose can't be edited (see retarget_modular_character_sample.py).
        aligned = controller.create_retarget_pose('PT_Aligned', unreal.RetargetSourceOrTarget.TARGET)
        if not controller.set_current_retarget_pose(aligned, unreal.RetargetSourceOrTarget.TARGET):
            raise ValueError('Retarget pose rejected')
        controller.auto_align_all_bones(unreal.RetargetSourceOrTarget.TARGET)
        ASSETS.save_loaded_asset(retarget)

        folder = DEST + '/Animations/' + gender + '/Idles'
        found = find_animations(names)
        missing = [name for name in names if name not in found]
        if missing:
            unreal.log_warning('[PT] Not in the pack: ' + ', '.join(missing))
        todo = [found[name] for name in names if name in found and not ASSETS.does_asset_exist(folder + '/NPC_' + name)]
        if todo:
            inputs = unreal.IKRetargetBatchOperationInputs()
            for field, value in [('assets_to_retarget', [ASSETS.find_asset_data(path) for path in todo]),
                                 ('source_mesh', source), ('target_mesh', body), ('ik_retarget_asset', retarget),
                                 ('prefix', 'NPC_'), ('target_path', folder),
                                 ('include_referenced_assets', False), ('overwrite_existing_files', False)]:
                inputs.set_editor_property(field, value)
            result = unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
            lock = getattr(unreal.RootMotionRootLock, 'REF_POSE', None) or getattr(unreal.RootMotionRootLock, 'RefPose')
            for row in result:
                generated = row.get_asset()
                if isinstance(generated, unreal.AnimSequence):
                    generated.set_editor_property('enable_root_motion', False)
                    generated.set_editor_property('force_root_lock', True)
                    generated.set_editor_property('root_motion_root_lock', lock)
                    made += 1
        have = [path.split('/')[-1].split('.')[0] for path in ASSETS.list_assets(folder, recursive=False)] if ASSETS.does_directory_exist(folder) else []
        unreal.log('[PT] NPC idles for ' + gender + ': ' + ', '.join(sorted(have)))
    if not ASSETS.save_directory(DEST, only_if_is_dirty=True, recursive=True):
        raise ValueError('Failed to persist the local idles')
    unreal.log('[PT] RESULT OK ' + str(made) + ' new NPC idle animations')


run()
