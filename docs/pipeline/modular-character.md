# Modular character — the local pipeline

**State on 2026-10-12: the two bodies are complete characters and are the game's character on a machine that has the
pack** (ADR-031). Nothing of the pack is committed or cooked; the repository's own gray trainer stays as the fallback
(tests and the battery use it).

## What the local catalog holds (ids are stable; never renumber)

| Kind | Id | What |
|---|---|---|
| Body | 3, 4 | Male, female (`CreationBodies`; the default body is 3). Bodies 1 and 2 are the project's gray trainer |
| Head (part) | 2, 3 | The male and the female head (eyes, brows, lashes, mouth are material slots of the head) |
| Hair (part), male | 4, 5, 6, 10, 12, 13, 14 | Buzzcut, short (the default), medium, long, curly, afro, short 2 |
| Hair (part), female | 7, 8, 9, 15, 17, 18, 19 | Buzzcut, short, medium, long (the default), curly, afro, short 2 |
| Hair, retired | 11, 16 | The "bangs" style: only a fringe, made to go under a hat; it left the scalp bare. Never reuse the ids |
| Outfit, tops | 6, 9, 11, 12, 13, 14 | Shirt, jacket, sweater, hoodie, blazer, shirt and tie |
| Outfit, bottoms | 7, 10, 15, 16 | Trousers, shorts, short skirt, tight jeans |
| Outfit, shoes | 8, 17 | Sneakers, boots |
| Outfit, tops (2026-10-14) | 18, 19, 20, 21 | Tee, shirt and vest, open shirt, long sleeves |
| Outfit, bottoms (2026-10-14) | 22 | Big shorts |
| Outfit, shoes (2026-10-14) | 23, 24, 25, 26, 27 | Flip-flops, sandals, high boots, low sneakers, chelsea |
| Outfit, top and bottom (2026-10-14) | 28, 29, 30, 31 | Overalls, outfits 2 to 4 (31 also the shoes) |
| Hat (2026-10-14) | 32, 33, 34 | Cap, beanie, racer helmet (ride the head bone; hide no body region) |
| Glasses (2026-10-14) | 35, 36 | Square, round (the Accessory slot; hide no body region) |
| Starter preset | Explorer, Woodsman, Urban, Casual, Student, Sporty, Scholar, Beach, Winter, Worker (the last five since 2026-10-14) | 6+7+8, 9+7+17, 12+10+8, 11+15+17, 14+16+8, each with its dye colours |
| NPC look | Professor, Rival, Healer, Mart, Mom, Guard, Depot | `npc_specs` in the builder; the key is the NPC's `DialogueId` |

What each piece of clothing hides of the body is the pack's own list (`Samples/Customization/Assets/<F or M>/*.asset`,
the field `bodyParts`: 0 hips, 1 and 2 torso, 3 shoulders, 20 lower arms, 21 upper arms, 30 upper legs, 31 knees,
32 lower legs, 33 feet).

To add a piece: its source in `prepare_modular_character_sample.py` (`samples`, the mask list, or `hair_sources`), its
name in `retarget_modular_character_sample.py` (`EXTRA_PARTS` or `HAIR_STYLES`), its row in the builder (`outfit_specs`
and `outfit_mesh_suffix`, or `HAIR_IDS` and the hair materials) with a NEW id at the end, the validation's expected
ids; rebuild; look.

The rest of the pack (2026-10-14) is prepared by `Tools/blender/prepare_modular_wardrobe.py` (writes `wardrobe.json`
with what it prepared and what it left out) and imported by the builder itself the first time (`prepared_piece`).
Hats and glasses are skinned whole to the head bone at its joint, like the rigid hairs. Not done: the pack's
"hair under a hat" styles (`C_hat.hair_*`): a curly or long hair pokes through a cap; the small jacket (top 007) and the
loose trousers (bot 006), whose region maps were not found; the scarf.

## Rebuild everything (PowerShell, from the repository root, editor closed)

