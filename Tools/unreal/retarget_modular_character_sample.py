"""Import normalized local sample onto isolated pack rigs, then duplicate current trainer animation assets."""
import json
from pathlib import Path
import unreal

ROOT=Path(__file__).resolve().parents[2]
LOCAL=ROOT/'docs/maps/_ThirdParty/ModularStylizedCharacter'
DEST='/Game/_LocalModularCharacter/Prepared'
TOOLS=unreal.AssetToolsHelpers.get_asset_tools()
ASSETS=unreal.EditorAssetLibrary

def make(name, cls, factory):
    path=DEST+'/'+name
    obj=ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset(name,DEST,cls,factory)
    if obj is None: raise ValueError('Cannot create local asset '+name)
    return obj

def imported(name,skeleton=None):
    destination=DEST+'/'+name
    if ASSETS.does_asset_exist(destination): return ASSETS.load_asset(destination)
    options=unreal.FbxImportUI()
    for field,value in [('import_mesh',True),('import_as_skeletal',True),('automated_import_should_detect_type',False),
                        ('import_materials',False),('import_textures',False),('import_animations',False),('create_physics_asset',False)]:
        options.set_editor_property(field,value)
    options.set_editor_property('mesh_type_to_import',unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    options.set_editor_property('original_import_type',unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    if skeleton: options.set_editor_property('skeleton',skeleton)
    data=options.get_editor_property('skeletal_mesh_import_data')
    data.set_editor_property('import_morph_targets',True)
    data.set_editor_property('update_skeleton_reference_pose',False)
    task=unreal.AssetImportTask()
    for field,value in [('filename',str(LOCAL/'Prepared'/(name+'.fbx'))),('destination_path',DEST),('destination_name',name),
                        ('automated',True),('save',True),('replace_existing',False),('options',options)]: task.set_editor_property(field,value)
    TOOLS.import_asset_tasks([task])
    asset=ASSETS.load_asset(destination)
    if not isinstance(asset,unreal.SkeletalMesh): raise ValueError('Prepared import failed '+name)
    return asset

def imported_static(name):
    destination=DEST+'/'+name
    if ASSETS.does_asset_exist(destination): return ASSETS.load_asset(destination)
    options=unreal.FbxImportUI()
    options.set_editor_property('import_mesh',True);options.set_editor_property('import_as_skeletal',False)
    options.set_editor_property('mesh_type_to_import',unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property('original_import_type',unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property('automated_import_should_detect_type',False)
    options.set_editor_property('import_materials',False);options.set_editor_property('import_textures',False)
    task=unreal.AssetImportTask()
    for field,value in [('filename',str(LOCAL/'Prepared'/(name+'.fbx'))),('destination_path',DEST),
                        ('destination_name',name),('automated',True),('save',True),('replace_existing',False),
                        ('options',options)]: task.set_editor_property(field,value)
    TOOLS.import_asset_tasks([task])
    result=ASSETS.load_asset(destination)
    if not isinstance(result,unreal.StaticMesh): raise ValueError('Prepared static import failed '+name)
    return result

HAIR_STYLES=('Buzzcut','Short','Medium','Long','Bangs','Curly','Afro','Short2')
EXTRA_PARTS=('top_003_sweater','top_009_hoodie','top_011_blazer','top_010_shirtandtie','bot_003_shortskirt',
             'bot_004_skinnyjeans','shoes_001_boots')

def rig(name,mesh,target):
    obj=make(name,unreal.IKRigDefinition,unreal.IKRigDefinitionFactory())
    controller=unreal.IKRigController.get_controller(obj)
    if not controller.set_skeletal_mesh(mesh): raise ValueError('IK mesh rejected')
    # Both skeletons are ones the engine knows (the UE5 mannequin and a Character Creator "CC_Base" rig): its own
    # retarget definition has the clavicle, arm, finger and leg chains split the right way. The hand-made chains
    # below (clavicle to hand as one chain) held the arms away from the body; they stay only as a fallback.
    if controller.apply_auto_generated_retarget_definition():
        unreal.log('[PT] IK rig '+name+': engine retarget definition, '+str(len(controller.get_retarget_chains()))+' chains')
        ASSETS.save_loaded_asset(obj)
        return obj
    unreal.log_warning('[PT] IK rig '+name+': no known template, hand-made chains')
    pelvis='CC_Base_Hip' if target else 'pelvis'
    if not controller.set_retarget_root(pelvis): raise ValueError('IK pelvis missing')
    # The pack's rig, with the chain names of the engine's mannequin definition so the two map by name. The clavicle
    # is a chain of its own: as part of the arm chain it held the arms away from the body.
    if target:
        chains={'Spine':('CC_Base_Waist','CC_Base_Spine02'),'Neck':('CC_Base_NeckTwist01','CC_Base_NeckTwist01'),
                'Head':('CC_Base_Head','CC_Base_Head')}
        for side,word in (('L','Left'),('R','Right')):
            chains[word+'Clavicle']=('CC_BaseClavicle_'+side,'CC_BaseClavicle_'+side)
            chains[word+'Arm']=('CC_BaseUpperarm_'+side,'CC_BaseHand_'+side)
            chains[word+'Leg']=('CC_BaseThigh_'+side,'CC_BaseFoot_'+side)
    else:
        chains={'Spine':('spine_01','spine_05'),'Neck':('neck_01','neck_02'),'Head':('head','head')}
        for side,word in (('l','Left'),('r','Right')):
            chains[word+'Clavicle']=('clavicle_'+side,'clavicle_'+side)
            chains[word+'Arm']=('upperarm_'+side,'hand_'+side)
            chains[word+'Leg']=('thigh_'+side,'foot_'+side)
    pose=unreal.AnimPoseExtensions.get_reference_pose(mesh.get_editor_property('skeleton'))
    bones={str(x) for x in unreal.AnimPoseExtensions.get_bone_names(pose)}
    for existing in controller.get_retarget_chains():
        controller.remove_retarget_chain(existing.chain_name)
    for chain,(start,end) in chains.items():
        if start not in bones or end not in bones: raise ValueError('Missing retarget bone '+start+'/'+end)
        controller.add_retarget_chain(chain,start,end,'None')
    ASSETS.save_loaded_asset(obj)
    return obj

def run():
    source=unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple')
    if source is None: raise ValueError('Source trainer mesh absent')
    source_rig=rig('IK_SourceTrainer',source,False)
    source_animation=unreal.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed')
    if source_animation is None: raise ValueError('Source trainer animation absent')
    outputs=[]
    manifest=json.loads((LOCAL/'Prepared/manifest.json').read_text(encoding='utf-8'))
    hair_attachment={(x['gender'],x['sample']):x.get('attachment') for x in manifest if 'Hair_' in x['sample']}
    for gender in ('M','F'):
        body=imported(gender+'_Base')
        skeleton=body.get_editor_property('skeleton')
        parts=[imported(gender+'_'+part,skeleton) for part in
               ('head_001','top_001_shirt','bot_001_pants','top_002_jacket','bot_002_shorts','shoes_002_sneakers')+EXTRA_PARTS]
        if any(part.get_editor_property('skeleton')!=skeleton for part in parts): raise ValueError('Follower skeleton mismatch')
        hairs=[]
        for style in HAIR_STYLES:
            name=gender+'_Hair_'+style
            hairs.append(imported(name,skeleton) if hair_attachment.get((gender,name))=='skinned' else imported_static(name))
        target_rig=rig('IK_'+gender,body,True)
        retarget=make('RTG_Trainer_'+gender,unreal.IKRetargeter,unreal.IKRetargetFactory())
        controller=unreal.IKRetargeterController.get_controller(retarget)
        controller.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE,source_rig)
        controller.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET,target_rig)
        controller.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE,source)
        controller.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET,body)
        controller.remove_all_ops()
        pelvis_index=controller.add_retarget_op('/Script/IKRig.IKRetargetPelvisMotionOp')
        pelvis=controller.get_op_controller(pelvis_index)
        pelvis_settings=pelvis.get_settings()
        # The trainer source walks through the world. These generated clips drive an ACharacter through
        # CharacterMovement, so bake no horizontal pelvis travel into the skeletal animation itself.
        pelvis_settings.set_editor_property('scale_horizontal',0.0)
        pelvis.set_settings(pelvis_settings)
        controller.add_retarget_op('/Script/IKRig.IKRetargetFKChainsOp')
        controller.auto_map_chains(unreal.AutoMapChainType.FUZZY,True)
        # The default retarget pose can't be edited: without a pose of its own the alignment does nothing and the
        # body keeps its T-pose arms under the source's A-pose animation (arms held far from the body).
        aligned=controller.create_retarget_pose('PT_Aligned',unreal.RetargetSourceOrTarget.TARGET)
        if not controller.set_current_retarget_pose(aligned,unreal.RetargetSourceOrTarget.TARGET): raise ValueError('Retarget pose rejected')
        controller.auto_align_all_bones(unreal.RetargetSourceOrTarget.TARGET)
        ASSETS.save_loaded_asset(retarget)
        inputs=unreal.IKRetargetBatchOperationInputs()
        for field,value in [('assets_to_retarget',[ASSETS.find_asset_data(source_animation.get_path_name())]),
                            ('source_mesh',source),('target_mesh',body),('ik_retarget_asset',retarget),
                            ('prefix',gender+'_'),('target_path',DEST+'/Animations/'+gender),
                            ('include_referenced_assets',True),('overwrite_existing_files',False)]:
            inputs.set_editor_property(field,value)
        blueprint_path=DEST+'/Animations/'+gender+'/'+gender+'_ABP_Unarmed'
        if ASSETS.does_asset_exist(blueprint_path):
            # Keep completed local outputs on rerun; never produce uncontrolled suffixed duplicates.
            result=[ASSETS.find_asset_data(path) for path in ASSETS.list_assets(DEST+'/Animations/'+gender)]
        else:
            result=unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
        if not result: raise ValueError('Retarget produced no animation assets')
        root_lock=getattr(unreal.RootMotionRootLock,'REF_POSE',None) or getattr(unreal.RootMotionRootLock,'RefPose')
        for row in result:
            generated=row.get_asset()
            if isinstance(generated,unreal.AnimSequence):
                generated.set_editor_property('enable_root_motion',False)
                generated.set_editor_property('force_root_lock',True)
                generated.set_editor_property('root_motion_root_lock',root_lock)
        outputs.append({'gender':gender,'body':body.get_path_name(),'skeleton':skeleton.get_path_name(),
                        'parts':[part.get_path_name() for part in parts],
                        'hairs':[{'path':part.get_path_name(),'attachment':hair_attachment.get((gender,gender+'_Hair_'+style))}
                                 for style,part in zip(HAIR_STYLES,hairs)],
                        'retarget_outputs':[str(row.package_name) for row in result]})
    # The batch API returns in-memory assets; commandlet exit does not persist them automatically.
    if not ASSETS.save_directory(DEST,only_if_is_dirty=True,recursive=True):
        raise ValueError('Failed to persist local retarget assets')
    (LOCAL/'retarget-result.json').write_text(json.dumps(outputs,indent=2),encoding='utf-8')
    unreal.log('[PT] RESULT OK retarget assets generated in place; movement/gameplay still needs validation')

run()
