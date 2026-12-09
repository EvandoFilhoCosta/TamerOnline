"""M2 S3: import the local placeholder creatures (docs/pipeline/external-art.md, docs/pipeline/criatura-placeholder.md).

LOCAL ONLY. Third-party models: everything this script writes is git-ignored and never cooked.
- reads the source zips from PT_EXTERNAL_ART (environment variable), default C:/games/TamerOnline/docs/TamerOnline_Externos/criaturas
  (the one Tools/ script that reads outside repo-owned files);
- extracts to Saved/PlaceholderImport/<Key>/ and writes Saved/PlaceholderImport/report.md;
- creates assets only under /Game/_LocalPlaceholder (Content/_LocalPlaceholder/).
No committed asset may reference them (PT.Editor.Content.PlaceholderIsolation); code finds the result by path
(UPTLocalCreatureVisuals::AssetPath).

Idempotent. Run with the editor closed (headless):
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2s3_import_placeholders.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m2s3_import_placeholders.py"

To import only some species (the others stay as they are), set PT_IMPORT_ONLY=Creature026,Creature133 in the same way.

To rebuild only shiny material instances from textures already under /Game/_LocalPlaceholder, set
PT_SHINY_ONLY=1 in the editor process environment before running the same command.

Run Tools/unreal/m2s4_creature_assets.py first (M_PT_Creature, the parent of every instance here).

Steps per species: import the FBX as a skeletal mesh with its own skeleton, check it against the
budget (report only: placeholders never ship), import every PNG (color, normal, emissive and shiny variants are wired;
the original game's masks are kept unused), one M_PT_Creature instance per slot (a "fire" slot glows
with its base color and follows HP), assigned to the mesh and checked on disk, then generated in-place clips per
archetype (with PT_CLIPS_ONLY=Creature004,Creature007 only the clips of those species are made again) (the M2 gate: each clip exists, has the expected length, has no root motion, and moves its bones).
The last line of the log is "[PT] RESULT: ..." (OK, CLIPS FAILED, or FAILED).
"""
import glob
import math
import os
import csv
import re
import zipfile

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
EXTERNAL_DIR = os.environ.get("PT_EXTERNAL_ART") or "C:/games/TamerOnline/docs/TamerOnline_Externos/criaturas"
WORK_DIR = os.path.join(PROJECT_DIR, "Saved", "PlaceholderImport")
REPORT = os.path.join(WORK_DIR, "report.md")

ROOT = "/Game/_LocalPlaceholder"
CREATURES_DIR = f"{ROOT}/Creatures"
CREATURE_MATERIAL = "/Game/TamerOnline/Materials/Creatures/M_PT_Creature"  # committed; made by m2s4_creature_assets.py
VISUALS_ASSET = f"{ROOT}/DA_PT_LocalCreatureVisuals"  # = UPTLocalCreatureVisuals::AssetPath
SPECIES_DATA_DIR = "/Game/TamerOnline/Data/Creatures/Species"

# Local list (placeholders only, never data): species id, key in species.csv, zip pattern, target height in cm.
# Mega forms are skipped (forms are E1). The heights only size the placeholder for the S4 look; judged by eye there.
SPECIES = (
    (4, "Creature004", "*Legends_ Z-A*#0004 Creature004.zip", 70.0),
    (5, "Creature005", "*Legends_ Z-A*#0005 Creature005.zip", 120.0),
    (6, "Creature006", "*Legends_ Z-A*#0006 Creature006.zip", 200.0),
    # 2026-10-13: the two other starter lines and the wild six of L_Starter (same pack, same recipe).
    (1, "Creature001", "*Legends_ Z-A*#0001 Creature001.zip", 70.0),
    (2, "Creature002", "*Legends_ Z-A*#0002 Creature002.zip", 100.0),
    (3, "Creature003", "*Legends_ Z-A*#0003 Creature003.zip", 200.0),
    (7, "Creature007", "*Legends_ Z-A*#0007 Creature007.zip", 60.0),
    (8, "Creature008", "*Legends_ Z-A*#0008 Creature008.zip", 100.0),
    (9, "Creature009", "*Legends_ Z-A*#0009 Creature009.zip", 160.0),
    (13, "Creature013", "*Legends_ Z-A*#0013 Creature013.zip", 35.0),
    (14, "Creature014", "*Legends_ Z-A*#0014 Creature014.zip", 60.0),
    (15, "Creature015", "*Legends_ Z-A*#0015 Creature015.zip", 100.0),
    (16, "Creature016", "*Legends_ Z-A*#0016 Creature016.zip", 35.0),
    (17, "Creature017", "*Legends_ Z-A*#0017 Creature017.zip", 110.0),
    (18, "Creature018", "*Legends_ Z-A*#0018 Creature018.zip", 150.0),
    (25, "Creature025", "*Legends_ Z-A*#0025 Creature025.zip", 45.0),
    (69, "Creature069", "*Legends_ Z-A*#0069 Creature069.zip", 70.0),
    (70, "Creature070", "*Legends_ Z-A*#0070 Creature070.zip", 100.0),
    (71, "Creature071", "*Legends_ Z-A*#0071 Creature071.zip", 170.0),
    (129, "Creature129", "*Legends_ Z-A*#0129 Creature129.zip", 70.0),
    # Match height_m for now; judge this large, coiled body's silhouette at the gameplay camera after import.
    (130, "Creature130", "*Legends_ Z-A*#0130 Creature130.zip", 650.0),
    # 2026-10-27: the creatures of the pirate islands without a model, and twenty new ones.
    (26, "Creature026", "*Legends_ Z-A*#0026 Creature026.zip", 80.0),
    (35, "Creature035", "*Legends_ Z-A*#0035 Creature035.zip", 60.0),
    (56, "Creature056", "*Legends_ Z-A*#0056 Creature056.zip", 50.0),
    (63, "Creature063", "*Legends_ Z-A*#0063 Creature063.zip", 90.0),
    (92, "Creature092", "*Legends_ Z-A*#0092 Creature092.zip", 130.0),
    (95, "Creature095", "*Legends_ Z-A*#0095 Creature095.zip", 650.0),
    (133, "Creature133", "*Legends_ Z-A*#0133 Creature133.zip", 35.0),
    (147, "Creature147", "*Legends_ Z-A*#0147 Creature147.zip", 180.0),
    (23, "Creature023", "*Legends_ Z-A*#0023 Creature023.zip", 200.0),
    (24, "Creature024", "*Legends_ Z-A*#0024 Creature024.zip", 350.0),
    (39, "Creature039", "*Legends_ Z-A*#0039 Creature039.zip", 50.0),
    (41, "Creature041", "*Legends_ Z-A*#0041 Creature041.zip", 80.0),
    (42, "Creature042", "*Legends_ Z-A*#0042 Creature042.zip", 160.0),
    (64, "Creature064", "*Legends_ Z-A*#0064 Creature064.zip", 130.0),
    (66, "Creature066", "*Legends_ Z-A*#0066 Creature066.zip", 80.0),
    (79, "Creature079", "*Legends_ Z-A*#0079 Creature079.zip", 120.0),
    (93, "Creature093", "*Legends_ Z-A*#0093 Creature093.zip", 160.0),
    (94, "Creature094", "*Legends_ Z-A*#0094 Creature094.zip", 150.0),
    (120, "Creature120", "*Legends_ Z-A*#0120 Creature120.zip", 80.0),
    (123, "Creature123", "*Legends_ Z-A*#0123 Creature123.zip", 150.0),
    (134, "Creature134", "*Legends_ Z-A*#0134 Creature134.zip", 100.0),
    (135, "Creature135", "*Legends_ Z-A*#0135 Creature135.zip", 80.0),
    (136, "Creature136", "*Legends_ Z-A*#0136 Creature136.zip", 90.0),
    (142, "Creature142", "*Legends_ Z-A*#0142 Creature142.zip", 180.0),
    (148, "Creature148", "*Legends_ Z-A*#0148 Creature148.zip", 400.0),
    # 2026-10-27: Creature074, Creature109 (X Y) and Creature081 (Scarlet Violet) came without a usable model, and the X Y
    # Creature021, Creature022 and Creature104 with bones the clips do not know: out; three Legends Z-A evolutions instead.
    (57, "Creature057", "*Legends_ Z-A*#0057 Creature057.zip", 100.0),
    (65, "Creature065", "*Legends_ Z-A*#0065 Creature065.zip", 150.0),
    (67, "Creature067", "*Legends_ Z-A*#0067 Creature067.zip", 150.0),
    # 2026-10-27 (night): twenty more, and Creature104 with the Legends Z-A body.
    (36, "Creature036", "*Legends_ Z-A*#0036 Creature036.zip", 130.0),
    (40, "Creature040", "*Legends_ Z-A*#0040 Creature040.zip", 100.0),
    (68, "Creature068", "*Legends_ Z-A*#0068 Creature068.zip", 160.0),
    (80, "Creature080", "*Legends_ Z-A*#0080 Creature080.zip", 160.0),
    (105, "Creature105", "*Legends_ Z-A*#0105 Creature105.zip", 100.0),
    (115, "Creature115", "*Legends_ Z-A*#0115 Creature115.zip", 220.0),
    (121, "Creature121", "*Legends_ Z-A*#0121 Creature121.zip", 110.0),
    (127, "Creature127", "*Legends_ Z-A*#0127 Creature127.zip", 150.0),
    (149, "Creature149", "*Legends_ Z-A*#0149 Creature149.zip", 220.0),
    (169, "Creature169", "*Legends_ Z-A*#0169 Creature169.zip", 180.0),
    (172, "Creature172", "*Legends_ Z-A*#0172 Creature172.zip", 35.0),
    (179, "Creature179", "*Legends_ Z-A*#0179 Creature179.zip", 60.0),
    (180, "Creature180", "*Legends_ Z-A*#0180 Creature180.zip", 80.0),
    (181, "Creature181", "*Legends_ Z-A*#0181 Creature181.zip", 140.0),
    (158, "Creature158", "*Legends_ Z-A*#0158 Creature158.zip", 60.0),
    (159, "Creature159", "*Legends_ Z-A*#0159 Creature159.zip", 110.0),
    (160, "Creature160", "*Legends_ Z-A*#0160 Creature160.zip", 230.0),
    (196, "Creature196", "*Legends_ Z-A*#0196 Creature196.zip", 90.0),
    (197, "Creature197", "*Legends_ Z-A*#0197 Creature197.zip", 100.0),
    (246, "Creature246", "*Legends_ Z-A*#0246 Creature246.zip", 60.0),
    (104, "Creature104", "*Legends_ Z-A*#0104 Creature104.zip", 40.0),
    # 2026-10-28: the X Y bodies (CamelCase bones, which the clips now know).
    (21, "Creature021", "*X _ Y*#0021 Creature021.zip", 35.0),
    (22, "Creature022", "*X _ Y*#0022 Creature022.zip", 120.0),
    (74, "Creature074", "*X _ Y*#0074 Creature074.zip", 40.0),
    # 2026-10-28: thirty more.
    (152, "Creature152", "*Legends_ Z-A*#0152 Creature152.zip", 90.0),
    (153, "Creature153", "*Legends_ Z-A*#0153 Creature153.zip", 120.0),
    (252, "Creature252", "*Legends_ Z-A*#0252 Creature252.zip", 50.0),
    (253, "Creature253", "*Legends_ Z-A*#0253 Creature253.zip", 90.0),
    (254, "Creature254", "*Legends_ Z-A*#0254 Creature254.zip", 170.0),
    (255, "Creature255", "*Legends_ Z-A*#0255 Creature255.zip", 40.0),
    (256, "Creature256", "*Legends_ Z-A*#0256 Creature256.zip", 90.0),
    (257, "Creature257", "*Legends_ Z-A*#0257 Creature257.zip", 190.0),
    (258, "Creature258", "*Legends_ Z-A*#0258 Creature258.zip", 40.0),
    (259, "Creature259", "*Legends_ Z-A*#0259 Creature259.zip", 70.0),
    (260, "Creature260", "*Legends_ Z-A*#0260 Creature260.zip", 150.0),
    (247, "Creature247", "*Legends_ Z-A*#0247 Creature247.zip", 120.0),
    (248, "Creature248", "*Legends_ Z-A*#0248 Creature248.zip", 200.0),
    (208, "Creature208", "*Legends_ Z-A*#0208 Creature208.zip", 250.0),
    (212, "Creature212", "*Legends_ Z-A*#0212 Creature212.zip", 180.0),
    (199, "Creature199", "*Legends_ Z-A*#0199 Creature199.zip", 200.0),
    (228, "Creature228", "*Legends_ Z-A*#0228 Creature228.zip", 60.0),
    (229, "Creature229", "*Legends_ Z-A*#0229 Creature229.zip", 140.0),
    (280, "Creature280", "*Legends_ Z-A*#0280 Creature280.zip", 40.0),
    (281, "Creature281", "*Legends_ Z-A*#0281 Creature281.zip", 80.0),
    (282, "Creature282", "*Legends_ Z-A*#0282 Creature282.zip", 160.0),
    (304, "Creature304", "*Legends_ Z-A*#0304 Creature304.zip", 40.0),
    (305, "Creature305", "*Legends_ Z-A*#0305 Creature305.zip", 90.0),
    (306, "Creature306", "*Legends_ Z-A*#0306 Creature306.zip", 210.0),
    (333, "Creature333", "*Legends_ Z-A*#0333 Creature333.zip", 40.0),
    (334, "Creature334", "*Legends_ Z-A*#0334 Creature334.zip", 110.0),
    (349, "Creature349", "*Legends_ Z-A*#0349 Creature349.zip", 60.0),
    (350, "Creature350", "*Legends_ Z-A*#0350 Creature350.zip", 620.0),
    (214, "Creature214", "*Legends_ Z-A*#0214 Creature214.zip", 150.0),
    (359, "Creature359", "*Legends_ Z-A*#0359 Creature359.zip", 120.0),
    # 2026-10-28: forty more.
    (37, "Creature037", "*X _ Y*#0037 Creature037.zip", 60.0),
    (83, "Creature083", "*Legends_ Z-A*#0083 Creature083.zip", 80.0),
    (122, "Creature122", "*Legends_ Z-A*#0122 Creature122.zip", 130.0),
    (137, "Creature137", "*Legends_ Z-A*#0137 Creature137.zip", 80.0),
    (233, "Creature233", "*Legends_ Z-A*#0233 Creature233.zip", 60.0),
    (167, "Creature167", "*Legends_ Z-A*#0167 Creature167.zip", 50.0),
    (168, "Creature168", "*Legends_ Z-A*#0168 Creature168.zip", 110.0),
    (173, "Creature173", "*Legends_ Z-A*#0173 Creature173.zip", 35.0),
    (174, "Creature174", "*Legends_ Z-A*#0174 Creature174.zip", 35.0),
    (211, "Creature211", "*Legends_ Z-A*#0211 Creature211.zip", 50.0),
    (225, "Creature225", "*Legends_ Z-A*#0225 Creature225.zip", 90.0),
    (227, "Creature227", "*Legends_ Z-A*#0227 Creature227.zip", 170.0),
    (302, "Creature302", "*Legends_ Z-A*#0302 Creature302.zip", 50.0),
    (303, "Creature303", "*Legends_ Z-A*#0303 Creature303.zip", 60.0),
    (307, "Creature307", "*Legends_ Z-A*#0307 Creature307.zip", 60.0),
    (308, "Creature308", "*Legends_ Z-A*#0308 Creature308.zip", 130.0),
    (309, "Creature309", "*Legends_ Z-A*#0309 Creature309.zip", 60.0),
    (310, "Creature310", "*Legends_ Z-A*#0310 Creature310.zip", 150.0),
    (315, "Creature315", "*Legends_ Z-A*#0315 Creature315.zip", 35.0),
    (316, "Creature316", "*Legends_ Z-A*#0316 Creature316.zip", 40.0),
    (317, "Creature317", "*Legends_ Z-A*#0317 Creature317.zip", 170.0),
    (318, "Creature318", "*Legends_ Z-A*#0318 Creature318.zip", 80.0),
    (319, "Creature319", "*Legends_ Z-A*#0319 Creature319.zip", 180.0),
    (322, "Creature322", "*Legends_ Z-A*#0322 Creature322.zip", 70.0),
    (323, "Creature323", "*Legends_ Z-A*#0323 Creature323.zip", 190.0),
    (325, "Creature325", "*Legends_ Z-A*#0325 Creature325.zip", 70.0),
    (326, "Creature326", "*Legends_ Z-A*#0326 Creature326.zip", 90.0),
    (335, "Creature335", "*Legends_ Z-A*#0335 Creature335.zip", 130.0),
    (336, "Creature336", "*Legends_ Z-A*#0336 Creature336.zip", 270.0),
    (353, "Creature353", "*Legends_ Z-A*#0353 Creature353.zip", 60.0),
    (354, "Creature354", "*Legends_ Z-A*#0354 Creature354.zip", 110.0),
    (358, "Creature358", "*Legends_ Z-A*#0358 Creature358.zip", 60.0),
    (361, "Creature361", "*Legends_ Z-A*#0361 Creature361.zip", 70.0),
    (362, "Creature362", "*Legends_ Z-A*#0362 Creature362.zip", 150.0),
    (371, "Creature371", "*Legends_ Z-A*#0371 Creature371.zip", 60.0),
    (372, "Creature372", "*Legends_ Z-A*#0372 Creature372.zip", 110.0),
    (373, "Creature373", "*Legends_ Z-A*#0373 Creature373.zip", 150.0),
    (374, "Creature374", "*Legends_ Z-A*#0374 Creature374.zip", 60.0),
    (375, "Creature375", "*Legends_ Z-A*#0375 Creature375.zip", 120.0),
    (376, "Creature376", "*Legends_ Z-A*#0376 Creature376.zip", 160.0),
    # 2026-10-28: forty more (batch B).
    (10, "Creature010", "*Sword _ Shield*#0010 Creature010.zip", 35.0),
    (11, "Creature011", "*Sword _ Shield*#0011 Creature011.zip", 70.0),
    (12, "Creature012", "*X _ Y*#0012 Creature012.zip", 110.0),
    (19, "Creature019", "*X _ Y*#0019 Creature019.zip", 35.0),
    (20, "Creature020", "*X _ Y*#0020 Creature020.zip", 70.0),
    (27, "Creature027", "*X _ Y*#0027 Creature027.zip", 60.0),
    (28, "Creature028", "*X _ Y*#0028 Creature028.zip", 100.0),
    (29, "Creature029", "*X _ Y*#0029 Creature901_.zip", 40.0),
    (30, "Creature030", "*X _ Y*#0030 Creature030.zip", 80.0),
    (31, "Creature031", "*X _ Y*#0031 Creature031.zip", 130.0),
    (32, "Creature032", "*X _ Y*#0032 Creature901_.zip", 50.0),
    (33, "Creature033", "*X _ Y*#0033 Creature033.zip", 90.0),
    (34, "Creature034", "*X _ Y*#0034 Creature034.zip", 140.0),
    (38, "Creature038", "*X _ Y*#0038 Creature038.zip", 110.0),
    (43, "Creature043", "*X _ Y*#0043 Creature043.zip", 50.0),
    (44, "Creature044", "*X _ Y*#0044 Creature044.zip", 80.0),
    (45, "Creature045", "*X _ Y*#0045 Creature045.zip", 120.0),
    (46, "Creature046", "*X _ Y*#0046 Creature046.zip", 35.0),
    (47, "Creature047", "*X _ Y*#0047 Creature047.zip", 100.0),
    (60, "Creature060", "*X _ Y*#0060 Creature060.zip", 60.0),
    (61, "Creature061", "*X _ Y*#0061 Creature061.zip", 100.0),
    (62, "Creature062", "*X _ Y*#0062 Creature062.zip", 130.0),
    (72, "Creature072", "*X _ Y*#0072 Creature072.zip", 90.0),
    (73, "Creature073", "*X _ Y*#0073 Creature073.zip", 160.0),
    (75, "Creature075", "*X _ Y*#0075 Creature075.zip", 100.0),
    (76, "Creature076", "*X _ Y*#0076 Creature076.zip", 140.0),
    (77, "Creature077", "*X _ Y*#0077 Creature077.zip", 100.0),
    (78, "Creature078", "*X _ Y*#0078 Creature078.zip", 170.0),
    (84, "Creature084", "*X _ Y*#0084 Creature084.zip", 140.0),
    (85, "Creature085", "*X _ Y*#0085 Creature085.zip", 180.0),
    (102, "Creature102", "*X _ Y*#0102 Creature102.zip", 40.0),
    (103, "Creature103", "*X _ Y*#0103 Creature103.zip", 200.0),
    (106, "Creature106", "*X _ Y*#0106 Creature106.zip", 150.0),
    (107, "Creature107", "*X _ Y*#0107 Creature107.zip", 140.0),
    (110, "Creature110", "*X _ Y*#0110 Creature110.zip", 120.0),
    (150, "Creature150", "*Legends_ Z-A*#0150 Creature150.zip", 200.0),
    (380, "Creature380", "*Legends_ Z-A*#0380 Creature380.zip", 140.0),
    (381, "Creature381", "*Legends_ Z-A*#0381 Creature381.zip", 200.0),
    (382, "Creature382", "*Legends_ Z-A*#0382 Creature382.zip", 350.0),
    (383, "Creature383", "*Legends_ Z-A*#0383 Creature383.zip", 350.0),
)