```powershell
$ptBlender = 'C:/Program Files/Blender Foundation/Blender 5.2/blender.exe'
$ptUnreal = 'C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
& $ptBlender --background --factory-startup --python Tools/blender/prepare_modular_character_sample.py
& $ptUnreal C:/games/TamerOnline/TamerOnline.uproject -run=pythonscript -script=C:/games/TamerOnline/Tools/unreal/retarget_modular_character_sample.py -unattended -nullrhi
& $ptUnreal C:/games/TamerOnline/TamerOnline.uproject -run=pythonscript -script=C:/games/TamerOnline/Tools/unreal/build_modular_studio_assets.py -unattended -AllowCommandletRendering
& $ptUnreal C:/games/TamerOnline/TamerOnline.uproject -run=pythonscript -script=C:/games/TamerOnline/Tools/unreal/validate_modular_character_sample.py -unattended -nullrhi
powershell -ExecutionPolicy Bypass -File Tools/dev/Run-CreateScreen.ps1 -Shots
```

The last line takes three pictures of the creation screen into `Saved/Screenshots/TamerOnline_Local/CharCreate`: **look at
them**. The validation counts references (291 checks on 2026-10-12); only a picture shows a wrong scale or colour.
The commandlets end with exit code 1 because of an old load error of a blend space (`F_BS_Idle_Walk_Run` has samples
with no animation); the `[PT]` line of each log is what says whether the step worked.

## What was learned (2026-10-12)

- **A pack "RGB map" is a region mask with baked shading, never a base colour.** Used as a colour it paints the skin
  red. `MASK_CODE` in the builder says what each kind means (skin and hair: the tint darkened by R; eye: white, iris,
  pupil; mouth: inside, teeth, tongue).
- **A hair of the pack is modelled around the origin**, to hang from the head joint, and its own rig carries the import
  scale. The preparation reads its placement while that rig exists, moves it to the body's head joint and weights every
  vertex to `CC_Base_Head`, so Unreal imports it on the body's skeleton like a piece of clothing.
  `PT_HAIR_PLACEMENT=bone` tries the whole bone frame instead of the joint's position, for a style that comes rotated.
- Clothes are instances of the project's `M_PT_Outfit` with a dye mask converted from the pack's masks (TGA).
- **The tie has a colour of its own** (F33, 2026-10-20): in the shirt-and-tie map the tie is the blue region; the conversion puts it in the Head channel (a top never uses it), so the tie takes the Head dye and the shirt the Body dye (`convert_mask(..., accent=0)`). Checked on the mask; not yet seen in the game (`PTWear` does not swap the piece drawn with the local catalog, a bug found the same night).
- To add a piece: its source in `prepare_modular_character_sample.py`, its row in `outfit_specs` (a new id at the
  end) or in the hair list, rebuild, look.

## The animations (learned on 2026-10-12, second pass)

- The pack's rig is not one the engine recognises (its bones are `CC_BaseClavicle_L`, not the Character Creator
  names), so its chains are hand-made, **with the names of the engine's mannequin definition** (`LeftClavicle`,
  `LeftArm`, `LeftLeg`, `Spine`, `Neck`, `Head`...), and the source rig uses the engine's own definition.
- **The clavicle is a chain of its own and the leg chain ends at the foot.** With clavicle-to-hand as one chain the
  arms were held away from the body; with the leg ending at the toe the feet pointed down.
- **The target needs a retarget pose of its own** (`PT_Aligned`): the default pose can't be edited, so the
  alignment did nothing.
- Regenerating means deleting `Prepared/Animations`, `RTG_Trainer_*` and `IK_*` first (the script keeps what
  exists). After it, run the builder again (the catalog holds the animation classes).
- Fingers are in no chain: the hands stay open.
- Each body has an `IdleAnimation` (the retargeted idle) that an NPC's figure loops.

## The NPC looks (keys are the NPCs' `DialogueId`)

