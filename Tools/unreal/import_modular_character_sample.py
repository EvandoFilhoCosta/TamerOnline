"""Import a small, isolated local-only Unity FBX sample. No current skeleton/registry is changed."""
from pathlib import Path
import json
import unreal

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / 'docs/maps/_ThirdParty/ModularStylizedCharacter/Assets/Rukha93/ModularAnimeCharacter/Assets/Meshes'
DEST = '/Game/_LocalModularCharacter/Sample'
SAMPLES = ('F_body', 'M_body', 'F_head.001', 'M_head.001', 'F_top.001_shirt', 'M_top.001_shirt',
           'F_bot.001_pants', 'M_bot.001_pants', 'F_top.002_jacket', 'M_top.002_jacket',
           'F_bot.002_shorts', 'M_bot.002_shorts', 'F_shoes.002_sneakers', 'C_hair_buzzcut',
           'C_hair_short.001', 'C_hair_medium.001')

def run():
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    results = []
    for name in SAMPLES:
        path = SOURCE / (name + '.fbx')
        if not path.is_file():
            raise ValueError('Missing sample source ' + name)
        rigid = name.startswith('C_')
        options = unreal.FbxImportUI()
        options.set_editor_property('import_mesh', True)
        options.set_editor_property('import_as_skeletal', not rigid)
        options.set_editor_property('mesh_type_to_import', unreal.FBXImportType.FBXIT_STATIC_MESH if rigid else unreal.FBXImportType.FBXIT_SKELETAL_MESH)
        options.set_editor_property('original_import_type', unreal.FBXImportType.FBXIT_STATIC_MESH if rigid else unreal.FBXImportType.FBXIT_SKELETAL_MESH)
        options.set_editor_property('automated_import_should_detect_type', False)
        options.set_editor_property('import_materials', False)
        options.set_editor_property('import_textures', False)
        options.set_editor_property('import_animations', False)
        options.set_editor_property('create_physics_asset', False)
        if not rigid:
            data = options.get_editor_property('skeletal_mesh_import_data')
            data.set_editor_property('import_morph_targets', True)
            data.set_editor_property('update_skeleton_reference_pose', False)
        task = unreal.AssetImportTask()
        task.set_editor_property('filename', str(path))
        task.set_editor_property('destination_path', DEST + '/' + name.replace('.', '_'))
        task.set_editor_property('destination_name', name.replace('.', '_'))
        task.set_editor_property('automated', True)
        task.set_editor_property('save', True)
        task.set_editor_property('replace_existing', False)
        task.set_editor_property('options', options)
        existing_path = DEST + '/' + name.replace('.', '_') + '/' + name.replace('.', '_')
        if unreal.EditorAssetLibrary.does_asset_exist(existing_path):
            imported = [existing_path]
        else:
            tools.import_asset_tasks([task])
            imported = task.get_editor_property('imported_object_paths')
        if not imported:
            raise ValueError('Import failed: ' + name)
        row = {'source': name, 'paths': list(imported), 'meshes': []}
        for asset_path in imported:
            asset = unreal.load_asset(asset_path)
            if isinstance(asset, unreal.SkeletalMesh):
                skeleton = asset.get_editor_property('skeleton')
                pose = unreal.AnimPoseExtensions.get_reference_pose(skeleton)
                row['meshes'].append({'asset': asset_path, 'skeleton': skeleton.get_path_name(),
                    'bones': [str(bone) for bone in unreal.AnimPoseExtensions.get_bone_names(pose)],
                    'bounds': str(asset.get_bounds()), 'materials': len(asset.get_editor_property('materials'))})
        results.append(row)
        unreal.log('[PT] Sample imported ' + name)
    (ROOT / 'docs/maps/_ThirdParty/ModularStylizedCharacter/unreal-sample.json').write_text(json.dumps(results, indent=2), encoding='utf-8')
    unreal.log('[PT] RESULT OK isolated sample; no retarget/catalog/gameplay certification')

run()