# Budgets (docs/budgets.md): a warning in the report, never an error for placeholders.
BONE_BUDGET = {"small": 60, "medium": 75}
TRIANGLE_BUDGET = 15000

# Material slots whose glow is the base color and follows HP (Vitality, CPD 0), e.g. a tail flame. Local list: the
# code never knows what a flame is; the material instance decides.
HP_EMISSIVE_SLOTS = ("fire",)
FLAME_EMISSIVE_STRENGTH = 4.0

FPS = 30
CHAIN_REFERENCE_BONES = 3.0
LEVER_BEND_SHARE = 0.5
FLOOR_FIT_MARGIN = 0.002
COCOON_SWAY_DEGREES = 6.0
COCOON_HIT_DEGREES = 12.0
COCOON_HOP_HEIGHT = 0.08
COCOON_SQUASH = 0.08
QUAD_FAINT_PITCH = 10.0
QUAD_FAINT_DROP = 0.06
BIRD_FAINT_PITCH = 55.0
CRAWLER_HOP_TURN = 6.0
CRAWLER_HOP_SHARE = 0.2
LEVER_SPAN_RATIO = 2.0
PLANT_SPINE_PITCH = 16.0
# The bind pose's forward of every model of the pack, and the visually verified exceptions (none so far).
PACK_FORWARD = (0.0, 1.0, 0.0)
FORWARD_OVERRIDE = {}
# Ground clips fold wings along the back; move families explicitly open them.
WING_FOLD = {"Creature016": 70.0, "Creature017": 70.0, "Creature018": 70.0}
FOLD_NOW = [0.0]
# Slot (EPTCreatureAnimSlot) -> (clip name, seconds, loops). Idle breaks are listed separately.
CLIPS = (
    ("IDLE", "Idle", 2.0, True),
    ("BATTLE_IDLE", "BattleIdle", 1.2, True),
    ("WALK", "Walk", 1.0, True),
    ("RUN", "Run", 0.6, True),
    ("PHYSICAL_MOVE", "PhysicalMove", 0.8, False),
    ("SPECIAL_MOVE", "SpecialMove", 1.0, False),
    ("HIT", "Hit", 0.4, False),
    ("FAINT", "Faint", 1.2, False),
    ("FAINT_LOOP", "FaintLoop", 2.0, True),
    ("HAPPY", "Happy", 0.8, False),
)
# Idle breaks for every rig; winged rigs also get IdleBreak_Roar (idle_breaks_for). Wave, TailWag, Hop and Shake came
# with the user's block 5 (2026-10-02): more things to do while standing.
IDLE_BREAKS = (("IdleBreak_LookAround", 3.0), ("IdleBreak_Stretch", 2.5), ("IdleBreak_Sit", 3.5), ("IdleBreak_Scratch", 2.5),
               ("IdleBreak_Wave", 2.0), ("IdleBreak_TailWag", 2.0), ("IdleBreak_Hop", 1.2), ("IdleBreak_Shake", 1.5))
# The rest pose of the arms (block 5): the rigs' bind pose holds them straight out (a T, "the cross"). Every clip first
# turns the upper arm down around the body's forward axis until it points this far below the horizontal, then a
# little forward, so the hands hang by the body; the clips' swings are added on top.
ARM_REST_BELOW_DEGREES = 70.0
ARM_REST_FORWARD_DEGREES = 10.0  # forward inclination from vertical after the roll
GATE_MIN_DEGREES = 1.0  # at a quarter, half or three quarters of a clip, some mapped bone must turn at least this much
GATE_SAMPLES = (0.25, 0.5, 0.75)  # several: a wave passes through its rest pose at mid-clip
# The floor gate (M2 S4c): sampled FLOOR_SAMPLES + 1 times per clip, no bone may go more than FLOOR_TOLERANCE x height
# below the reference pose's lowest bone (the floor), or more than RISE_LIMIT x height above its highest.
FLOOR_SAMPLES = 8
FLOOR_TOLERANCE = 0.02
RISE_LIMIT = 0.3

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
report_lines = []
facing_rows = []


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def warn(msg):
    unreal.log_warning(f"[PT] {msg}")
    report_lines.append(f"- WARNING: {msg}")


def error(msg):
    unreal.log_error(f"[PT] {msg}")
    report_lines.append(f"- ERROR: {msg}")


def load(path):
    return eal.load_asset(path) if eal.does_asset_exist(path) else None


# --- Quaternions (x, y, z, w), Unreal order: a * b applies b first ---------------------------------------------------
def q_mul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by,
            aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)


def q_inv(q):
    return (-q[0], -q[1], -q[2], q[3])


def q_rotate(q, v):
    x, y, z, _ = q_mul(q_mul(q, (v[0], v[1], v[2], 0.0)), q_inv(q))
    return (x, y, z)


def q_axis_angle(axis, degrees):
    half = math.radians(degrees) * 0.5
    s = math.sin(half)
    return (axis[0] * s, axis[1] * s, axis[2] * s, math.cos(half))


def q_angle_between(a, b):
    dot = abs(sum(x * y for x, y in zip(a, b)))
    return math.degrees(2.0 * math.acos(min(1.0, dot)))


def v_norm(v):
    length = math.sqrt(sum(c * c for c in v)) or 1.0
    return tuple(c / length for c in v)


def v_cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def as_tuple_q(q):
    return (q.x, q.y, q.z, q.w)


def as_tuple_v(v):
    return (v.x, v.y, v.z)


# --- 1. Extract ----------------------------------------------------------------------------------------------------
def find_zip(pattern):
    found = sorted(glob.glob(os.path.join(EXTERNAL_DIR, "**", pattern), recursive=True))
    if not found:
        raise StageFailed(f"no zip matches {pattern} under {EXTERNAL_DIR} (set PT_EXTERNAL_ART to the folder)")
    return found[0]


def texture_stem(member):
    """'pm0004_00_00_body_alb (Composite).png' -> 'body_alb_comp' (the part of the name after the model prefix)."""
    stem = os.path.splitext(os.path.basename(member))[0]
    # The Switch packs' prefix has three numbers (pm0004_00_00_), the X Y pack's two (pm0021_00_).
    stem = re.sub(r"^pm\d+(?:_\d+){1,2}_", "", stem)
    stem = stem.replace(" (Composite_AO)", "_compao").replace(" (Composite)", "_comp")
    return re.sub(r"[^A-Za-z0-9_]", "_", stem)


