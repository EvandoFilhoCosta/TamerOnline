"""Build the complete local-only modular character catalog and its authored-texture materials."""
from pathlib import Path
import unreal

ROOT=Path(__file__).resolve().parents[2]
LOCAL=ROOT/'docs/maps/_ThirdParty/ModularStylizedCharacter'
PACK=LOCAL/'Assets/Rukha93/ModularAnimeCharacter/Assets'
TEXTURES=PACK/'Textures'
PREPARED=LOCAL/'Prepared'
DEST='/Game/_LocalModularCharacter'
A=unreal.EditorAssetLibrary
T=unreal.AssetToolsHelpers.get_asset_tools()
M=unreal.MaterialEditingLibrary

def asset(name,cls,factory):
    path=DEST+'/'+name
    result=A.load_asset(path) if A.does_asset_exist(path) else T.create_asset(name,DEST,cls,factory)
    if result is None: raise ValueError('Cannot create '+path)
    return result

def data(name,clsname):
    cls=unreal.load_class(None,'/Script/PTGameplay.'+clsname)
    if cls is None: raise RuntimeError('Compile the project before this script: '+clsname)
    factory=unreal.DataAssetFactory();factory.set_editor_property('data_asset_class',cls)
    return asset(name,cls,factory)

def texture(path,name,normal=False,mask=False):
    if not path.is_file(): raise ValueError('Missing texture '+str(path))
    task=unreal.AssetImportTask()
    for key,val in dict(filename=str(path),destination_path=DEST,destination_name=name,automated=True,
                        save=True,replace_existing=True).items(): task.set_editor_property(key,val)
    T.import_asset_tasks([task])
    result=A.load_asset(DEST+'/'+name)
    if result is None: raise ValueError('Texture import failed '+str(path))
    result.set_editor_property('virtual_texture_streaming',False)
    result.set_editor_property('srgb',not (normal or mask))
    if normal:
        result.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_NORMALMAP)
        result.set_editor_property('flip_green_channel',True)
    elif mask:
        result.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_MASKS)
    A.save_loaded_asset(result)
    return result

# What a pack "RGB map" means, by kind (they are region masks with baked shading, never a base colour):
#  shade: R is the lit region; the tint is darkened where R falls (skin, face, hair);
#  eye:   R the white of the eye, G the iris (the tint), B the pupil and the dark ring;
#  mouth: R the inside, G the teeth, B the tongue.
MASK_CODE={
 'shade':'return Tint*lerp(0.55,1.0,saturate(Mask.r));',
 'eye':'float3 c=lerp(float3(0.92,0.92,0.9),Tint,saturate(Mask.g));return c*(1.0-0.8*saturate(Mask.b));',
 'mouth':'return saturate(Mask.r*float3(0.3,0.06,0.07)+Mask.g*float3(0.9,0.9,0.85)+Mask.b*float3(0.75,0.28,0.32));'}

def textured(name,base_path=None,normal_path=None,tint_index=None,default=(1,1,1),two_sided=False,kind='shade'):
    """The requested CPD colour shaped by the pack's region mask (MASK_CODE), with the pack normal map."""
    result=asset(name,unreal.Material,unreal.MaterialFactoryNew())
    M.delete_all_material_expressions(result)
    result.set_editor_property('used_with_skeletal_mesh',True);result.set_editor_property('two_sided',two_sided)
    tint=M.create_material_expression(result,unreal.MaterialExpressionVectorParameter,-420,60)
    tint.set_editor_property('parameter_name','Tint');tint.set_editor_property('default_value',unreal.LinearColor(*default,1))
    if tint_index is not None:
        tint.set_editor_property('use_custom_primitive_data',True);tint.set_editor_property('primitive_data_index',tint_index)
    colour=tint
    if base_path:
        sample=M.create_material_expression(result,unreal.MaterialExpressionTextureSampleParameter2D,-650,-80)
        sample.set_editor_property('parameter_name','BaseTex');sample.set_editor_property('texture',texture(base_path,'T_'+name+'_Base',mask=True))
        sample.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        shape=M.create_material_expression(result,unreal.MaterialExpressionCustom,-180,0)
        shape.set_editor_property('code',MASK_CODE[kind]);shape.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        inputs=[]
        for input_name in ('Mask','Tint'):
            entry=unreal.CustomInput();entry.set_editor_property('input_name',input_name);inputs.append(entry)
        shape.set_editor_property('inputs',inputs)
        M.connect_material_expressions(sample,'RGB',shape,'Mask');M.connect_material_expressions(tint,'RGB',shape,'Tint')
        colour=shape
    M.connect_material_property(colour,'',unreal.MaterialProperty.MP_BASE_COLOR)
    if normal_path:
        sample=M.create_material_expression(result,unreal.MaterialExpressionTextureSampleParameter2D,-400,260)
        sample.set_editor_property('parameter_name','NormalTex');sample.set_editor_property('texture',texture(normal_path,'T_'+name+'_Normal',normal=True))
        sample.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        M.connect_material_property(sample,'RGB',unreal.MaterialProperty.MP_NORMAL)
    rough=M.create_material_expression(result,unreal.MaterialExpressionConstant,-100,420);rough.set_editor_property('r',.68)
    M.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
    M.recompile_material(result);A.save_loaded_asset(result);return result