`npc_specs` in `build_modular_studio_assets.py`: Professor, Rival, Healer, Mart, Mom, Guard, Depot. Body, skin tone,
hair and its colour, outfits and three dye colours each. To change one, edit its line and run the builder.

## Not done

Emotes on the new skeleton (the montages belong to the old one: an emote set per body); idle gestures for the NPCs
(the older character pack has relaxed idles that could be retargeted the same way); the rest of the hairs; names for the hair styles; fingers; Android cost (sections, atlas, LODs).
`-PTNpcShots` (with `-PTCreateScreen -PTCreateShots`) pictures every NPC look from close.

## Tools versus vendor content

| Versioned, project-owned | Local, never staged/cooked/published |
|---|---|
| Tools/assets/unitypackage_extract.py and its security tests | docs/maps/Modular Stylized Character 1 v2.0.3.unitypackage |
| Tools/assets/audit_unity_references.py | unity-reference-audit.json (GUID/material/prefab/texture references) |
| Tools/blender/audit_modular_character.py | docs/maps/_ThirdParty/ModularStylizedCharacter/Assets/ |
| Tools/blender/prepare_modular_character_sample.py | Same local root: inventory.json, blender-audit.json, Prepared/manifest.json and FBX |
| Tools/unreal/import_modular_character_sample.py | Content/_LocalModularCharacter/Sample/ |
| Tools/unreal/retarget_modular_character_sample.py | Content/_LocalModularCharacter/Prepared/ and isolated rigs/animations |
| Tools/unreal/validate_modular_character_sample.py | Local unreal-sample.json, retarget-result.json, unreal-validation.json |

Exclusions are granular; docs/maps itself is not excluded. No tracked vendor files were found.
DefaultGame.ini excludes /Game/_LocalModularCharacter from cooking. This sample cannot ship by accident
through the normal packaging settings; packaging itself has not been exercised in this session.

## Reproduce with installed tools only

Close no process owned by somebody else. Check editor, commandlets, Live Coding and build processes before
each Unreal operation; do not run these commands concurrently. Respect the Unreal Computer Use refusal.
Run PowerShell from C:\games\TamerOnline. Python means the installed UE Python, not the Windows Store alias.

```powershell
$ptPython = 'C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/ThirdParty/Python3/Win64/python.exe'
$ptBlender = 'C:/Program Files/Blender Foundation/Blender 5.2/blender.exe'
$ptUnreal = 'C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
& $ptPython Tools/assets/test_unitypackage_extract.py -v
& $ptPython Tools/assets/unitypackage_extract.py 'docs/maps/Modular Stylized Character 1 v2.0.3.unitypackage' 'docs/maps/_ThirdParty/ModularStylizedCharacter'
& $ptPython Tools/assets/audit_unity_references.py
& $ptBlender --background --factory-startup --python Tools/blender/audit_modular_character.py
& $ptBlender --background --factory-startup --python Tools/blender/prepare_modular_character_sample.py
& $ptUnreal C:/games/TamerOnline/TamerOnline.uproject -run=pythonscript -script=C:/games/TamerOnline/Tools/unreal/import_modular_character_sample.py -unattended -nullrhi
& $ptUnreal C:/games/TamerOnline/TamerOnline.uproject -run=pythonscript -script=C:/games/TamerOnline/Tools/unreal/retarget_modular_character_sample.py -unattended -nullrhi
& $ptUnreal C:/games/TamerOnline/TamerOnline.uproject -run=pythonscript -script=C:/games/TamerOnline/Tools/unreal/validate_modular_character_sample.py -unattended -nullrhi
```

Extraction rejects traversal, drive paths, Windows device names, links/devices, duplicate names, unexpected
metadata trailers, oversized payloads and destination escapes. Only a dedicated local third-party folder is
allowed. Existing different files are never overwritten. Scripts inside the package are only preserved/read.
The gzip payload is cached once with a 2GB expansion limit; temporary cache belongs to the extractor.
Original paths/GUID/meta and per-payload hashes are preserved. Unity was neither required nor installed.
Unity prefabs, customization assets and shaders are reference data, not Unreal executable content.