def classify(stem):
    """(role, part): what the texture is for and which mesh part it belongs to (docs/pipeline/criatura-placeholder.md)."""
    match = re.match(r"^(.+)_rare_alb_comp$", stem)
    if match:
        return "shiny_color", match.group(1)
    # Some packs name the composed colour "_alb_composed" (and its shiny "_alb_composed_rare"): 27/10, Creature105 came white.
    match = re.match(r"^(.+)_alb_composed_rare$", stem)
    if match:
        return "shiny_color", match.group(1)
    match = re.match(r"^(.+)_rare_emn$", stem)
    if match:
        return "shiny_emissive", match.group(1)
    if "rare" in stem:
        return "shiny_other", None
    match = re.match(r"^(.+)_alb_comp(?:osed)?$", stem)
    if match:
        return "color", match.group(1)
    match = re.match(r"^(.+)_nrm$", stem)
    if match:
        return "normal", match.group(1)
    match = re.match(r"^(.+)_emn$", stem)
    if match:
        return "emissive", match.group(1)
    # The Sword Shield pack: "body_col" colour, "body_col_rare" its shiny, "body_nor" normal.
    match = re.fullmatch(r"(.+)_col_rare", stem)
    if match:
        return "shiny_color", match.group(1)
    match = re.fullmatch(r"(.+)_(col|nor)", stem)
    if match:
        return ("color" if match.group(2) == "col" else "normal"), match.group(1)
    # The X Y pack: "BodyA1" is the colour of part BodyA, "BodyANor" its normal map, "BodyA2" a mask.
    match = re.fullmatch(r"([A-Za-z]+?)(1|Nor)", stem)
    if match:
        return ("color" if match.group(2) == "1" else "normal"), match.group(1).lower()
    if re.search(r"_alb(_compao)?$", stem):
        return "color_alt", None  # the flat color and the AO bake: kept, unused
    return "mask", None  # lym, msk, rim, spe, ao, plx, els: the original game's masks, kept, unused


def extract(key, zip_path):
    """Extracts the FBX and every PNG. Returns the FBX path and {stem: png path}."""
    out_dir = os.path.join(WORK_DIR, key)
    os.makedirs(out_dir, exist_ok=True)
    fbx, pngs = None, {}
    with zipfile.ZipFile(zip_path) as archive:
        for member in archive.namelist():
            name = os.path.basename(member).lower()
            if name.endswith(".fbx"):
                target = os.path.join(out_dir, f"{key}.fbx")
            elif name.endswith(".png"):
                target = os.path.join(out_dir, f"T_{key}_{texture_stem(member)}.png")
            else:
                continue
            with archive.open(member) as source, open(target, "wb") as dest:
                dest.write(source.read())
            if target.endswith(".fbx"):
                fbx = target
            else:
                pngs[texture_stem(member)] = target
    if not fbx:
        raise StageFailed(f"{zip_path} has no FBX")
    return fbx, pngs


# --- 2. Import -----------------------------------------------------------------------------------------------------
def import_skeletal(fbx_path, dest_dir, name):
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    # No physics asset: Interchange (5.8) ignores this option, so selection hits the capsule (criatura-placeholder.md).
    ui.set_editor_property("create_physics_asset", False)
    mesh_data = ui.get_editor_property("skeletal_mesh_import_data")
    mesh_data.set_editor_property("import_morph_targets", False)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", fbx_path)
    task.set_editor_property("destination_path", dest_dir)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", ui)
    asset_tools.import_asset_tasks([task])
    mesh = load(f"{dest_dir}/{name}")
    if not isinstance(mesh, unreal.SkeletalMesh):
        raise StageFailed(f"import of {fbx_path} as {dest_dir}/{name} failed (see the log)")
    # The night block 6 (2026-10-03): the FBX has no smoothing groups (the importer warns) and its split vertices along
    # UV seams carry different normals, so the seams showed. Recompute normals (weighted) and MikkTSpace tangents on
    # every LOD; vertices at the same position are smoothed together across the seams.
    lods = unreal.PTPlaceholderImportLibrary.recompute_normals_and_tangents(mesh)
    if lods <= 0:
        raise StageFailed(f"{name}: could not set the normal and tangent rebuild")
    report_lines.append(f"- normals and tangents recomputed on {lods} LOD(s) (weighted normals, MikkTSpace)")
    return mesh


def import_texture(path, dest_dir, name, role):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", dest_dir)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    asset_tools.import_asset_tasks([task])
    texture = load(f"{dest_dir}/{name}")
    if texture is None:
        raise StageFailed(f"import of {path} failed")
    if role == "normal":
        texture.set_editor_property("srgb", False)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    elif role == "mask":
        texture.set_editor_property("srgb", False)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    else:
        # Said out loud: the importer takes a mostly blue picture for a normal map (BC5 drops blue: Creature007 went green).
        texture.set_editor_property("srgb", True)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
    eal.save_asset(f"{dest_dir}/{name}", only_if_is_dirty=False)
    return texture


def import_textures(key, pngs, dest_dir):
    """Imports every PNG. Returns {role: {part: texture}} for the wired roles, and writes the texture table."""
    wired = {"color": {}, "normal": {}, "emissive": {}, "shiny_color": {}, "shiny_emissive": {}}
    uses = {"color": "wired (BaseColor)", "normal": "wired (Normal)", "emissive": "wired (Emissive)",
            "shiny_color": "wired (shiny BaseColor)", "shiny_emissive": "wired (shiny Emissive)",
            "shiny_other": "kept, unused (shiny auxiliary map)", "color_alt": "kept, unused",
            "mask": "kept, unused (original game mask)"}
    report_lines.extend(["", "| Texture | Role | Use |", "|---|---|---|"])
    for stem, path in sorted(pngs.items()):
        role, part = classify(stem)
        name = f"T_{key}_{stem}"
        texture = import_texture(path, f"{dest_dir}/Textures", name, role)
        if part is not None:
            wired[role][part] = texture
        report_lines.append(f"| {name} | {role} | {uses[role]} |")
    report_lines.append("")
    # 2026-10-14: a few models ship an empty composite colour (Creature129: 4 KB of white beside 283 KB of colour in the
    # AO composite); then the AO composite is the colour.
    for stem, path in sorted(pngs.items()):
        match = re.match(r"^(.+?)(_rare)?_alb_compao$", stem)
        if not match:
            continue
        plain = pngs.get(stem[:-len("_compao")] + "_comp")
        role = "shiny_color" if match.group(2) else "color"
        if plain and os.path.getsize(plain) * 10 < os.path.getsize(path):
            wired[role][match.group(1)] = load(f"{dest_dir}/Textures/T_{key}_{stem}")
            report_lines.append(f"- {match.group(1)}: the composite colour is empty; the AO composite is used")
    return wired


# --- 3. Check ------------------------------------------------------------------------------------------------------
def describe(mesh):
    text = unreal.PTPlaceholderImportLibrary.describe_skeletal_mesh(mesh)
    return dict(line.split("=", 1) for line in text.splitlines() if "=" in line)


def check(key, mesh, size):
    stats = describe(mesh)
    for name in ("bones", "root", "height_cm", "lods", "tris_lod0", "sections_lod0", "material_slots", "morph_targets"):
        report_lines.append(f"- {name}: {stats.get(name, '?')}")
    report_lines.append("- animations in the file: none imported (the source has none; clips are generated below)")
    if int(stats["bones"]) > BONE_BUDGET[size]:
        warn(f"{key}: {stats['bones']} bones, budget ~{BONE_BUDGET[size]} ({size}); placeholder, never shipped")
    if int(stats["tris_lod0"]) > TRIANGLE_BUDGET:
        warn(f"{key}: {stats['tris_lod0']} triangles, budget ~{TRIANGLE_BUDGET}; placeholder, never shipped")
    if float(stats["height_cm"]) <= 0.0:
        raise StageFailed(f"{key}: the mesh has no height (empty bounds)")
    return stats


# --- 4. Materials --------------------------------------------------------------------------------------------------
def pick_part(slot, parts):
    """The part whose name is the longest match inside the slot name (body_a before body), else by the last word
    ('l_eye' -> 'body_eye')."""
    slot = slot.lower()
    found = sorted((p for p in parts if p in slot), key=len, reverse=True)
    if not found:
        found = sorted(p for p in parts if p.split("_")[-1] in slot.split("_"))
    if not found:
        # A numbered part with no texture of its own (Creature168 body_01 between body_00 and body_02): a sibling's.
        found = sorted(p for p in parts if p.split("_")[0] == slot.split("_")[0])
    return found[0] if found else None


def package_file(asset_path):
    return os.path.join(PROJECT_DIR, "Content", asset_path[len("/Game/"):] + ".uasset")


PROBE_DIR = f"{ROOT}/_Probe"


CURRENT_ZIP = [None]


def slot_textures(key, fbx):
    """{material slot: colour part} read by importing the FBX once with the engine's own materials (a pack whose slots
    carry no part name, "Material__10": X Y). The probe stays under _LocalPlaceholder/_Probe (never cooked)."""
    # The FBX finds its images by their folder beside it ("images\pm0029_00_Body1.png"): the archive as it is.
    if CURRENT_ZIP[0]:
        probe_dir = os.path.join(WORK_DIR, key, "_probe")
        with zipfile.ZipFile(CURRENT_ZIP[0]) as archive:
            archive.extractall(probe_dir)
            # The same FBX extract() kept: the last one of the archive (Creature012 has a female and a male).
            members = [m for m in archive.namelist() if m.lower().endswith(".fbx")]
        fbx = os.path.join(probe_dir, members[-1]) if members else fbx
    if not fbx or not os.path.exists(fbx):
        return {}
    options = unreal.FbxImportUI()
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", True)
    options.set_editor_property("import_textures", True)
    options.set_editor_property("import_animations", False)
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.get_editor_property("static_mesh_import_data").set_editor_property("combine_meshes", True)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", fbx)
    task.set_editor_property("destination_path", f"{PROBE_DIR}/{key}")
    task.set_editor_property("destination_name", f"SM_{key}_Probe")
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    task.set_editor_property("options", options)
    asset_tools.import_asset_tasks([task])
    probe = load(f"{PROBE_DIR}/{key}/SM_{key}_Probe")
    found = {}
    if probe is None:
        return found
    for entry in probe.get_editor_property("static_materials"):
        material = entry.get_editor_property("material_interface")
        if material is None:
            continue
        if isinstance(material, unreal.MaterialInstance):
            textures = [v.get_editor_property("parameter_value") for v in material.get_editor_property("texture_parameter_values")]
        else:
            textures = list(mel.get_used_textures(material))
        for texture in [t for t in textures if t is not None]:
            role, part = classify(texture_stem(texture.get_name() + ".png"))
            if role == "color" and part:
                found[str(entry.get_editor_property("material_slot_name")).lower()] = part
                break
    return found