def outfit_material(name,mask_name,normal_path):
    master=A.load_asset('/Game/TamerOnline/Characters/Trainer/Materials/M_PT_Outfit')
    if master is None: raise ValueError('Project outfit master is required')
    mat=asset(name,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
    M.set_material_instance_parent(mat,master)
    M.set_material_instance_texture_parameter_value(mat,'DyeMask',texture(PREPARED/('DyeMask_'+mask_name+'.tga'),'T_'+name+'_DyeMask',mask=True))
    M.set_material_instance_texture_parameter_value(mat,'NormalTex',texture(normal_path,'T_'+name+'_Normal',normal=True))
    M.set_material_instance_scalar_parameter_value(mat,'SkinAmount',0);A.save_loaded_asset(mat);return mat

# Exact Unity .mat _RGB_Map/_BumpMap GUID targets, resolved through unity-reference-audit.json.
skin={
 'M':textured('M_StudioSkin_M',PREPARED/'Body_M_RGB.png',PREPARED/'Body_M_Normal.png',16,(.65,.4,.3)),
 'F':textured('M_StudioSkin_F',PREPARED/'Body_F_RGB.png',PREPARED/'Body_F_Normal.png',16,(.65,.4,.3))}
face={
 'M':textured('M_StudioFace_M',PREPARED/'Face_M_RGB.png',PREPARED/'Face_M_Normal.png',16,(.65,.4,.3)),
 'F':textured('M_StudioFace_F',PREPARED/'Face_F_RGB.png',PREPARED/'Face_F_Normal.png',16,(.65,.4,.3))}
eyes=textured('M_StudioEyes',PREPARED/'Eye_RGB.png',None,24,(.1,.3,.4),kind='eye')
brows=textured('M_StudioBrows',None,PREPARED/'Brows_Normal.png',20,(.1,.06,.03),True)
lashes=textured('M_StudioLashes',None,None,None,(.012,.008,.006),True)
highlight=textured('M_StudioEyeHighlight',None,None,None,(1,1,1),True)
mouth=textured('M_StudioMouth',PREPARED/'Mouth_RGB.png',PREPARED/'Mouth_Normal.png',None,(1,1,1),True,kind='mouth')
hair_materials={
 'Buzzcut':textured('M_StudioHair_Buzzcut',TEXTURES/'hair/hair_buzzcut_RGBMap.png',TEXTURES/'hair/hair_buzzcut_Normal.png',20,(.1,.06,.03),True),
 'Short':textured('M_StudioHair_Short',TEXTURES/'hair/hair_short.001_RGBMap.png',TEXTURES/'hair/hair_short.001_Normal.png',20,(.1,.06,.03),True),
 'Medium':textured('M_StudioHair_Medium',TEXTURES/'hair/hair_medium.001_RGBMap.png',TEXTURES/'hair/hair_medium.001_Normal.png',20,(.1,.06,.03),True)}
for style,stem in (('Long','hair_long.001'),('Curly','hair_curly.001'),('Afro','hair_afro.01'),('Short2','hair_short.02')):
    hair_materials[style]=textured('M_StudioHair_'+style,TEXTURES/('hair/'+stem+'_RGBMap.png'),TEXTURES/('hair/'+stem+'_Normal.png'),20,(.1,.06,.03),True)
# Part ids, stable forever: the first three of each body were given on 2026-10-12, the rest are appended.
# Ids 11 and 16 were the "bangs" style: it is only a fringe (made to go under a hat) and leaves the scalp bare, so it
# is not offered; the ids stay retired.
HAIR_IDS={'M':{'Buzzcut':4,'Short':5,'Medium':6,'Long':10,'Curly':12,'Afro':13,'Short2':14},
          'F':{'Buzzcut':7,'Short':8,'Medium':9,'Long':15,'Curly':17,'Afro':18,'Short2':19}}
DEFAULT_HAIR={'M':'Short','F':'Long'}

outfit_specs={
 6:('DA_StudioShirt','Camisa','shirt','tops/mat_top.001_shirt_Normal.png',2,1,('torso','torso.001','shoulders')),
 7:('DA_StudioPants','Calca','pants','bot/mat_bot.001_pants_Normal.png',3,2,('hips','legs_upper','legs_knee')),
 8:('DA_StudioSneakers','Tenis','sneakers','shoes/mat_shoes.002_sneakers_Normal.png',4,3,('feet',)),
 9:('DA_StudioJacket','Jaqueta','jacket','tops/mat_top.002_jacket_Normal.png',2,1,('torso','torso.001','shoulders','arms_lower','arms_upper')),
 10:('DA_StudioShorts','Shorts','shorts','bot/mat_bot.002_shorts_Normal.png',3,2,('hips',)),
 # What each piece hides is the pack's own list (Samples/Customization/Assets/*/Top.NN.asset, bodyParts).
 11:('DA_StudioSweater','Sueter','sweater','tops/mat_top.003_Normal.png',2,1,('torso','torso.001','shoulders','arms_lower','arms_upper')),
 12:('DA_StudioHoodie','Moletom','hoodie','tops/mat_top.009_hoodie_Normal.png',2,1,('torso','torso.001','shoulders','arms_lower','arms_upper')),
 13:('DA_StudioBlazer','Blazer','blazer','tops/mat_top.011_blazer_Normal.png',2,1,('torso','torso.001','shoulders','arms_lower','arms_upper')),
 14:('DA_StudioShirtTie','Camisa e gravata','shirttie','tops/mat_top.010_shirt+tie_Normal.png',2,1,('torso','torso.001','shoulders','arms_lower','arms_upper')),
 15:('DA_StudioSkirt','Saia','skirt','bot/mat_bot.003_shortskirt_Normal.png',3,2,('hips',)),
 16:('DA_StudioSkinny','Jeans justo','skinny','bot/mat_bot.004_skinny_Normal.png',3,2,('hips','legs_upper','legs_lower')),
 17:('DA_StudioBoots','Botas','boots','shoes/mat_boots_Normal.png',4,3,('feet',)),
 # 2026-10-14: the rest of the pack (Tools/blender/prepare_modular_wardrobe.py). A tuple of slots is a piece that fills
 # several (an outfit: top and bottom). Hats fill the Hat slot, glasses the Accessory slot; both ride the head bone.
 18:('DA_StudioTee','Camiseta','top004','tops/mat_top.004_Normal.png',2,1,('torso','torso.001','shoulders','arms_upper')),
 19:('DA_StudioVest','Camisa e colete','vest','tops/mat_top.005_Normal.png',2,1,('torso','torso.001','shoulders','arms_upper')),
 20:('DA_StudioOpenShirt','Camisa aberta','openshirt','tops/mat_top.006_Normal.png',2,1,('torso','torso.001','shoulders')),
 21:('DA_StudioLongSleeve','Manga longa','longsleeve','tops/mat_top.008_longsleevedshirt_Normal.png',2,1,('torso','torso.001','shoulders','arms_lower','arms_upper')),
 22:('DA_StudioBigShorts','Bermuda','bigshorts','bot/mat_bot.005_shorts_Normal.png',3,2,('hips',)),
 23:('DA_StudioFlipFlops','Chinelo','flipflop','shoes/mat_shoes.003_flipflop_Normal.png',4,3,()),
 24:('DA_StudioSandals','Sandália','sandals','shoes/mat_shoes.004_sandals_Normal.png',4,3,()),
 25:('DA_StudioHighBoots','Botas altas','highboots','shoes/mat_shoes.005_boots_Normal.png',4,3,('feet',)),
 26:('DA_StudioLowSneakers','Tenis baixo','lowsneaker','shoes/mat_shoes.006_lowsneaker_Normal.png',4,3,('feet',)),
 27:('DA_StudioChelsea','Botina','chelsea','shoes/mat_shoes.007_chelsea_Normal.png',4,3,('feet',)),
 28:('DA_StudioOveralls','Macacão','overalls','outfits/mat_overalls_Normal.png',(2,3),1,('hips','legs_upper','legs_knee','torso','torso.001','shoulders')),
 29:('DA_StudioOutfit2','Conjunto 2','outfit2','outfits/mat_outfit.002_Normal.png',(2,3),1,('hips','torso','torso.001','shoulders')),
 30:('DA_StudioOutfit3','Conjunto 3','outfit3','outfits/mat_outfit.003_Normal.png',(2,3),1,('hips','torso','torso.001','shoulders')),
 31:('DA_StudioOutfit4','Conjunto 4','outfit4','outfits/mat_outfit.004_Normal.png',(2,3,4),1,('hips','torso','torso.001','shoulders','arms_lower','arms_upper','legs_upper','legs_knee','legs_lower','feet')),
 32:('DA_StudioCap','Boné','cap','accessories/mat_hat.01_baseballcap_Normal.png',1,0,()),
 33:('DA_StudioBeanie','Gorro','beanie','accessories/mat_hat.02_beanie_Normal.png',1,0,()),
 34:('DA_StudioHelmet','Capacete','helmet','accessories/mat_hat.03_racerhelmet_Normal.png',1,0,()),
 35:('DA_StudioGlassesSquare','Óculos quadrados','glassessquare','accessories/mat_glasses_02_square_Normal.png',5,0,()),
 36:('DA_StudioGlassesRound','Óculos redondos','glassesround','accessories/mat_glasses_02_round_Normal.png',5,0,())}
outfit_mesh_suffix={6:'top_001_shirt',7:'bot_001_pants',8:'shoes_002_sneakers',9:'top_002_jacket',10:'bot_002_shorts',
                    11:'top_003_sweater',12:'top_009_hoodie',13:'top_011_blazer',14:'top_010_shirtandtie',
                    15:'bot_003_shortskirt',16:'bot_004_skinnyjeans',17:'shoes_001_boots',
                    18:'top_004_shirt',19:'top_005_shirtvest',20:'top_006_openshirt',21:'top_008_longsleeved',
                    22:'bot_005_bigshorts',23:'shoes_003_flipflop',24:'shoes_004_sandals',25:'shoes_005_highboots',
                    26:'shoes_006_lowsneakers',27:'shoes_007_chelsea',28:'outfit_001_overalls',29:'outfit_002',
                    30:'outfit_003',31:'outfit_004',32:'Acc_Cap',33:'Acc_Beanie',34:'Acc_Helmet',
                    35:'Acc_GlassesSquare',36:'Acc_GlassesRound'}

def prepared_piece(name,skeleton):
    """A prepared piece on the body's skeleton, imported the first time (as retarget_modular_character_sample.py does)."""
    path=DEST+'/Prepared/'+name
    if A.does_asset_exist(path): return A.load_asset(path)
    options=unreal.FbxImportUI()
    for field,value in [('import_mesh',True),('import_as_skeletal',True),('automated_import_should_detect_type',False),
                        ('import_materials',False),('import_textures',False),('import_animations',False),('create_physics_asset',False)]:
        options.set_editor_property(field,value)
    options.set_editor_property('mesh_type_to_import',unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    options.set_editor_property('original_import_type',unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    options.set_editor_property('skeleton',skeleton)
    options.get_editor_property('skeletal_mesh_import_data').set_editor_property('update_skeleton_reference_pose',False)
    task=unreal.AssetImportTask()
    for field,value in [('filename',str(PREPARED/(name+'.fbx'))),('destination_path',DEST+'/Prepared'),('destination_name',name),
                        ('automated',True),('save',True),('replace_existing',False),('options',options)]: task.set_editor_property(field,value)
    T.import_asset_tasks([task])
    result=A.load_asset(path)
    if not isinstance(result,unreal.SkeletalMesh): return None
    return result
outfit_objects={}
for oid,(asset_name,display,mask_name,normal,slot,region,hidden) in outfit_specs.items():
    obj=data(asset_name,'PTOutfitDefinition')
    obj.set_editor_property('outfit_id',oid);obj.set_editor_property('display_name',display)
    obj.set_editor_property('slots',sum(1<<x for x in slot) if isinstance(slot,tuple) else 1<<slot);obj.set_editor_property('starter',True)
    # What is worn on the head or the face hides nothing of the body (its colour is still the head's region).
    obj.set_editor_property('hides_body_regions',0 if slot in (1,5) else 1<<region);obj.set_editor_property('dye_regions',1<<region)
    obj.set_editor_property('hides_material_slots',[g+'_body_'+part for g in ('M','F') for part in hidden])
    obj.set_editor_property('material',outfit_material('MI_Studio'+asset_name.removeprefix('DA_Studio'),mask_name,TEXTURES/normal))
    outfit_objects[oid]=obj

original=A.load_asset('/Game/TamerOnline/Data/Appearance/DA_PT_AppearanceCatalog')
originalparts=A.load_asset('/Game/TamerOnline/Data/Appearance/DA_PT_BodyParts')
if original is None or originalparts is None: raise ValueError('Project fallback catalogs are required')
catalog=data('DA_DevelopmentCatalog','PTAppearanceCatalog');parts=data('DA_DevelopmentParts','PTBodyPartCatalog')
for field in ('dye_palette','skin_palette','default_dye','default_skin_tone','looks'):
    catalog.set_editor_property(field,original.get_editor_property(field))
catalog.set_editor_property('default_body_id',3)
for field in ('hair_palette','eye_palette'): parts.set_editor_property(field,originalparts.get_editor_property(field))
bodyrows=list(original.get_editor_property('bodies'));partrows=[row for row in originalparts.get_editor_property('parts')
          # the project's test hair (a cone made for any body) is not a hair of the pack's bodies
          if not (row.get_editor_property('type')==unreal.PTBodyPart.HAIR and row.get_editor_property('body_id')==0)]
outfits=list(original.get_editor_property('outfits'))+[outfit_objects[x] for x in sorted(outfit_objects)]
clothrows={x:[] for x in outfit_objects}

for gender,bodyid,headid in (('M',3,2),('F',4,3)):
    body=A.load_asset(DEST+'/Prepared/'+gender+'_Base');head=A.load_asset(DEST+'/Prepared/'+gender+'_head_001')
    if body is None or head is None: raise ValueError('Prepared body/head absent for '+gender)
    for mesh,is_head in ((body,False),(head,True)):
        slots=list(mesh.get_editor_property('materials'))
        for slot in slots:
            lower=str(slot.material_slot_name).lower();material=skin[gender]
            if is_head:
                material=face[gender]
                if 'eyebrow' in lower: material=brows
                elif 'eyelash' in lower: material=lashes
                elif 'highlight' in lower: material=highlight
                elif lower=='mat_eye' or lower.endswith('_eye'): material=eyes
                elif 'mouth' in lower: material=mouth
            slot.set_editor_property('material_interface',material)
        mesh.set_editor_property('materials',slots);A.save_loaded_asset(mesh)
    entry=unreal.PTBodyEntry();entry.set_editor_property('body_id',bodyid)
    entry.set_editor_property('display_name','Masculino' if gender=='M' else 'Feminino')
    entry.set_editor_property('mesh',body);entry.set_editor_property('skin_material',skin[gender])
    entry.set_editor_property('default_parts',[headid,HAIR_IDS[gender][DEFAULT_HAIR[gender]],0,0,0])
    cls=unreal.load_class(None,DEST+'/Prepared/Animations/'+gender+'/'+gender+'_ABP_Unarmed.'+gender+'_ABP_Unarmed_C')
    if cls is None: raise ValueError('Persistent retarget animation blueprint absent for '+gender)
    idle=A.load_asset(DEST+'/Prepared/Animations/'+gender+'/'+gender+'_MM_Idle')
    if idle is None: raise ValueError('Retargeted idle absent for '+gender)
    entry.set_editor_property('idle_animation',idle)
    entry.set_editor_property('anim_class',cls);entry.set_editor_property('starter_outfits',[outfit_objects[6],outfit_objects[7],outfit_objects[8]])
    bodyrows.append(entry)
    row=unreal.PTBodyPartEntry();row.set_editor_property('type',unreal.PTBodyPart.HEAD)
    row.set_editor_property('part_id',headid);row.set_editor_property('body_id',bodyid)
    row.set_editor_property('name_key','StudioHead'+gender);row.set_editor_property('mesh',head);partrows.append(row)
    for style,hairid in HAIR_IDS[gender].items():
        hairmesh=A.load_asset(DEST+'/Prepared/'+gender+'_Hair_'+style)
        if hairmesh is None: raise ValueError('Prepared rigid hair absent '+gender+' '+style)
        skinned=isinstance(hairmesh,unreal.SkeletalMesh)
        slots=list(hairmesh.get_editor_property('materials' if skinned else 'static_materials'))
        for slot in slots: slot.set_editor_property('material_interface',hair_materials[style])
        hairmesh.set_editor_property('materials' if skinned else 'static_materials',slots);A.save_loaded_asset(hairmesh)
        row=unreal.PTBodyPartEntry();row.set_editor_property('type',unreal.PTBodyPart.HAIR)
        row.set_editor_property('part_id',hairid);row.set_editor_property('body_id',bodyid)
        row.set_editor_property('name_key','StudioHair'+style+gender)
        if skinned: row.set_editor_property('mesh',hairmesh)
        else:
            row.set_editor_property('rigid_mesh',hairmesh);row.set_editor_property('bone','CC_Base_Head')
            row.set_editor_property('offset',unreal.Transform())
        # Under a hat the short buzzcut is drawn instead (the owner, 18/10: curly hair went through the cap).
        if style!='Buzzcut': row.set_editor_property('under_hat_part',HAIR_IDS[gender]['Buzzcut'])
        row.set_editor_property('material',hair_materials[style]);partrows.append(row)
    for oid,suffix in outfit_mesh_suffix.items():
        mesh=prepared_piece(gender+'_'+suffix,body.get_editor_property('skeleton'))
        if mesh is None:
            if oid<=17: raise ValueError('Prepared outfit absent '+gender+' '+suffix)
            unreal.log_warning('[PT] '+gender+' '+suffix+': not prepared (run Tools/blender/prepare_modular_wardrobe.py); left out')
            continue
        slots=list(mesh.get_editor_property('materials'))
        for slot in slots: slot.set_editor_property('material_interface',outfit_objects[oid].get_editor_property('material'))
        mesh.set_editor_property('materials',slots);A.save_loaded_asset(mesh)
        bodymesh=unreal.PTBodyMesh();bodymesh.set_editor_property('body_id',bodyid);bodymesh.set_editor_property('mesh',mesh)
        clothrows[oid].append(bodymesh)

for oid,obj in outfit_objects.items(): obj.set_editor_property('meshes',clothrows[oid])
catalog.set_editor_property('bodies',bodyrows);catalog.set_editor_property('outfits',outfits);parts.set_editor_property('parts',partrows)

# The creation screen (ui.md 1.4) offers only the pack's bodies, and three sets of starter clothes. A set's colours
# are the palette entries nearest to the canvas's (sRGB bytes); region order is Head, Body, Legs, Feet.
def nearest_dye(rgb):
    target=[(c/255.0)**2.2 for c in rgb]
    palette=list(catalog.get_editor_property('dye_palette'))
    return min(range(len(palette)),key=lambda i:(palette[i].r-target[0])**2+(palette[i].g-target[1])**2+(palette[i].b-target[2])**2)

default_dye=list(catalog.get_editor_property('default_dye'))
presets=[]
# The sets with a hat or glasses offer those in creation too (a slot no set fills offers nothing; one some sets leave
# empty also offers "none"). Head is the hat's colour (None: the default).
for key,ids,head,body,legs,feet in (('Explorer',(6,7,8),None,(47,127,214),(42,53,87),(255,77,109)),
                               ('Woodsman',(9,7,17),None,(63,154,73),(107,74,42),(58,36,24)),
                               ('Urban',(12,10,8),None,(138,90,214),(34,40,58),(241,243,248)),
                               ('Casual',(11,15,17),None,(255,150,180),(42,53,87),(120,80,50)),
                               ('Student',(14,16,8),None,(236,236,230),(40,60,120),(241,243,248)),
                               ('Sporty',(32,18,22,26),(214,50,50),(236,236,230),(40,60,120),(241,243,248)),
                               ('Scholar',(35,19,7,27),(40,40,44),(120,80,50),(42,53,87),(107,74,42)),
                               ('Beach',(36,20,22,24),(40,40,44),(255,150,80),(47,127,214),(120,80,50)),
                               ('Winter',(33,21,16,25),(63,154,73),(190,50,50),(34,40,58),(58,36,24)),
                               ('Worker',(28,17),None,(47,90,170),(47,90,170),(107,74,42))):
    preset=unreal.PTStarterPreset()
    preset.set_editor_property('name_key',key)
    preset.set_editor_property('outfits',[outfit_objects[i] for i in ids])
    preset.set_editor_property('dye',[nearest_dye(head) if head else default_dye[0],nearest_dye(body),nearest_dye(legs),nearest_dye(feet)])
    presets.append(preset)
catalog.set_editor_property('starter_presets',presets)
catalog.set_editor_property('creation_bodies',[3,4])

# The people of the first town (dialogo.md): one look per NPC, keyed by the NPC's DialogueId. Only what is drawn;
# what each NPC does stays in the map and in dialogues.csv. Hair colours are indices of the hair palette
# (0 dark, 1 brown, 2 blond, 3 red, 4 gray, 5 blue); clothes colours are the nearest dye to an sRGB colour.
MALE,FEMALE=3,4
# 2026-10-13: every NPC uses its body's own idle for now. The stances retargeted from the older pack come out
# with the arms held away from the body (the owner saw them as a cross pose): they need a proper retarget first.
# The last column is how the NPC stands: an animation of Prepared/Animations/<body>/Idles (retarget_modular_idles.py),
# or None for the body's own idle. A missing animation falls back to the body's idle too.
npc_specs=(
 # key,        body,  skin, hair,     hair colour, outfits,     body,          legs,          feet,          stance
 # The professor: a woman with long dark hair, a white blazer over dark trousers; stands relaxed.
 ('Professor', FEMALE, 2,    'Long',   0,          (13,16,17),  (236,236,230), (40,44,60),    (40,40,44),    None),
 # The rival: a boy of the player's age, red hair, hoodie and shorts; arms crossed.
 ('Rival',     MALE,   3,    'Short2', 3,          (12,10,8),   (190,50,50),   (40,44,60),    (241,243,248), None),
 # Who heals: a woman, all in white.
 ('Healer',    FEMALE, 1,    'Medium', 2,          (11,15,8),   (245,245,245), (245,245,245), (245,245,245), None),
 # The shopkeeper: a man with curly hair, shirt and tie; a relaxed stance.
 ('Mart',      MALE,   5,    'Curly',  0,          (14,7,8),    (63,154,73),   (60,60,70),    (40,40,44),    None),
 # The mother: curly brown hair, sweater and skirt; looking at her phone.
 ('Mom',       FEMALE, 2,    'Curly',  1,          (11,15,17),  (214,120,60),  (70,90,140),   (120,80,50),   None),
 # The guard: a big jacket, boots, short hair; slouched on duty.
 ('Guard',     MALE,   6,    'Buzzcut',0,          (9,7,17),    (40,60,120),   (30,34,50),    (20,20,24),    None),
 # The depot: a woman with an afro, hoodie and jeans.
 ('Depot',     FEMALE, 4,    'Afro',   0,          (12,16,8),   (230,190,60),  (60,60,70),    (241,243,248), None))
looks=[]
for key,body,skin_tone,hair_style,hair_colour,ids,body_rgb,legs_rgb,feet_rgb,stance in npc_specs:
    hair_part=HAIR_IDS['M' if body==MALE else 'F'][hair_style]
    look=unreal.PTNpcLook()
    for field,value in (('key',key),('body_id',body),('skin_tone',skin_tone),('hair_part',hair_part),
                        ('hair_color',hair_colour),('eye_color',0),('outfits',[outfit_objects[i] for i in ids]),
                        ('dye',[default_dye[0],nearest_dye(body_rgb),nearest_dye(legs_rgb),nearest_dye(feet_rgb)])):
        look.set_editor_property(field,value)
    stance_path=DEST+'/Prepared/Animations/'+('M' if body==MALE else 'F')+'/Idles/'+stance if stance else None
    if stance_path and A.does_asset_exist(stance_path): look.set_editor_property('idle',A.load_asset(stance_path))
    elif stance: unreal.log_warning('[PT] NPC '+key+': no stance '+stance+' (run retarget_modular_idles.py); the body idle is used')
    looks.append(look)
catalog.set_editor_property('npc_looks',looks)
# The bodies' emotes and NPC gestures (local_trainer_emotes.py): written again, since the bodies were made again above.
import sys
sys.path.insert(0,unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())+'Tools/unreal')
import local_trainer_emotes
local_trainer_emotes.apply(catalog)
if not A.save_directory(DEST,only_if_is_dirty=True,recursive=True): raise ValueError('Local assets did not persist')
unreal.log('[PT] Local complete catalog: default body3; heads2/3; hairs4-19 (11 and 16 retired); outfits6-36; '+str(len(looks))+' NPC looks.')