## Findings and sample

106 FBX: male/female bodies with12 authored skin segments, separate heads, clothing and accessories.
File inventory:4 bodies (M/F current plus2 original-version sources, **not four selectable bodies**),
16 heads,22 hair,24 tops,12 bottoms,7 shoes,8 hats,8 outfits,3 scarf variants and2 glasses.
These are source files/variants, not a count of validated catalog entries. Only sample head/shirt/pants
were checked against each current gender's canonical rest pose; other combinations are not certified.
Body M5854/F6274 triangles; head4996; shirt1542; pants M1288/F1328; sneakers782; buzzcut674.
Full unhidden representative set M15136/F15596 triangles: below20k, **not Android certified** because
section count/atlas/LODs and runtime cost remain unvalidated. The sneaker contribution in the male estimate
is geometry cost only; male shoe compatibility is untested. No imported animation actions;17 FBX have
morphs. No LOD-named FBX. Do not infer a production LOD hierarchy or implemented sliders from those facts.
Eyes/brows are material regions on the head, not invented separate meshes. No anatomy reconstructed.

The prepared sample contains male/female body, head.001, top.001_shirt and bot.001_pants;
rigid buzzcut/glasses are exported separately, attachment offsets still pending. Raw sample includes shoes.
Canonical rigs retain71 Blender bones/72 UE bones. Some terminal twist bones carry weights: dropping them
failed twice and was diagnosed. Clothing extra unweighted terminal bones are removed only after canonical
bone names/rest transforms and weighted references are checked. Male/female canonical rigs remain separate.
No existing skeleton was modified. Source animations were duplicated/retargeted, never reassigned in place.

Texture/GUID audit read136 PNG:60 at2048²,41 at1024²,30 at512²,4 at256² and1 at512×16;
none exceeds2048. This is source resolution, not measured memory or an optimized per-character atlas.
309 material/prefab/customization YAML files have GUID references inventoried. One binary file was not
decoded: Samples/Preview/Preview/LightingData.asset. It is Unity preview baked lighting, not required for
the FBX/texture sample; only recreating that Unity preview lighting would need Unity decoding/export.

Materials are not rebuilt yet. RGB maps are authored region/dye masks, not necessarily base color textures.
Inspect prefab/customization GUIDs and shader material properties before recreating shared UE materials.
Authored hidden regions for sample shirt are torso1/2/shoulders; pants hide hips/upper legs/knees.
Use named body sections rather than deleting geometry. Transparent hair and masks need separate validation.

## Required gates before catalog wiring

1. Resolve/validate male bind-pose recovery: four prepared meshes warn invalid bind poses and use time-zero.
   retarget commandlet exited0 with44 warnings, including animation import-data dependency warnings.
   Generated assets are evidence of import only; no animated geometry or seam acceptance yet.
2. Verify isolated ABPs, retarget motion/feet/root, head/clothing followers and rigid attachment in gameplay.
3. Rebuild local shared materials/CPD regions. Existing part tint17 overlaps skin16–19 when composed;
   resolve that overlap with native tests and reimport of the own material before integrated colors.
4. Append stable catalog IDs (never replace1/2 or retired IDs), per-body animation class, compatibility and
   authored section hiding. References remain server-owned; absent art falls back to the old trainer.
5. Connect real creation preview/selection and existing account flow; no placeholder backend transactions.
6. Optional NPC presets reuse catalog through a presentation component; identity/dialogue/shop/quests stay
   independent. Test development actors first. Existing NPCs remain untouched.
7. Native invalid IDs/removal/body/sliders; two-player appearance, preview/world equality, old/partial/new
   save plus online reconnection when authorized local credentials exist; real gameplay captures inspected.

Do not enable sliders merely because morphs exist. No new slider, catalog ID, NPC preset or creation tab has
been enabled by this pipeline checkpoint. No screenshot of the editor qualifies as gameplay evidence.