def build_materials(key, mesh, stats, wired, master, dest_dir):
    slots = [s for s in stats["material_slots"].split("|") if s]
    instances = []
    probed = None
    for index, slot in enumerate(slots):
        path = f"{dest_dir}/MI_{key}_{index}"
        instance = load(path) or asset_tools.create_asset(f"MI_{key}_{index}", dest_dir, unreal.MaterialInstanceConstant,
                                                         unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(instance, master)
        color = pick_part(slot, wired["color"])
        normal = pick_part(slot, wired["normal"])
        if color is None:
            if probed is None:
                probed = slot_textures(key, os.path.join(WORK_DIR, key, f"{key}.fbx"))
            color = probed.get(slot.lower()) if probed.get(slot.lower()) in wired["color"] else None
            if color and normal is None and color in wired["normal"]:
                normal = color
        emissive = pick_part(slot, wired["emissive"])
        if color:
            mel.set_material_instance_texture_parameter_value(instance, "BaseColor", wired["color"][color])
        else:
            warn(f"{key}: material slot '{slot}' has no base-color texture; it stays white")
        if normal:
            mel.set_material_instance_texture_parameter_value(instance, "Normal", wired["normal"][normal])
        glow = "none"
        if any(word in slot.lower() for word in HP_EMISSIVE_SLOTS):
            mel.set_material_instance_scalar_parameter_value(instance, "EmissiveFromBaseColor", 1.0)
            mel.set_material_instance_scalar_parameter_value(instance, "EmissiveStrength", FLAME_EMISSIVE_STRENGTH)
            mel.set_material_instance_scalar_parameter_value(instance, "VitalityEmissive", 1.0)
            glow = f"base color x {FLAME_EMISSIVE_STRENGTH:g}, follows HP"
        elif emissive:
            mel.set_material_instance_texture_parameter_value(instance, "Emissive", wired["emissive"][emissive])
            glow = f"{emissive} emissive"
        mel.update_material_instance(instance)
        eal.save_asset(path, only_if_is_dirty=False)
        report_lines.append(f"- slot {index} '{slot}' -> color {color or 'none'}, normal {normal or 'none'}, glow {glow}")
        instances.append(instance)

    # In C++: USkeletalMesh::Materials is transient behind a setter, and Python edits of it were lost (the S3 miss: the
    # instances were made but never reached the mesh).
    unreal.PTPlaceholderImportLibrary.set_skeletal_mesh_materials(mesh, instances)
    mesh_path = mesh.get_path_name().split(".")[0]
    eal.save_loaded_asset(mesh, only_if_is_dirty=False)

    # Checked on disk: the mesh package must name every instance.
    with open(package_file(mesh_path), "rb") as package:
        data = package.read()
    missing = [i for i in range(len(instances)) if f"MI_{key}_{i}".encode() not in data]
    if missing:
        raise StageFailed(f"{mesh_path}: the saved mesh does not reference MI_{key}_{missing} (materials not assigned)")
    report_lines.append(f"- mesh materials on disk: all {len(instances)} instances referenced")
    return instances


def build_shiny_materials(key, stats, wired, master, dest_dir):
    """One optional shiny instance per mesh slot. The returned array is empty when no slot has a rare colour."""
    slots = [s for s in stats["material_slots"].split("|") if s]
    instances = [None] * len(slots)
    shiny_count = 0
    for index, slot in enumerate(slots):
        color = pick_part(slot, wired["color"])
        if not color or color not in wired["shiny_color"]:
            continue
        path = f"{dest_dir}/MI_{key}_{index}_Shiny"
        instance = load(path) or asset_tools.create_asset(f"MI_{key}_{index}_Shiny", dest_dir,
                                                         unreal.MaterialInstanceConstant,
                                                         unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(instance, master)
        mel.set_material_instance_texture_parameter_value(instance, "BaseColor", wired["shiny_color"][color])
        normal = pick_part(slot, wired["normal"])
        emissive = pick_part(slot, wired["emissive"])
        shiny_emissive = pick_part(slot, wired["shiny_emissive"])
        if normal:
            mel.set_material_instance_texture_parameter_value(instance, "Normal", wired["normal"][normal])
        if any(word in slot.lower() for word in HP_EMISSIVE_SLOTS):
            mel.set_material_instance_scalar_parameter_value(instance, "EmissiveFromBaseColor", 1.0)
            mel.set_material_instance_scalar_parameter_value(instance, "EmissiveStrength", FLAME_EMISSIVE_STRENGTH)
            mel.set_material_instance_scalar_parameter_value(instance, "VitalityEmissive", 1.0)
        elif shiny_emissive:
            mel.set_material_instance_texture_parameter_value(instance, "Emissive", wired["shiny_emissive"][shiny_emissive])
        elif emissive:
            mel.set_material_instance_texture_parameter_value(instance, "Emissive", wired["emissive"][emissive])
        mel.update_material_instance(instance)
        eal.save_asset(path, only_if_is_dirty=False)
        instances[index] = instance
        shiny_count += 1
    report_lines.append(f"- shiny textures: {shiny_count} of {len(slots)} material slots")
    return instances if shiny_count else []


def find_imported_textures(key, dest_dir):
    """Finds the already-imported texture assets for PT_SHINY_ONLY without touching the source archives."""
    wired = {"color": {}, "normal": {}, "emissive": {}, "shiny_color": {}, "shiny_emissive": {}}
    prefix = f"T_{key}_"
    for asset_path in eal.list_assets(f"{dest_dir}/Textures", recursive=True, include_folder=False):
        texture = load(asset_path)
        name = texture.get_name() if texture else ""
        if not name.startswith(prefix):
            continue
        role, part = classify(name[len(prefix):])
        if part is not None and role in wired:
            wired[role][part] = texture
    return wired


# --- 5. Generated clips --------------------------------------------------------------------------------------------
def flat_forward(forward):
    return f"({forward[0]:.2f}, {forward[1]:.2f})" if forward else "unavailable"


def forward_axis(forward):
    axis = 0 if abs(forward[0]) > abs(forward[1]) else 1
    return ("+" if forward[axis] >= 0.0 else "-") + "XY"[axis]


def report_facing():
    if not facing_rows:
        return
    report_lines.extend(["", "## Pack facing check", "",
                         "| species | face forward | head-tail forward | yaw used |",
                         "|---|---|---|---|"])
    for key, face, head_tail, forward in facing_rows:
        yaw = -math.degrees(math.atan2(forward[1], forward[0]))
        report_lines.append(f"| {key} | {flat_forward(face)} | {flat_forward(head_tail)} | {yaw:.2f} deg |")
    axes = {forward_axis(forward) for _key, _face, _tail, forward in facing_rows}
    report_lines.append("")
    if len(axes) == 1:
        report_lines.append(f"All species agree on one selected forward axis: {next(iter(axes))}.")
    else:
        report_lines.append("Species do not all agree on one selected forward axis: " + ", ".join(sorted(axes)) + ".")
    unavailable = [key for key, face, _tail, _forward in facing_rows if face is None]
    if unavailable:
        report_lines.append("Face evidence unavailable or below 1% of mesh height: " + ", ".join(unavailable) + ".")
    changed = [key for key, _face, tail, forward in facing_rows
               if tail and sum(a * b for a, b in zip(tail, forward)) < 0.0]
    report_lines.append("Selected forward differs from unoverridden head-tail by more than 90 degrees: "
                        + (", ".join(changed) if changed else "none") + ".")
    if len(facing_rows) != len(SPECIES):
        report_lines.append("Pack check incomplete: not every species was processed.")


class Rig:
    """The skeleton's reference pose, the mapped bones and the body axes (from the bones, not from the file)."""

    def __init__(self, skeleton, height, mesh=None):
        pose = unreal.AnimPoseExtensions.get_reference_pose(skeleton)
        self.names = [str(n) for n in unreal.AnimPoseExtensions.get_bone_names(pose)]
        self.local = {n: unreal.AnimPoseExtensions.get_ref_bone_pose(pose, n, unreal.AnimPoseSpaces.LOCAL) for n in self.names}
        self.world = {n: unreal.AnimPoseExtensions.get_ref_bone_pose(pose, n, unreal.AnimPoseSpaces.WORLD) for n in self.names}
        self.root = self.names[0]
        self.height = height
        self.parents = {}
        if mesh is not None:
            component = unreal.SkeletalMeshComponent()
            component.set_skeletal_mesh_asset(mesh)
            self.parents = {n: str(component.get_parent_bone(n)) for n in self.names}
        self.vine_roots = set()
        heights = [self.world[n].translation.z for n in self.names]
        self.ref_lowest, self.ref_highest = min(heights), max(heights)
        self.bones = self.map_bones()
        self.up = (0.0, 0.0, 1.0)
        self.forward = self.find_forward()
        self.side = v_norm(v_cross(self.up, self.forward))
        self.arm_rest = {group: self.find_arm_rest(group) for group in ("left_arm", "right_arm")}
        self.arm_pitch = {group: self.find_arm_pitch(group) for group in self.arm_rest}
        # Long horizontal appendages magnify a torso tilt even when their own bones stay at rest.
        span = max(max(getattr(self.world[n].translation, a) for n in self.names) -
                   min(getattr(self.world[n].translation, a) for n in self.names) for a in ("x", "y"))
        self.bend_share = min(1.0, LEVER_BEND_SHARE * height / span) if span > LEVER_SPAN_RATIO * height else 1.0

    def pick(self, pattern):
        # The X Y pack numbers its bones ("033-Tail"): the number is not part of the name.
        return sorted(n for n in self.names if re.fullmatch(pattern, re.sub(r"^\d+-", "", n)))

    def map_bones(self):
        bones = {
            # Two naming styles: the pack's snake case, and CamelCase with L/R (27/10: Creature104); a second pair of arms
            # (left_a_arm, left_b_arm: Creature068) moves with the first.
            "waist": self.pick(r"waist|Waist"),
            "spine": self.pick(r"spine(?:_\d+)?|Spine\d*"),
            "neck": self.pick(r"neck_\d+|Neck")[:3],
            "head": self.pick(r"head(?:_\d+)?|Head"),
            "left_leg": self.pick(r"left_leg_01|LLeg|LUpLeg"),
            "right_leg": self.pick(r"right_leg_01|RLeg|RUpLeg"),
            "left_arm": self.pick(r"left_(?:[ab]_)?arm_01|LArm"),
            "right_arm": self.pick(r"right_(?:[ab]_)?arm_01|RArm"),
            # The whole chain in hierarchy order (2026-10-14: the tip of a long tail stayed stiff with only three).
            "tail": [n for n in self.names if "tail" in n.lower() and not n.lower().endswith("_end")],
            # A wing is every bone of its chains: the roots (..._01) first, then the rest (they follow, smaller).
            "left_wing": self.wing_chain("left"),
            "right_wing": self.wing_chain("right"),
            "jaw": self.pick(r"(lower_)?jaw"),
            "left_vine": self.attack_vines("left"),
            "right_vine": self.attack_vines("right"),
        }
        for bone_list in bones.values():
            if self.root in bone_list:
                bone_list.remove(self.root)  # the root never gets keys (in place)
        return bones

    def wing_chain(self, side):
        roots = [n for n in self.names if re.fullmatch(rf"{side}_wing(?:_[a-z])?(?:_01)?", n)]
        rest = [n for n in self.names if re.fullmatch(rf"{side}_wing\w*_0[2-9]", n)]
        return roots + rest

    def attack_vines(self, side):
        result = []
        for root in self.pick(rf"{side}_(?:feeler|vine|whip)(?:_[a-z])?_01"):
            prefix = root[:-2]
            chain = self.pick(re.escape(prefix) + r"\d+")
            ancestors, parent = [], self.parents.get(root)
            while parent in self.world and parent not in ancestors:
                ancestors.append(parent)
                parent = self.parents.get(parent)
            length = sum((self.world[b].translation - self.world[a].translation).length()
                         for a, b in zip(chain, chain[1:]))
            # Head-mounted whiskers/antennae and short bulb leaves are permanent body parts.
            # A retractable attack chain is long and starts on the bulb/back, never the head.
            attachment = next((n for n in ancestors if re.search(
                r"head|jaw|mouth|nose|spine|waist|hips|bulb|flower|back", n)), "")
            body = bool(re.search(r"bulb|flower|spine|waist|back", attachment))
            head = any(re.search(r"head|jaw|mouth|nose", n) for n in ancestors)
            attack = body and not head and len(chain) >= 4 and length >= 0.5 * self.height
            log(f"appendage {root}: bones={len(chain)}, length/height={length/self.height:.3f}, "
                f"parents={ancestors}, attack_vine={attack}")
            if attack:
                self.vine_roots.add(root)
                result.extend(chain)
        return result

    def find_forward(self):
        self.face_forward = None
        self.head_tail_forward = None
        head = self.bones["head"] or self.bones["spine"]
        tail = self.bones["tail"] or self.bones["waist"]
        if head and tail:
            h = as_tuple_v(self.world[head[0]].translation)
            t = as_tuple_v(self.world[tail[0]].translation)
            flat = (h[0] - t[0], h[1] - t[1], 0.0)
            if math.hypot(flat[0], flat[1]) > 1e-3:
                self.head_tail_forward = v_norm(flat)
        # Upright heads and long or coiled tails can point backwards; facial bones locate the front directly.
        face = [n for n in self.names if any(word in n.lower() for word in
                ("eye", "jaw", "mouth", "beak", "nose", "snout", "tongue", "mandible"))]
        if self.bones["head"] and face:
            h = as_tuple_v(self.world[self.bones["head"][0]].translation)
            mean = [sum(as_tuple_v(self.world[n].translation)[axis] for n in face) / len(face) for axis in (0, 1)]
            flat = (mean[0] - h[0], mean[1] - h[1], 0.0)
            if math.hypot(flat[0], flat[1]) >= max(0.01 * self.height, 1e-3):
                self.face_forward = v_norm(flat)
        if self.face_forward and self.head_tail_forward:
            if sum(a * b for a, b in zip(self.face_forward, self.head_tail_forward)) < 0.0:
                message = (f"WARNING facing: face says {flat_forward(self.face_forward)}, "
                           f"head-tail says {flat_forward(self.head_tail_forward)}")
                unreal.log_warning(f"[PT] {message}")
                report_lines.append(f"- {message}")
        # Every model of the pack faces +Y in its bind pose (checked in the game 26/10: Creature069 walks face first). The
        # face and head-tail guesses only warn: they turned Creature003 and Creature017 (face) and Creature069 (head-tail) around.
        return PACK_FORWARD

    def wing_fold_sign(self, group):
        """Choose the turn toward the back from the bind wing, independent of side-name conventions."""
        bones = self.bones[group]
        for root in bones:
            children = [n for n in bones if self.parents.get(n) == root]
            if children:
                direction = as_tuple_v(self.world[children[0]].translation - self.world[root].translation)
                toward_front = sum(a * b for a, b in zip(v_cross(self.up, direction), self.forward))
                sign = -1.0 if toward_front > 0.0 else 1.0
                log(f"{group} fold: bind direction {direction}, back turn sign {sign}")
                return sign
        return 1.0 if group == "left_wing" else -1.0

    def find_arm_rest(self, group):
        """The roll (degrees, around the forward axis) that takes the upper arm from the bind pose to hanging
        ARM_REST_BELOW_DEGREES below the horizontal. 0 when the arm has no child to aim with or already hangs."""
        bones = self.bones[group]
        if not bones:
            return 0.0
        upper = bones[0]
        prefix = upper[:-2]  # left_arm_01 -> left_arm_
        child = f"{prefix}02" if f"{prefix}02" in self.world else None
        if not child:
            return 0.0
        a = as_tuple_v(self.world[upper].translation)
        b = as_tuple_v(self.world[child].translation)
        d = v_norm((b[0] - a[0], b[1] - a[1], b[2] - a[2]))
        elevation = math.degrees(math.asin(max(-1.0, min(1.0, d[2]))))
        wanted = -ARM_REST_BELOW_DEGREES
        if elevation <= wanted + 5.0:
            return 0.0
        # A positive turn about forward moves d along forward x d: pick the sign that lowers it.
        lowers = v_cross(self.forward, d)[2] < 0.0
        amount = math.degrees(math.atan2(d[2], abs(d[0]))) - wanted
        return amount if lowers else -amount

    def find_arm_pitch(self, group):
        # A forward-pointing upper arm needs pitch as well as roll to hang down.
        if not self.arm_rest[group]:
            return 0.0
        upper = self.bones[group][0]
        child = f"{upper[:-2]}02"
        a, b = self.world[upper].translation, self.world[child].translation
        d = q_rotate(q_axis_angle(self.forward, self.arm_rest[group]), (b.x-a.x, b.y-a.y, b.z-a.z))
        return math.degrees(math.atan2(d[1], -d[2])) - ARM_REST_FORWARD_DEGREES

    def parent_world_rotation(self, bone):
        # world = parent world * local, so parent world = world * inverse(local)
        return q_mul(as_tuple_q(self.world[bone].rotation), q_inv(as_tuple_q(self.local[bone].rotation)))

    def parent_world_scale(self, bone):
        """How much the parent's space is scaled in component space (x100 for these meter skeletons)."""
        world = self.world[bone].scale3d.x
        local = self.local[bone].scale3d.x or 1.0
        return (world / local) or 1.0


def axis_of(rig, name):
    return {"pitch": rig.side, "roll": rig.forward, "yaw": rig.up}[name]


def wave(t, cycles=1.0, offset=0.0):
    return math.sin(2.0 * math.pi * (t * cycles + offset))


def lift(t, cycles=1.0, offset=0.0):
    """A wave that only goes up (0..1, smooth): the waist rises and settles, it never sinks the feet into the floor."""
    return 0.5 - 0.5 * math.cos(2.0 * math.pi * (t * cycles + offset))


def ease(t):
    t = min(max(t, 0.0), 1.0)
    return t * t * (3.0 - 2.0 * t)


def serpent_rotations(rig, clip, t, seconds, group, index):
    """A lying serpent's rotations for one bone (body axes of the standing reference; see SERPENTS)."""
    slither = clip in ("Walk", "Run")
    resting = clip in ("Idle", "BattleIdle") or clip.startswith("IdleBreak")
    fainted = clip.startswith("Faint")
    amplitude = 0.0 if fainted else 16.0 if clip == "Run" else 12.0 if slither else 4.0 if resting else 6.0
    cycles = max(1, round(seconds * (2.0 if slither else 0.8)))
    if group == "waist":
        # Laid down: the spine (up) turns onto the body's forward, the tail (down) behind it.
        return [("pitch", 90.0)]
    if group == "tail":
        position = -(index + 1)
    else:
        position = index + 1
    # After the lay-down the reference forward axis is the ground's normal: a roll is a sideways bend.
    rotations = [("roll", amplitude * wave(t, cycles, -position * 0.09))]
    if group in ("spine", "neck", "head") and not fainted:
        front = rig.bones["spine"][-3:] + rig.bones["neck"] + rig.bones["head"]
        bone = rig.bones[group][index] if index < len(rig.bones[group]) else None
        strike = bump(t, 0.35, 0.4) if (clip.startswith("Move_") or clip in ("PhysicalMove", "SpecialMove")) else 0.0
        lift = SERPENT_LIFT * (1.0 - 0.6 * strike)
        if bone in front:
            rotations.append(("pitch", lift / max(1, len(front) - len(rig.bones["head"]))))
        if group == "head":
            rotations.append(("pitch", -lift * SERPENT_HEAD_LEVEL))
    return rotations


def bump(t, rise=0.3, fall=0.3):
    """0 -> 1 -> 0 over a one-shot clip, eased in over `rise` and out over the last `fall` (smooth start and end)."""
    if t < rise:
        return ease(t / rise)
    if t > 1.0 - fall:
        return ease((1.0 - t) / fall)
    return 1.0


def tail(amplitude, t, cycles=1.0):
    """The tail as a chain: each bone swings a little more and a little later than the one before it (a long chain
    shares the same total bend)."""
    share = 3.0 / max(TAIL_COUNT[0], 3)
    return lambda index: [("yaw", amplitude * share * (0.6 + 0.4 * min(index, 2)) * wave(t, cycles, -0.12 * index))]


def vine(t, side, out, crack):
    """A vine as a whip: raised and spread (out), then cracked forward (crack), the wave running down the chain."""
    spread = 18.0 if side == "left" else -18.0
    def rotations(index):
        delay = 0.035 * index
        lifted = out * (1.0 - seg(t - delay, 0.75, 0.95))
        whip = seg(t - delay, 0.35, 0.55) * (1.0 - seg(t - delay, 0.7, 0.9))
        return [("pitch", -9.0 * lifted + 13.0 * whip * crack), ("yaw", spread * lifted if index == 0 else 0.0)]
    return rotations


def fish_motion(clip, t):
    """A fish on dry ground (Creature129): it flops, the body curling side to side between small hops."""
    flops = {"Idle": (1.0, 0.6), "BattleIdle": (2.0, 0.8), "Walk": (2.0, 1.0), "Run": (3.0, 1.2)}
    cycles, size = flops[clip]
    curl = wave(t, cycles)
    hop = abs(math.sin(math.pi * t * cycles * 2.0))
    return {"head": [("yaw", 28.0 * size * curl), ("pitch", -10.0 * size * hop)], "waist": [("roll", 18.0 * size * curl)],
            "tail": lambda index: [("yaw", -22.0 * size * wave(t, cycles, 0.08 * index)), ("pitch", -8.0 * size * hop)],
            "left_arm": [("roll", 25.0 * wave(t, cycles * 2.0))], "right_arm": [("roll", -25.0 * wave(t, cycles * 2.0))],
            "jaw": [("pitch", 15.0 * hop)]}, 0.06 * size * hop


def family_motion(family, t):
    """One clip per move animation family (docs/gdd/animacoes-criaturas-proposta.md), on any body: a group the rig
    doesn't have is skipped."""
    if family == "ClawSwipe":
        back = seg(t, 0.7, 1.0)
        k, strike = seg(t, 0.0, 0.35) * (1.0 - back), seg(t, 0.35, 0.55) * (1.0 - back)
        return {"right_arm": [("pitch", -100.0 * k), ("yaw", 40.0 * k - 90.0 * strike)], "left_arm": [("pitch", -25.0 * k)],
                "spine": [("yaw", 15.0 * k - 30.0 * strike), ("pitch", 10.0 * strike)], "head": [("yaw", -10.0 * strike)],
                "tail": tail(12.0 * k, t, 1.5), "left_wing": [("roll", 20.0 * k)], "right_wing": [("roll", -20.0 * k)]}, 0.0
    if family == "SpitProjectile":
        back = seg(t, 0.0, 0.4) * (1.0 - seg(t, 0.45, 0.55))
        thrust = seg(t, 0.45, 0.6) * (1.0 - seg(t, 0.75, 1.0))
        return {"head": [("pitch", -25.0 * back + 20.0 * thrust)], "neck": [("pitch", -10.0 * back + 10.0 * thrust)],
                "spine": [("pitch", -12.0 * back + 12.0 * thrust)], "jaw": [("pitch", 8.0 * back + 28.0 * thrust)],
                "left_arm": [("pitch", -20.0 * back)], "right_arm": [("pitch", -20.0 * back)],
                "left_wing": [("roll", 20.0 * back)], "right_wing": [("roll", -20.0 * back)], "tail": tail(10.0 * back, t)}, 0.0
    if family == "AreaVortex":
        e = bump(t, 0.2, 0.25)
        spin = wave(t, 2.0)
        return {"spine": [("yaw", 25.0 * spin * e), ("pitch", -10.0 * e)], "waist": [("yaw", 10.0 * spin * e)],
                "head": [("pitch", -25.0 * e)], "jaw": [("pitch", 25.0 * e)], "left_arm": [("pitch", -60.0 * e)],
                "right_arm": [("pitch", -60.0 * e)], "left_wing": [("roll", 35.0 * e * lift(t, 2.0))],
                "right_wing": [("roll", -35.0 * e * lift(t, 2.0))], "tail": tail(22.0 * e, t, 2.0)}, 0.01 * e
    if family == "Rest":
        e = bump(t, 0.3, 0.25)
        return {"left_leg": [("pitch", -28.0 * e)], "right_leg": [("pitch", -28.0 * e)], "spine": [("pitch", 15.0 * e + 2.0 * e * wave(t, 2.0))],
                "head": [("pitch", 30.0 * e)], "left_arm": [("pitch", -20.0 * e)], "right_arm": [("pitch", -20.0 * e)],
                "left_wing": [("roll", -8.0 * e)], "right_wing": [("roll", 8.0 * e)], "tail": tail(4.0 * e, t)}, -0.03 * e
    if family == "Tackle":
        crouch = seg(t, 0.0, 0.3) * (1.0 - seg(t, 0.3, 0.45))
        lunge = seg(t, 0.3, 0.45) * (1.0 - seg(t, 0.65, 1.0))
        return {"left_leg": [("pitch", 30.0 * lunge - 20.0 * crouch)], "right_leg": [("pitch", 30.0 * lunge - 20.0 * crouch)],
                "spine": [("pitch", 10.0 * crouch + 28.0 * lunge)], "head": [("pitch", -10.0 * crouch + 15.0 * lunge)],
                "left_arm": [("pitch", -30.0 * lunge)], "right_arm": [("pitch", -30.0 * lunge)],
                "left_wing": [("roll", -15.0 * lunge)], "right_wing": [("roll", 15.0 * lunge)],
                "tail": tail(14.0 * lunge, t, 1.5)}, -0.01 * crouch + 0.05 * lunge
    if family == "VineLash":
        out = seg(t, 0.0, 0.25)
        crack = 1.0
        return {"left_vine": vine(t, "left", out, crack), "right_vine": vine(t, "right", out, crack),
                "head": [("pitch", 10.0 * seg(t, 0.35, 0.55) * (1.0 - seg(t, 0.7, 1.0)))],
                "spine": [("pitch", 8.0 * seg(t, 0.35, 0.55) * (1.0 - seg(t, 0.7, 1.0)))],
                "right_arm": [("pitch", -60.0 * bump(t, 0.3, 0.3))], "tail": tail(8.0 * out, t)}, 0.0
    if family == "Powder":
        e = bump(t, 0.2, 0.25)
        shake = wave(t, 6.0)
        return {"spine": [("roll", 10.0 * e * shake)], "waist": [("roll", 4.0 * e * shake)], "head": [("pitch", -15.0 * e)],
                "jaw": [("pitch", 15.0 * e)], "left_vine": lambda index: [("pitch", -5.0 * e)],
                "right_vine": lambda index: [("pitch", -5.0 * e)], "left_wing": [("roll", 25.0 * e * lift(t, 4.0))],
                "right_wing": [("roll", -25.0 * e * lift(t, 4.0))], "tail": tail(10.0 * e, t, 3.0)}, 0.005 * e
    if family == "SelfBuff":
        e = bump(t, 0.25, 0.25)
        return {"spine": [("pitch", -15.0 * e)], "head": [("pitch", -20.0 * e)],
                "left_wing": [("roll", 55.0 * e + 8.0 * e * wave(t, 3.0))], "right_wing": [("roll", -55.0 * e - 8.0 * e * wave(t, 3.0))],
                "left_arm": [("pitch", -60.0 * e)], "right_arm": [("pitch", -60.0 * e)], "tail": tail(15.0 * e, t, 2.0)}, 0.04 * e
    if family == "Song":
        e = bump(t, 0.2, 0.2)
        sway = wave(t, 2.0)
        return {"head": [("yaw", 18.0 * sway * e), ("roll", 10.0 * sway * e), ("pitch", -15.0 * e)],
                "jaw": [("pitch", 20.0 * e * lift(t, 4.0))], "spine": [("roll", 6.0 * sway * e)],
                "left_wing": [("roll", 15.0 * e * lift(t, 2.0))], "right_wing": [("roll", -15.0 * e * lift(t, 2.0))],
                "left_arm": [("pitch", -30.0 * e * lift(t, 2.0))], "right_arm": [("pitch", -30.0 * e * lift(t, 2.0, 0.5))],
                "tail": tail(10.0 * e, t, 2.0)}, 0.0
    if family in ("WindCast", "WingStrike"):
        e = bump(t, 0.15, 0.2)
        flap = wave(t, 3.0)
        return {"left_wing": [("roll", (35.0 + 35.0 * flap) * e)], "right_wing": [("roll", -(35.0 + 35.0 * flap) * e)],
                "left_arm": [("pitch", (-60.0 + 25.0 * flap) * e)], "right_arm": [("pitch", (-60.0 + 25.0 * flap) * e)],
                "spine": [("pitch", -10.0 * e)], "head": [("pitch", -10.0 * e)], "tail": tail(8.0 * e, t, 3.0)}, 0.03 * e * lift(t, 3.0)
    raise StageFailed(f"no motion for move family {family}")


# Set per rig by build_clips: the body plan ("biped", "bird", "fish") and the chain sizes (2026-10-14).
PLAN = ["biped"]
# Serpents modelled standing straight up (spine up, tail down: 28/10, they stood like a stick): the clips lay the body
# along the ground, the head raised, a sideways wave through spine and tail. Local list (placeholders only).
SERPENTS = {"Creature023", "Creature024", "Creature336", "Creature147", "Creature148"}
SERPENT = [False]
SERPENT_LIFT = 85.0          # degrees the front of the body rises, spread over the last spine bones, the neck and the head
SERPENT_HEAD_LEVEL = 0.5    # share of the lift the head turns back down (the face looks ahead, not at the sky)
SERPENT_THICKNESS = 0.045    # the lying body's middle above the floor, in the model's (standing) height
TAIL_COUNT = [3]
WING_ROOTS = [1]
# Each move animation family (moves.csv anim_family) -> clip seconds. A species gets the ones its moves use.
FAMILY_SECONDS = {"ClawSwipe": 0.7, "SpitProjectile": 0.8, "AreaVortex": 1.1, "Rest": 1.4, "Tackle": 0.8,
                  "VineLash": 1.0, "Powder": 1.2, "SelfBuff": 1.0, "Song": 1.2, "WindCast": 1.0,
                  "WingStrike": 0.8}


def seg(t, start, end):
    """0 before start, eased 0 -> 1 between start and end, 1 after."""
    return ease((t - start) / (end - start)) if end > start else (1.0 if t >= end else 0.0)


def faint_pose(k):
    """Falls forward onto the belly; four-legged bodies fold down, and every frame is fitted to the floor."""
    rotations = {"waist": [("pitch", 70.0 * k)], "spine": [("pitch", 10.0 * k)], "head": [("pitch", -25.0 * k)],
                 # The tail turns back against the fall, so a long tail lies on the ground instead of rising like a lever.
                 "tail": lambda index: [("pitch", -60.0 * k if index == 0 else -5.0 * k)],
                 "left_arm": [("pitch", -40.0 * k)], "right_arm": [("pitch", -40.0 * k)],
                 "left_wing": [("roll", 10.0 * k)], "right_wing": [("roll", -10.0 * k)]}
    if PLAN[0] == "quad":
        # Four-legged bodies fold their legs instead of tipping long back-mounted appendages over the head.
        rotations["waist"] = [("pitch", QUAD_FAINT_PITCH * k)]
        rotations["left_leg"] = rotations["right_leg"] = [("pitch", -22.0 * k)]
        rotations["tail"] = [("pitch", -QUAD_FAINT_PITCH * k)]
        return rotations, -QUAD_FAINT_DROP * k
    if PLAN[0] == "bird":
        rotations["waist"] = [("pitch", BIRD_FAINT_PITCH * k)]
    return rotations, -0.25 * k


def motion(clip, t):
    """Bone group -> [(axis, degrees)] (or index -> [...] for a chain), and the waist's vertical offset as a fraction of
    the body height. Angles are body-relative; offsets scale with the height (amplitude proportional to the model)."""
    if PLAN[0] == "cocoon":
        return cocoon_motion(clip, t)
    if PLAN[0] == "crawler":
        return crawler_motion(clip, t)
    if PLAN[0] == "plant":
        groups, drop = base_motion(clip, t) if not clip.startswith("Move_") else family_motion(clip[5:], t)
        # A standing bell jabs from the mouth; a leg-driven tackle would swing its long overhead vine upward.
        groups["spine"] = [(a, max(-PLANT_SPINE_PITCH, min(PLANT_SPINE_PITCH, d)) if a == "pitch" else d)
                           for a, d in groups.get("spine", [])]
        return groups, drop
    if clip.startswith("Move_"):
        groups, drop = family_motion(clip[len("Move_"):], t)
        return quad_adjust(groups, drop) if PLAN[0] == "quad" else (groups, drop)
    if PLAN[0] == "fish" and clip in ("Idle", "BattleIdle", "Walk", "Run"):
        return fish_motion(clip, t)
    groups, drop = base_motion(clip, t)
    if PLAN[0] == "quad":
        return quad_adjust(groups, drop)
    if PLAN[0] == "bird" and clip in ("Idle", "BattleIdle", "Walk", "Run"):
        for leg in ("left_leg", "right_leg"):  # short bird legs take shorter steps (the toes stayed on the floor)
            if leg in groups and not callable(groups[leg]):
                groups[leg] = [(axis, degrees * 0.6) for axis, degrees in groups[leg]]
    return groups, drop


def crawler_motion(clip, t):
    # A low segmented body bends sideways; upright bowing rolls feet and face off the ground.
    groups, drop = base_motion(clip, t) if not clip.startswith("Move_") else family_motion(clip[5:], t)
    def sideways(rotations):
        return [("yaw" if a in ("pitch", "roll") else a, d / CHAIN_REFERENCE_BONES) for a, d in rotations]
    groups = {g: (lambda i, value=v: sideways(value(i))) if callable(v) else sideways(v) for g, v in groups.items()}
    if clip == "IdleBreak_Hop":
        groups["waist"] = [("yaw", CRAWLER_HOP_TURN * bump(t))]
    return groups, max(0.0, drop) * CRAWLER_HOP_SHARE


def cocoon_motion(clip, t):
    # A limbless shell acts from its waist; missing arm and head groups must not leave empty clips.
    active = bump(t) if clip not in ("Idle", "BattleIdle", "Walk", "Run", "FaintLoop") else 1.0
    sway = COCOON_SWAY_DEGREES * wave(t) * active
    hop = COCOON_HOP_HEIGHT * lift(t) if clip in ("Happy", "IdleBreak_Hop") else 0.0
    if clip == "Hit":
        sway = COCOON_HIT_DEGREES * bump(t, 0.15, 0.6)
    if clip in ("Faint", "FaintLoop"):
        sway = COCOON_HIT_DEGREES * (ease(t) if clip == "Faint" else 1.0)
    return {"waist": [("roll", sway), ("yaw", COCOON_SWAY_DEGREES * active * lift(t))]}, hop


def quad_adjust(groups, drop):
    """A body on four legs (Creature001): its "arms" are front legs, so they only swing like legs; the spine and the head
    never bow forward into the floor, and the body sinks less."""
    def clamp(group, axis, low, high):
        value = groups.get(group)
        if value is None or callable(value):
            return
        groups[group] = [(a, max(low, min(high, d)) if a == axis else d) for a, d in value]
    for group in ("left_arm", "right_arm"):
        clamp(group, "pitch", -25.0, 25.0)
        clamp(group, "yaw", -10.0, 10.0)
    for group in ("left_leg", "right_leg"):
        clamp(group, "pitch", -22.0, 22.0)
    clamp("spine", "pitch", -20.0, 4.0)
    clamp("spine", "roll", -3.0, 3.0)
    clamp("waist", "roll", -2.0, 2.0)
    clamp("head", "pitch", -25.0, 6.0)
    return groups, max(drop, -0.02)


def base_motion(clip, t):
    if clip == "Idle":
        return {"spine": [("pitch", 2.0 * wave(t))], "head": [("pitch", -1.5 * wave(t)), ("yaw", 3.0 * wave(t, 0.5))],
                "tail": tail(6.0, t), "left_arm": [("pitch", 4.0 * wave(t, 1.0, 0.1))], "right_arm": [("pitch", 4.0 * wave(t, 1.0, 0.35))],
                "left_wing": [("roll", 3.0 * wave(t))], "right_wing": [("roll", -3.0 * wave(t))]}, 0.006 * lift(t)
    if clip == "BattleIdle":
        return {"spine": [("pitch", 12.0 + 2.0 * wave(t))], "head": [("pitch", -10.0)], "left_arm": [("pitch", 20.0 + 4.0 * wave(t))],
                "right_arm": [("pitch", 20.0 + 4.0 * wave(t, 1.0, 0.25))], "tail": tail(10.0, t, 2.0),
                "left_wing": [("roll", 12.0 + 4.0 * wave(t))], "right_wing": [("roll", -12.0 - 4.0 * wave(t))]}, 0.01 * lift(t, 2.0)
    if clip in ("Walk", "Run"):
        # Arms swing against the legs (block 5: they hang by the body now, so the swing reads as walking).
        legs, arms, lean, bob, flap = (25.0, 25.0, 3.0, 0.015, 6.0) if clip == "Walk" else (40.0, 40.0, 10.0, 0.035, 12.0)
        return {"left_leg": [("pitch", legs * wave(t))], "right_leg": [("pitch", -legs * wave(t))],
                "left_arm": [("pitch", -arms * wave(t))], "right_arm": [("pitch", arms * wave(t))],
                "waist": [("roll", 3.0 * wave(t))], "spine": [("pitch", lean), ("roll", -2.0 * wave(t))],
                "head": [("roll", 2.0 * wave(t))], "tail": tail(12.0, t),
                "left_wing": [("roll", flap * wave(t, 2.0))], "right_wing": [("roll", -flap * wave(t, 2.0))]}, bob * lift(t, 2.0)
    if clip == "PhysicalMove":
        e = bump(t, 0.35, 0.4)
        return {"spine": [("pitch", 25.0 * e)], "head": [("pitch", 10.0 * e)], "left_arm": [("pitch", -40.0 * e)],
                "right_arm": [("pitch", -40.0 * e)], "tail": tail(15.0 * e, t), "left_wing": [("roll", 20.0 * e)],
                "right_wing": [("roll", -20.0 * e)]}, 0.0
    if clip == "SpecialMove":
        back, forth = bump(min(t * 2.0, 1.0)), bump(max(t * 2.0 - 1.0, 0.0))
        return {"head": [("pitch", -30.0 * back + 20.0 * forth)], "spine": [("pitch", -15.0 * back + 10.0 * forth)],
                "left_wing": [("roll", 30.0 * back)], "right_wing": [("roll", -30.0 * back)], "tail": tail(10.0 * back, t)}, 0.0
    if clip == "Hit":
        e = bump(t, 0.15, 0.6)
        return {"spine": [("pitch", -18.0 * e)], "head": [("pitch", -15.0 * e)], "tail": tail(8.0 * e, t, 2.0)}, 0.0
    if clip == "Faint":
        return faint_pose(ease(t))
    if clip == "FaintLoop":
        rotations, drop = faint_pose(1.0)
        rotations["spine"] = [("pitch", 10.0 + 1.0 * wave(t))]
        return rotations, drop
    if clip == "Happy":
        e = bump(t, 0.2, 0.3)
        return {"left_arm": [("pitch", -60.0 * e)], "right_arm": [("pitch", -60.0 * e)], "tail": tail(25.0 * e, t, 2.0),
                "head": [("pitch", -10.0 * e)], "left_wing": [("roll", 25.0 * e * lift(t, 3.0))],
                "right_wing": [("roll", -25.0 * e * lift(t, 3.0))]}, 0.08 * math.sin(math.pi * t)
    # Idle breaks (picked locally now and then while idle).
    if clip == "IdleBreak_LookAround":
        e = bump(t, 0.15, 0.15)
        return {"head": [("yaw", 40.0 * wave(t) * e), ("pitch", -8.0 * e)], "neck": [("yaw", 12.0 * wave(t) * e)],
                "spine": [("yaw", 6.0 * wave(t) * e)], "tail": tail(6.0, t, 1.5)}, 0.0
    if clip == "IdleBreak_Stretch":
        e = bump(t, 0.35, 0.35)
        return {"spine": [("pitch", -15.0 * e)], "head": [("pitch", -15.0 * e)], "left_arm": [("pitch", -70.0 * e)],
                "right_arm": [("pitch", -70.0 * e)], "left_wing": [("roll", 35.0 * e)], "right_wing": [("roll", -35.0 * e)],
                "tail": tail(8.0 * e, t)}, 0.01 * e
    if clip == "IdleBreak_Sit":
        e = bump(t, 0.25, 0.25)
        # The legs fold forward (the feet rise) while the waist sinks a little: the feet stay above the floor.
        return {"left_leg": [("pitch", -60.0 * e)], "right_leg": [("pitch", -60.0 * e)], "spine": [("pitch", -10.0 * e)],
                "head": [("pitch", 5.0 * e)], "tail": tail(5.0, t)}, -0.12 * e
    if clip == "IdleBreak_Scratch":
        e = bump(t, 0.2, 0.2)
        return {"right_arm": [("pitch", -95.0 * e + 12.0 * e * wave(t, 5.0))], "head": [("roll", 15.0 * e), ("yaw", -10.0 * e)],
                "spine": [("roll", 5.0 * e)], "tail": tail(4.0, t)}, 0.0
    if clip == "IdleBreak_Wave":
        e = bump(t, 0.2, 0.25)
        # One arm up in front, waving side to side.
        return {"right_arm": [("pitch", -110.0 * e), ("yaw", 25.0 * e * wave(t, 3.0))], "head": [("yaw", -10.0 * e), ("roll", 6.0 * e)],
                "spine": [("roll", -4.0 * e)], "tail": tail(8.0, t, 2.0)}, 0.0
    if clip == "IdleBreak_TailWag":
        e = bump(t, 0.15, 0.2)
        return {"tail": tail(30.0 * e, t, 3.0), "waist": [("yaw", 5.0 * e * wave(t, 3.0))], "head": [("roll", 5.0 * e * wave(t, 1.5))],
                "spine": [("pitch", -4.0 * e)]}, 0.005 * e
    if clip == "IdleBreak_Hop":
        # A small hop in place: crouch, up, land (the rise gate allows RISE_LIMIT; the floor gate keeps the feet up).
        up = math.sin(math.pi * min(max((t - 0.25) / 0.5, 0.0), 1.0))
        crouch = bump(t, 0.12, 0.12) * (1.0 - up)
        return {"left_leg": [("pitch", -20.0 * crouch)], "right_leg": [("pitch", -20.0 * crouch)],
                "left_arm": [("pitch", -30.0 * up)], "right_arm": [("pitch", -30.0 * up)], "spine": [("pitch", 6.0 * crouch)],
                "tail": tail(10.0 * up, t, 2.0)}, 0.12 * up
    if clip == "IdleBreak_Shake":
        e = bump(t, 0.1, 0.2)
        return {"spine": [("roll", 10.0 * e * wave(t, 6.0))], "head": [("roll", -12.0 * e * wave(t, 6.0, 0.1))],
                "waist": [("roll", 4.0 * e * wave(t, 6.0))], "left_arm": [("roll", 8.0 * e * wave(t, 6.0))],
                "right_arm": [("roll", -8.0 * e * wave(t, 6.0))], "tail": tail(12.0 * e, t, 6.0)}, 0.004 * e
    if clip == "IdleBreak_Roar":
        e = bump(t, 0.25, 0.3)
        return {"head": [("pitch", -35.0 * e)], "neck": [("pitch", -12.0 * e)], "spine": [("pitch", -15.0 * e)],
                "left_wing": [("roll", 40.0 * e)], "right_wing": [("roll", -40.0 * e)],
                "left_arm": [("pitch", -25.0 * e)], "right_arm": [("pitch", -25.0 * e)], "tail": tail(18.0 * e, t, 3.0)}, 0.02 * e
    raise StageFailed(f"no motion for clip {clip}")


def idle_breaks_for(rig):
    """The idle breaks of a rig: the common ones, plus a roar for winged rigs (local list: placeholders only)."""
    breaks = list(IDLE_BREAKS)
    if rig.bones["left_wing"] or rig.bones["right_wing"]:
        breaks.append(("IdleBreak_Roar", 2.5))
    return breaks


def keyed_bones(rig):
    return sorted({bone for group in rig.bones.values() for bone in group})


def bone_key(rig, bone, rotations, drop):
    """One key for a bone: the reference local transform with the rotations (body axes) and the waist drop applied."""
    ref = rig.local[bone]
    rotation = as_tuple_q(ref.rotation)
    parent = rig.parent_world_rotation(bone)
    for axis_name, degrees in rotations:
        local_axis = q_rotate(q_inv(parent), axis_of(rig, axis_name))
        rotation = q_mul(q_axis_angle(v_norm(local_axis), degrees), rotation)
    translation = as_tuple_v(ref.translation)
    if drop and bone in rig.bones["waist"]:
        # The offset is in component space (cm). The parent's space may be scaled: the placeholder skeletons are in
        # meters under a x100 root (the S4 floor bug: offsets came out 100 times too large).
        offset = q_rotate(q_inv(parent), (0.0, 0.0, drop * rig.height))
        scale = rig.parent_world_scale(bone)
        translation = tuple(a + b / scale for a, b in zip(translation, offset))
    return (unreal.Vector(*translation), unreal.Quat(*rotation), ref.scale3d)


def rotations_for(groups, group, index, rig=None):
    value = groups.get(group, [])
    rotations = value(index) if callable(value) else value
    if group in ("left_wing", "right_wing") and index >= WING_ROOTS[0] and not callable(value):
        rotations = [(axis, degrees * 0.35) for axis, degrees in rotations]  # the outer bones follow the root
    if rig is not None:
        if group in ("spine", "neck", "head"):
            rotations = [(a, d / max(1, len(rig.bones[group]))) for a, d in rotations]
        if group in ("left_vine", "right_vine"):
            rotations = [(a, d * min(1.0, CHAIN_REFERENCE_BONES / len(rig.bones[group]))) for a, d in rotations]
        if group in ("waist", "spine", "neck", "head", "tail"):
            rotations = [(a, d * rig.bend_share if a in ("pitch", "roll") else d) for a, d in rotations]
    if rig is not None and group in ("left_arm", "right_arm") and rig.arm_rest.get(group) and PLAN[0] in ("biped", "bird", "fish"):
        # The rest pose first (arms down, a little forward), then the clip's swing on top of it.
        return [("roll", rig.arm_rest[group]), ("pitch", rig.arm_pitch[group])] + list(rotations)
    return rotations


def build_clip(rig, skeleton, dest_dir, name, seconds, loops):
    path = f"{dest_dir}/{name}"
    sequence = load(path)
    if sequence is None:
        factory = unreal.AnimSequenceFactory()
        factory.set_editor_property("target_skeleton", skeleton)
        sequence = asset_tools.create_asset(name, dest_dir, unreal.AnimSequence, factory)
    if sequence is None:
        raise StageFailed(f"could not create {path}")
    frames = int(round(seconds * FPS))
    controller = sequence.get_editor_property("controller")
    controller.open_bracket(unreal.Text(f"PT generate {name}"), False)
    controller.remove_all_bone_tracks(False)
    controller.set_frame_rate(unreal.FrameRate(FPS, 1), False)
    controller.set_number_of_frames(unreal.FrameNumber(frames), False)
    place = {bone: (group, index) for group, bones in rig.bones.items() for index, bone in enumerate(bones)}
    for bone in keyed_bones(rig):
        controller.add_bone_curve(bone, False)
        group, index = place[bone]
        positions, rotations, scales = [], [], []
        for frame in range(frames + 1):
            t = frame / frames
            if loops:
                t = t % 1.0 if frame < frames else 0.0  # the last key repeats the first: seamless loop
            groups, drop = motion(name, t)
            # Apply appendage policy after every body-plan/clip branch, including faint and idle breaks.
            family = name[5:] if name.startswith("Move_") else ""
            if rig.bones["left_wing"] or rig.bones["right_wing"]:
                opening = bump(t, 0.15, 0.2) if family in rig.wing_families else 0.0
                for wing, sign in (("left_wing", 1.0), ("right_wing", -1.0)):
                    if rig.insect_wings:
                        # 12 Hz at 30 fps: quick small buzzing, in seconds rather than clip-normalized time.
                        cycles = max(1, round(seconds * 12.0))
                        groups[wing] = [("roll", sign * (35.0 + 9.0 * wave(t, cycles))),
                                        ("yaw", sign * 3.0 * wave(t, cycles, 0.25))]
                    else:
                        fold = FOLD_NOW[0] * (1.0 - opening)
                        flap = 2.0 * wave(t, max(1, round(seconds))) + opening * (35.0 + 30.0 * wave(t, 3.0))
                        groups[wing] = [("roll", sign * flap), ("yaw", rig.wing_fold_signs[wing] * fold)]
            if SERPENT[0] and group in ("waist", "spine", "neck", "head", "tail"):
                p, r, s = bone_key(rig, bone, serpent_rotations(rig, name, t, seconds, group, index), 0)
                if group == "waist":
                    # The lying body sits on the floor: the waist comes down from its standing height.
                    parent = rig.parent_world_rotation(bone)
                    lower = rig.world[bone].translation.z - SERPENT_THICKNESS * rig.height
                    offset = q_rotate(q_inv(parent), (0.0, 0.0, -lower))
                    scale = rig.parent_world_scale(bone)
                    p = unreal.Vector(*(a + b / scale for a, b in zip(as_tuple_v(p), offset)))
            else:
                p, r, s = bone_key(rig, bone, rotations_for(groups, group, index, rig), drop)
            if bone in rig.vine_roots:
                extension = bump(t, 0.15, 0.2) if family in rig.vine_families else 0.0
                p = unreal.Vector(*(v * extension for v in as_tuple_v(p)))
                s = unreal.Vector(*(v * (0.01 + 0.99 * extension) for v in as_tuple_v(s)))
            if PLAN[0] == "cocoon" and name == "Hit" and group == "waist":
                # Squash along the shell's actual vertical local axis, without touching the in-place root.
                vertical = max(range(3), key=lambda a: abs(q_rotate(as_tuple_q(rig.world[bone].rotation),
                               tuple(1.0 if a == b else 0.0 for b in range(3)))[2]))
                squash = COCOON_SQUASH * bump(t, 0.15, 0.6)
                s = unreal.Vector(*(v * (1.0 - squash if a == vertical else 1.0 + squash * 0.5)
                                    for a, v in enumerate(as_tuple_v(s))))
            positions.append(p)
            rotations.append(r)
            scales.append(s)
        if not controller.set_bone_track_keys(bone, positions, rotations, scales, False):
            raise StageFailed(f"{path}: set_bone_track_keys failed for {bone}")
    controller.close_bracket(False)
    fit_floor(rig, sequence, frames)
    sequence.set_editor_property("enable_root_motion", False)
    sequence.set_editor_property("force_root_lock", True)
    sequence.set_editor_property("loop", loops)
    eal.save_asset(path, only_if_is_dirty=False)
    return sequence


def fit_floor(rig, sequence, frames):
    # Fit against every bone, including unkeyed fingers and eyelids, at every generated frame.
    if not rig.bones["waist"]:
        return
    options = unreal.AnimPoseEvaluationOptions()
    poses = [unreal.AnimPoseExtensions.get_anim_pose_at_time(sequence, f / FPS, options) for f in range(frames + 1)]
    corrections = [max(0.0, rig.ref_lowest + FLOOR_FIT_MARGIN * rig.height - min(
        unreal.AnimPoseExtensions.get_bone_pose(pose, n, unreal.AnimPoseSpaces.WORLD).translation.z
        for n in rig.names)) for pose in poses]
    if not any(corrections):
        return
    bone = rig.bones["waist"][0]
    parent = rig.parent_world_rotation(bone)
    scale = rig.parent_world_scale(bone)
    positions, rotations, scales = [], [], []
    for pose, correction in zip(poses, corrections):
        now = unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.LOCAL)
        offset = q_rotate(q_inv(parent), (0.0, 0.0, correction / scale))
        positions.append(unreal.Vector(*(a+b for a, b in zip(as_tuple_v(now.translation), offset))))
        rotations.append(now.rotation)
        scales.append(now.scale3d)
    controller = sequence.get_editor_property("controller")
    controller.open_bracket(unreal.Text("PT fit all bone ends"), False)
    controller.set_bone_track_keys(bone, positions, rotations, scales, False)
    controller.close_bracket(False)


def gate_clip(rig, sequence, seconds):
    """Exists, expected length, no root motion, the root still, the clip really moves its bones, and the body stays
    between the floor and a ceiling: no bone goes FLOOR_TOLERANCE below the reference pose's lowest bone, or RISE_LIMIT
    above its highest (fractions of the height; the S4 floor bug)."""
    problems = []
    length = sequence.get_play_length()
    if abs(length - seconds) > 1.5 / FPS:
        problems.append(f"length {length:.3f} s, expected {seconds:.3f}")
    if sequence.get_editor_property("enable_root_motion"):
        problems.append("root motion is on")
    options = unreal.AnimPoseEvaluationOptions()
    worst, root_moved = 0.0, 0.0
    lowest, highest = 1e9, -1e9
    lowest_bone, highest_bone = "", ""
    for step in range(FLOOR_SAMPLES + 1):
        sample = step / FLOOR_SAMPLES
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(sequence, seconds * sample, options)
        for bone in rig.names:
            z = unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.WORLD).translation.z
            if z < lowest:
                lowest, lowest_bone = z, bone
            if z > highest:
                highest, highest_bone = z, bone
        if sample in GATE_SAMPLES:
            for bone in keyed_bones(rig):
                now = unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.LOCAL)
                worst = max(worst, q_angle_between(as_tuple_q(now.rotation), as_tuple_q(rig.local[bone].rotation)))
        root_now = unreal.AnimPoseExtensions.get_bone_pose(pose, rig.root, unreal.AnimPoseSpaces.LOCAL)
        root_moved = max(root_moved, (root_now.translation - rig.local[rig.root].translation).length())
    if root_moved > 0.01:
        problems.append(f"the root {rig.root} moved {root_moved:.2f}")
    if worst < GATE_MIN_DEGREES:
        problems.append(f"barely moves (largest turn {worst:.2f} deg)")
    below = rig.ref_lowest - lowest
    above = highest - rig.ref_highest
    if below > FLOOR_TOLERANCE * rig.height:
        problems.append(f"{lowest_bone} goes {below:.1f} cm below the floor (limit {FLOOR_TOLERANCE * rig.height:.1f})")
    if above > RISE_LIMIT * rig.height:
        problems.append(f"{highest_bone} rises {above:.1f} cm above the rest pose (limit {RISE_LIMIT * rig.height:.1f})")
    return problems, worst, below, above


