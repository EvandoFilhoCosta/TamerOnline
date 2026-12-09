"""Check isolated local asset references, not gameplay, replication or visual acceptance."""
import json
import math
from pathlib import Path
import unreal

LOCAL = Path(__file__).resolve().parents[2] / 'docs/maps/_ThirdParty/ModularStylizedCharacter'
rows = json.loads((LOCAL / 'retarget-result.json').read_text(encoding='utf-8'))
checks = []

def check(label, passed):
    checks.append({'check': label, 'passed': bool(passed)})

original = unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple')
original_skeleton = original.get_editor_property('skeleton')
for row in rows:
    body = unreal.load_asset(row['body'])
    skeleton = body.get_editor_property('skeleton')
    check(row['gender'] + ' isolated skeleton', skeleton != original_skeleton)
    for path in [row['body']] + row['parts']:
        mesh = unreal.load_asset(path)
        check(path + ' canonical skeleton', mesh.get_editor_property('skeleton') == skeleton)
        bounds = mesh.get_bounds()
        extent = bounds.box_extent
        check(path + ' finite nonempty bounds', all(math.isfinite(x) for x in
              (extent.x, extent.y, extent.z)) and max(extent.x, extent.y, extent.z) > 0)
    blueprint_path = '/Game/_LocalModularCharacter/Prepared/Animations/{0}/{0}_ABP_Unarmed'.format(row['gender'])
    blueprint = unreal.load_asset(blueprint_path)
    check(blueprint_path + ' generated AnimBlueprint', isinstance(blueprint, unreal.AnimBlueprint))
    if blueprint:
        check(blueprint_path + ' target skeleton', blueprint.get_editor_property('target_skeleton') == skeleton)
    for path in row['retarget_outputs']:
        asset = unreal.load_asset(path)
        check(path + ' exists', asset is not None)
        if isinstance(asset, unreal.AnimSequence):
            check(path + ' target skeleton', asset.get_editor_property('skeleton') == skeleton)
            check(path + ' positive duration', asset.get_play_length() > 0)
    for hair_row in row.get('hairs', []):
        path=hair_row['path'];hair = unreal.load_asset(path);attachment=hair_row['attachment']
        check(path + ' expected hair mesh type',(attachment=='skinned' and isinstance(hair,unreal.SkeletalMesh)) or
              (attachment=='CC_Base_Head' and isinstance(hair,unreal.StaticMesh)))
        if hair:
            extent=hair.get_bounds().box_extent
            check(path + ' finite nonempty bounds', all(math.isfinite(x) for x in (extent.x,extent.y,extent.z)) and max(extent.x,extent.y,extent.z)>0)

catalog=unreal.load_asset('/Game/_LocalModularCharacter/DA_DevelopmentCatalog')
parts=unreal.load_asset('/Game/_LocalModularCharacter/DA_DevelopmentParts')
check('local appearance catalog exists',catalog is not None)
check('local body-part catalog exists',parts is not None)
if catalog and parts:
    check('default body is local male 3',catalog.get_editor_property('default_body_id')==3)
    bodies={x.get_editor_property('body_id'):x for x in catalog.get_editor_property('bodies')}
    check('fallback and local body ids 1-4 are present',all(x in bodies for x in (1,2,3,4)))
    for bodyid,headid,hairid in ((3,2,5),(4,3,15)):  # the default hair: short for him, long for her
        body=bodies.get(bodyid)
        defaults=list(body.get_editor_property('default_parts')) if body else []
        check('body {} default head/hair'.format(bodyid),len(defaults)==5 and defaults[0]==headid and defaults[1]==hairid)
        starters={x.get_editor_property('outfit_id') for x in body.get_editor_property('starter_outfits')} if body else set()
        check('body {} wears shirt pants sneakers by default'.format(bodyid),starters=={6,7,8})
    part_rows={(x.get_editor_property('type'),x.get_editor_property('part_id')):x for x in parts.get_editor_property('parts')}
    for headid,bodyid in ((2,3),(3,4)):
        row=part_rows.get((unreal.PTBodyPart.HEAD,headid))
        check('head {} belongs to body {}'.format(headid,bodyid),row is not None and row.get_editor_property('body_id')==bodyid and (row.get_editor_property('mesh') is not None))
    for hairid,bodyid in ((4,3),(5,3),(6,3),(10,3),(12,3),(13,3),(14,3),(7,4),(8,4),(9,4),(15,4),(17,4),(18,4),(19,4)):
        row=part_rows.get((unreal.PTBodyPart.HAIR,hairid))
        visual=((row.get_editor_property('mesh') is not None)) != ((row.get_editor_property('rigid_mesh') is not None)) if row else False
        rigid_ok=((row.get_editor_property('rigid_mesh') is None) or str(row.get_editor_property('bone'))=='CC_Base_Head') if row else False
        check('hair {} visual attachment for body {}'.format(hairid,bodyid),row is not None and row.get_editor_property('body_id')==bodyid and
              visual and rigid_ok and (row.get_editor_property('material') is not None))
    outfits={x.get_editor_property('outfit_id'):x for x in catalog.get_editor_property('outfits')}
    expected={6:(2,1),7:(3,2),8:(4,3),9:(2,1),10:(3,2),11:(2,1),12:(2,1),13:(2,1),14:(2,1),15:(3,2),16:(3,2),17:(4,3)}
    for oid,(slot,region) in expected.items():
        row=outfits.get(oid)
        check('outfit {} registered starter'.format(oid),row is not None and row.get_editor_property('starter'))
        if row:
            meshes={x.get_editor_property('body_id'):x for x in row.get_editor_property('meshes')}
            check('outfit {} supports bodies 3 and 4'.format(oid),set(meshes)=={3,4} and all((x.get_editor_property('mesh') is not None) for x in meshes.values()))
            check('outfit {} slot and dye region'.format(oid),row.get_editor_property('slots')==(1<<slot) and row.get_editor_property('dye_regions')==(1<<region))
            mat=row.get_editor_property('material')
            check('outfit {} material instance'.format(oid),isinstance(mat,unreal.MaterialInstanceConstant))
            if oid==8:
                hidden={str(x) for x in row.get_editor_property('hides_material_slots')}
                check('sneakers hide both feet sections','M_body_feet' in hidden and 'F_body_feet' in hidden)

report = {'scope': 'complete local catalog, asset references, bounds, ids, slots, starter defaults and material types',
          'checks': checks, 'passed': sum(x['passed'] for x in checks),
          'failed': sum(not x['passed'] for x in checks),
          'remaining_gate': 'visual screenshot inspection and known FBX bind-pose import warnings'}
(LOCAL / 'unreal-validation.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
if report['failed']:
    raise RuntimeError('Local asset validation failed: ' + str(report['failed']))
unreal.log('[PT] Complete local modular-character checks {passed}/{failed}'.format(**report))