def moves_for(key):
    """Move rows learned by this species; appendage use comes from the same data as its clips."""
    data = os.path.join(PROJECT_DIR, "Tools", "unreal", "data")
    def rows(name):
        with open(os.path.join(data, name), encoding="utf-8-sig", newline="") as source:
            return list(csv.DictReader(source))
    species_id = next((row["species_id"] for row in rows("species.csv") if row["key"] == key), None)
    learned = {row["move_id"] for row in rows("species_moves.csv") if row["species_id"] == species_id}
    return [row for row in rows("moves.csv") if row["move_id"] in learned]


def families_for(key):
    """The anim families of the moves the species learns (species_moves.csv, moves.csv)."""
    found = {row.get("anim_family", "").strip() for row in moves_for(key)}
    return sorted(family for family in found if family in FAMILY_SECONDS)


def build_clips(key, mesh, height, dest_dir):
    skeleton = mesh.get_editor_property("skeleton")
    rig = Rig(skeleton, height, mesh)
    SERPENT[0] = key in SERPENTS and bool(rig.bones["spine"]) and bool(rig.bones["tail"])
    rig.insect_wings = bool(rig.pick(r"(?:left|right)_wing_[a-z]")) and not rig.pick(r"(?:left|right)_wing_[a-z]_01")
    FOLD_NOW[0] = WING_FOLD.get(key, 70.0)
    learned_moves = moves_for(key)
    rig.vine_families = {row["anim_family"] for row in learned_moves
                         if re.search(r"vine|whip", row["anim_family"], re.I)
                         and not row["anim_family"].lower().startswith("tail")}
    rig.wing_families = {"WingStrike", "WindCast"} | {
        row["anim_family"] for row in learned_moves if row["type"] == "Flying"}
    if key in FORWARD_OVERRIDE:
        report_lines.append(f"- forward guessed {rig.forward}, set by FORWARD_OVERRIDE")
        rig.forward = FORWARD_OVERRIDE[key]
        rig.side = v_norm(v_cross(rig.up, rig.forward))
        rig.arm_rest = {group: rig.find_arm_rest(group) for group in ("left_arm", "right_arm")}
    facing_rows.append((key, rig.face_forward, rig.head_tail_forward, rig.forward))
    rig.wing_fold_signs = {group: rig.wing_fold_sign(group) for group in ("left_wing", "right_wing")}
    PLAN[0] = ("bird" if rig.bones["left_wing"] else
               "quad" if "Quad" in archetype_name(key) else
               "biped" if rig.bones["left_leg"] or rig.bones["right_leg"] else
               "crawler" if rig.pick(r"(?:left|right)_foot_[a-z]") else
               "plant" if "root_jaw" in rig.names else
               "cocoon" if not rig.bones["head"] and not rig.bones["left_arm"] else "fish")
    TAIL_COUNT[0] = len(rig.bones["tail"])
    WING_ROOTS[0] = max(1, sum(rig.parents.get(n) not in rig.bones["left_wing"] for n in rig.bones["left_wing"]))
    report_lines.append(f"- body plan: {PLAN[0]}; tail bones {TAIL_COUNT[0]}; wing roots {WING_ROOTS[0]}")
    mapped = {group: bones for group, bones in rig.bones.items() if bones}
    report_lines.append(f"- forward axis (the pack's +Y unless overridden; face and head-tail only warn): {flat_forward(rig.forward)}")
    report_lines.append(f"- mapped bones: {mapped}")
    report_lines.append(f"- arm rest (roll to hang {ARM_REST_BELOW_DEGREES:.0f} deg below horizontal): "
                        f"left {rig.arm_rest['left_arm']:.1f} deg, right {rig.arm_rest['right_arm']:.1f} deg")
    report_lines.append(f"- reference pose: lowest bone {rig.ref_lowest:.1f} cm, highest {rig.ref_highest:.1f} cm; "
                        f"parent scale of the waist x{rig.parent_world_scale(rig.bones['waist'][0]) if rig.bones['waist'] else 1:.0f}")
    missing = [g for g, b in rig.bones.items() if not b and g not in ("neck", "left_wing", "right_wing", "jaw", "left_vine", "right_vine")
               and not (PLAN[0] == "fish" and g in ("left_leg", "right_leg"))]
    if missing:
        warn(f"{key}: no bone for {missing}")
    if not keyed_bones(rig):
        raise StageFailed(f"{key}: no mapped bones; the clips cannot move anything")
    anim_dir = f"{dest_dir}/Anim"
    slots, idle_breaks, failures = [], [], []
    emotes = {}  # emote id -> clip (M2 S8): the idle breaks by name and the Happy clip; DA_PT_Emotes_Creature picks ids
    clips = [(slot, name, seconds, loops, False) for slot, name, seconds, loops in CLIPS]
    clips += [(None, name, seconds, False, True) for name, seconds in idle_breaks_for(rig)]
    clips += [("FAMILY", f"Move_{family}", FAMILY_SECONDS[family], False, False) for family in families_for(key)]
    move_families = {}
    for slot, name, seconds, loops, is_break in clips:
        sequence = build_clip(rig, skeleton, anim_dir, name, seconds, loops)
        problems, worst, below, above = gate_clip(rig, sequence, seconds)
        if name == "Idle":
            # Block 5: the arms really hang now (the elbow is lower than in the bind pose), or the sign was wrong.
            pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(sequence, 0.0, unreal.AnimPoseEvaluationOptions())
            for group in ("left_arm", "right_arm"):
                if not rig.arm_rest[group] or PLAN[0] not in ("biped", "bird", "fish"):
                    continue
                elbow = f"{rig.bones[group][0][:-2]}02"
                bind_z = rig.world[elbow].translation.z
                now_z = unreal.AnimPoseExtensions.get_bone_pose(pose, elbow, unreal.AnimPoseSpaces.WORLD).translation.z
                report_lines.append(f"- {group} rest: {elbow} at {now_z:.1f} cm (bind pose {bind_z:.1f} cm)")
                if now_z >= bind_z - 0.01 * rig.height:
                    problems.append(f"{group} did not go down ({elbow} {bind_z:.1f} -> {now_z:.1f} cm)")
        kind = "idle break" if is_break else "clip"
        report_lines.append(f"- {kind} {name}: {seconds:.1f} s, largest turn {worst:.1f} deg, below floor {max(below, 0):.1f} cm, "
                            f"above rest {max(above, 0):.1f} cm, {'OK' if not problems else '; '.join(problems)}")
        failures += [f"{key}/{name}: {p}" for p in problems]
        if is_break:
            idle_breaks.append(sequence)
            emotes[name.replace("IdleBreak_", "")] = sequence
        elif slot == "FAMILY":
            move_families[name[len("Move_"):]] = sequence
        else:
            if name == "Happy":
                emotes[name] = sequence
            entry = unreal.PTCreatureAnimEntry()
            entry.set_editor_property("slot", getattr(unreal.PTCreatureAnimSlot, slot))
            entry.set_editor_property("animation", sequence)
            slots.append(entry)
    animations = unreal.PTLocalArchetypeAnimations()
    animations.set_editor_property("slots", slots)
    animations.set_editor_property("idle_breaks", idle_breaks)
    animations.set_editor_property("emotes", emotes)
    animations.set_editor_property("move_families", move_families)
    report_lines.append(f"- move family clips: {sorted(move_families)}")
    report_lines.append(f"- emote clips: {sorted(emotes)}")
    return animations, failures, rig.forward


# --- 6. The local visuals asset ------------------------------------------------------------------------------------
def check_own_archetypes():
    """The clips are kept per archetype and made for one skeleton: two species on one archetype would play each other's
    clips (26/10: Creature017, Creature018 and Creature015 shared BirdMedium and stood with stiff open wings)."""
    users = {}
    for _species_id, key, _pattern, _height in SPECIES:
        users.setdefault(archetype_name(key), []).append(key)
    shared = {name: keys for name, keys in users.items() if len(keys) > 1}
    if shared:
        raise StageFailed("species share an archetype (give each its own in species.csv, then run m2s2_creature_data.py): "
                          + "; ".join(f"{name}: {', '.join(keys)}" for name, keys in sorted(shared.items())))


def archetype_name(key):
    species = load(f"{SPECIES_DATA_DIR}/DA_PT_Species_{key}")
    if species is None:
        raise StageFailed(f"{SPECIES_DATA_DIR}/DA_PT_Species_{key} not found (run m2s2_creature_data.py first)")
    archetype = species.get_editor_property("archetype")
    if archetype is None:
        raise StageFailed(f"DA_PT_Species_{key} has no archetype")
    return archetype.get_name()


def write_visuals(species_visuals, archetypes):
    visuals = load(VISUALS_ASSET)
    if visuals is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.PTLocalCreatureVisuals)
        visuals = asset_tools.create_asset("DA_PT_LocalCreatureVisuals", ROOT, unreal.PTLocalCreatureVisuals, factory)
    visuals.set_editor_property("species", species_visuals)
    visuals.set_editor_property("archetypes", archetypes)
    eal.save_asset(VISUALS_ASSET, only_if_is_dirty=False)
    if not eal.does_asset_exist(VISUALS_ASSET):
        raise StageFailed(f"{VISUALS_ASSET} was not written")


def shiny_only(master):
    visuals = load(VISUALS_ASSET)
    if visuals is None:
        raise StageFailed(f"{VISUALS_ASSET} not found: run the full placeholder import first")
    species_visuals = visuals.get_editor_property("species")
    for species_id, key, _pattern, _target_height in SPECIES:
        visual = species_visuals.get(species_id)
        dest_dir = f"{CREATURES_DIR}/{key}"
        mesh = load(f"{dest_dir}/SKM_{key}")
        if visual is None or mesh is None:
            report_lines.append(f"## {key}")
            report_lines.append("- shiny textures: skipped (species visual or mesh is not imported)")
            report_lines.append("")
            continue
        report_lines.append(f"## {key}")
        stats = describe(mesh)
        wired = find_imported_textures(key, dest_dir)
        shiny_materials = build_shiny_materials(key, stats, wired, master, dest_dir)
        visual.set_editor_property("shiny_materials", shiny_materials)
        species_visuals[species_id] = visual
        report_lines.append("")
        log(f"{key}: {len([material for material in shiny_materials if material])} shiny material slot(s)")
    visuals.set_editor_property("species", species_visuals)
    eal.save_asset(VISUALS_ASSET, only_if_is_dirty=False)


def clips_only(keys):
    """PT_CLIPS_ONLY=Creature004,Creature007: only the generated clips of those species are made again (no import, the
    materials untouched); their archetype entries and facing yaw are updated in the local visuals asset."""
    visuals = load(VISUALS_ASSET)
    if visuals is None:
        raise StageFailed(f"{VISUALS_ASSET} not found: run the full placeholder import first")
    archetypes = visuals.get_editor_property("archetypes")
    species_visuals = visuals.get_editor_property("species")
    unknown = set(keys) - {key for _id, key, _pattern, _height in SPECIES}
    if unknown:
        raise StageFailed(f"unknown PT_CLIPS_ONLY species: {sorted(unknown)}")
    failures = []
    for species_id, key, _pattern, _target_height in SPECIES:
        if key not in keys:
            continue
        dest_dir = f"{CREATURES_DIR}/{key}"
        mesh = load(f"{dest_dir}/SKM_{key}")
        if mesh is None:
            raise StageFailed(f"{dest_dir}/SKM_{key} not imported")
        visual = species_visuals.get(species_id)
        if visual is None:
            raise StageFailed(f"{key}: no local visual entry; run the full import first")
        report_lines.append(f"## {key}")
        height = float(describe(mesh)["height_cm"])
        old_yaw = float(visual.get_editor_property("yaw_offset"))
        animations, clip_failures, forward = build_clips(key, mesh, height, dest_dir)
        yaw = -math.degrees(math.atan2(forward[1], forward[0]))
        visual.set_editor_property("yaw_offset", yaw)
        species_visuals[species_id] = visual
        report_lines.append(f"- yaw offset {old_yaw:.5f} -> {yaw:.5f} deg")
        archetypes[archetype_name(key)] = animations
        failures += clip_failures
        report_lines.append("")
        log(f"{key}: clips made again")
    visuals.set_editor_property("archetypes", archetypes)
    visuals.set_editor_property("species", species_visuals)
    eal.save_asset(VISUALS_ASSET, only_if_is_dirty=False)
    return failures


def main():
    os.makedirs(WORK_DIR, exist_ok=True)
    report_path = REPORT
    only_shiny = os.environ.get("PT_SHINY_ONLY") == "1"
    clip_keys = [key.strip() for key in os.environ.get("PT_CLIPS_ONLY", "").split(",") if key.strip()]
    mode = "shiny materials only" if only_shiny else "selected clips and facing yaw" if clip_keys else "full import"
    report_lines.extend(["# Local placeholder import (M2 S3)", "",
                         "LOCAL ONLY: third-party models, never committed, shipped or shown (docs/pipeline/external-art.md).", "",
                         f"Mode: `{mode}`", "",
                         f"Source: `{EXTERNAL_DIR}`", ""])
    log(f"placeholder art from {EXTERNAL_DIR}")
    result = "OK"
    try:
        eal.make_directory(ROOT)
        master = load(CREATURE_MATERIAL)
        if master is None:
            raise StageFailed(f"{CREATURE_MATERIAL} not found: run Tools/unreal/m2s4_creature_assets.py first")
        if only_shiny:
            shiny_only(master)
            raise SystemExit
        check_own_archetypes()
        if clip_keys:
            # Keep the complete pack report when rebuilding only selected species.
            report_path = os.path.join(WORK_DIR, "report-clips.md")
            report_lines.append(f"Selected species rebuild: {', '.join(clip_keys)} (clips and facing yaw only).")
            for failure in clips_only(clip_keys):
                error(f"clip gate: {failure}")
                result = "CLIPS FAILED"
            raise SystemExit
        species_visuals, archetypes, clip_failures, skipped = {}, {}, [], []
        # PT_IMPORT_ONLY=Creature026,Creature133: only those species are imported; the others keep what the visuals asset has.
        import_keys = [key.strip() for key in os.environ.get("PT_IMPORT_ONLY", "").split(",") if key.strip()]
        if import_keys:
            existing = load(VISUALS_ASSET)
            if existing is not None:
                species_visuals = dict(existing.get_editor_property("species"))
                archetypes = dict(existing.get_editor_property("archetypes"))
        for species_id, key, pattern, target_height in SPECIES:
            if import_keys and key not in import_keys:
                continue
            try:
                report_lines.append(f"## {key}")
                dest_dir = f"{CREATURES_DIR}/{key}"
                zip_path = find_zip(pattern)
                CURRENT_ZIP[0] = zip_path
                fbx, pngs = extract(key, zip_path)
                mesh = import_skeletal(fbx, dest_dir, f"SKM_{key}")
                size = "small" if target_height < 100.0 else "medium"
                stats = check(key, mesh, size)
                report_lines.append(f"- source: `{os.path.basename(zip_path)}`")
                wired = import_textures(key, pngs, dest_dir)
                materials = build_materials(key, mesh, stats, wired, master, dest_dir)
                shiny_materials = build_shiny_materials(key, stats, wired, master, dest_dir)
                height = float(stats["height_cm"])
                scale = target_height / height
                report_lines.append(f"- target height {target_height:.0f} cm -> visual scale {scale:.3f}")

                visual = unreal.PTCreatureVisual()
                visual.set_editor_property("mesh", mesh)
                visual.set_editor_property("materials", materials)
                visual.set_editor_property("shiny_materials", shiny_materials)
                visual.set_editor_property("scale", scale)
                species_visuals[species_id] = visual

                animations, failures, forward = build_clips(key, mesh, height, dest_dir)
                # The game faces +X: align the selected body forward (-90 for a model facing +Y).
                yaw = -math.degrees(math.atan2(forward[1], forward[0]))
                visual.set_editor_property("yaw_offset", yaw)
                report_lines.append(f"- yaw offset {yaw:.0f} deg (forward ({forward[0]:.2f}, {forward[1]:.2f}))")
                archetypes[archetype_name(key)] = animations
                clip_failures += failures
                report_lines.append("")
                log(f"{key}: imported ({stats['bones']} bones, {stats['tris_lod0']} triangles, {height:.1f} cm)")
            except StageFailed as failure:
                # One body that cannot be animated never stops the others (27/10: Creature074 of the X Y pack).
                error(str(failure))
                report_lines.append(f"- skipped: {failure}")
                species_visuals.pop(species_id, None)  # no clips: it must not be drawn half-made
                skipped.append(key)
                result = "CLIPS FAILED"

        if clip_failures:
            result = "CLIPS FAILED"
            for failure in clip_failures:
                error(f"clip gate: {failure}")
        write_visuals(species_visuals, archetypes)
    except SystemExit:
        pass
    except StageFailed as failure:
        error(str(failure))
        result = "FAILED"
    report_facing()
    report_lines.append(f"**Result: {result}**")
    with open(report_path, "w", encoding="utf-8") as out:
        out.write("\n".join(report_lines) + "\n")
    log(f"report: {report_path}")
    log(f"RESULT: {result}")


main()
