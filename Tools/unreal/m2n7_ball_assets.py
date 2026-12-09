"""M2 night block 7 assets: the cosmetic ball of a release and a recall (APTBallFx).

Idempotent. Committed assets only (engine shapes, no third-party art). Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2n7_ball_assets.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m2n7_ball_assets.py"
Run m2s4_creature_assets.py first (M_PT_Prop).

- MI_PT_Ball (red, a little glossy) and MI_PT_BallGlow (a white glow): instances of M_PT_Prop.
- BP_PT_BallFx (APTBallFx): Ball = an engine sphere, Flash = a glowing sphere, Beam = a glowing cylinder.
  UPTCreatureSettings::BallFxClass points here. A placeholder until the VFX library (Niagara, M4).
The local placeholder ball mesh (third-party, never committed) comes from m2n7_import_ball_placeholder.py.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

COMBAT_DIR = "/Game/TamerOnline/Combat"
BALL_BP = f"{COMBAT_DIR}/BP_PT_BallFx"  # = UPTCreatureSettings::BallFxClass
BALL_MI = f"{COMBAT_DIR}/MI_PT_Ball"
GLOW_MI = f"{COMBAT_DIR}/MI_PT_BallGlow"
PROP_MATERIAL = "/Game/TamerOnline/Materials/Props/M_PT_Prop"
SPHERE = "/Engine/BasicShapes/Sphere"
CYLINDER = "/Engine/BasicShapes/Cylinder"
BALL_SCALE = 0.14  # a 14 cm ball
BALL_COLOR = (0.75, 0.03, 0.03)
GLOW_COLOR = (1.0, 0.85, 0.8)
GLOW_STRENGTH = 8.0
# The result light of a capture (2026-10-08): green = caught, red = the ball broke.
CAUGHT_MI = f"{COMBAT_DIR}/MI_PT_BallGlow_Caught"
BROKE_MI = f"{COMBAT_DIR}/MI_PT_BallGlow_Broke"
CAUGHT_COLOR = (0.1, 1.0, 0.25)
BROKE_COLOR = (1.0, 0.08, 0.05)

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def load(path):
    return eal.load_asset(path) if eal.does_asset_exist(path) else None


def instance_of(parent, path, name):
    instance = load(path) or asset_tools.create_asset(name, COMBAT_DIR, unreal.MaterialInstanceConstant,
                                                      unreal.MaterialInstanceConstantFactoryNew())
    if instance is None:
        raise StageFailed(f"could not create {path}")
    mel.set_material_instance_parent(instance, parent)
    return instance


def build_materials():
    parent = load(PROP_MATERIAL)
    if parent is None:
        raise StageFailed(f"{PROP_MATERIAL} not found: run m2s4_creature_assets.py first")
    ball = instance_of(parent, BALL_MI, "MI_PT_Ball")
    mel.set_material_instance_vector_parameter_value(ball, "BaseColor", unreal.LinearColor(*BALL_COLOR, 1.0))
    mel.set_material_instance_scalar_parameter_value(ball, "Roughness", 0.35)
    mel.update_material_instance(ball)
    eal.save_asset(BALL_MI, only_if_is_dirty=False)

    glow = instance_of(parent, GLOW_MI, "MI_PT_BallGlow")
    mel.set_material_instance_vector_parameter_value(glow, "BaseColor", unreal.LinearColor(*GLOW_COLOR, 1.0))
    mel.set_material_instance_vector_parameter_value(glow, "EmissiveColor", unreal.LinearColor(*GLOW_COLOR, 1.0))
    mel.set_material_instance_scalar_parameter_value(glow, "EmissiveStrength", GLOW_STRENGTH)
    mel.update_material_instance(glow)
    eal.save_asset(GLOW_MI, only_if_is_dirty=False)
    results = []
    for path, name, color in ((CAUGHT_MI, "MI_PT_BallGlow_Caught", CAUGHT_COLOR), (BROKE_MI, "MI_PT_BallGlow_Broke", BROKE_COLOR)):
        result = instance_of(parent, path, name)
        mel.set_material_instance_vector_parameter_value(result, "BaseColor", unreal.LinearColor(*color, 1.0))
        mel.set_material_instance_vector_parameter_value(result, "EmissiveColor", unreal.LinearColor(*color, 1.0))
        mel.set_material_instance_scalar_parameter_value(result, "EmissiveStrength", GLOW_STRENGTH)
        mel.update_material_instance(result)
        eal.save_asset(path, only_if_is_dirty=False)
        results.append(result)
    return ball, glow, results[0], results[1]


def set_part(cdo, name, mesh, material, scale):
    part = cdo.get_editor_property(name)
    part.set_editor_property("static_mesh", unreal.load_asset(mesh))
    part.set_material(0, material)
    part.set_editor_property("relative_scale3d", unreal.Vector(scale, scale, scale))


def build_blueprint(ball, glow, caught, broke):
    bp = load(BALL_BP)
    if bp is None:
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", unreal.PTBallFx)
        bp = asset_tools.create_asset("BP_PT_BallFx", COMBAT_DIR, unreal.Blueprint, factory)
        if bp is None:
            raise StageFailed(f"could not create {BALL_BP}")
        log(f"created {BALL_BP}")
    cdo = unreal.get_default_object(bp.generated_class())
    set_part(cdo, "ball", SPHERE, ball, BALL_SCALE)
    # The code sizes the flash and the beam every step; they start at nothing.
    set_part(cdo, "flash", SPHERE, glow, 0.0)
    set_part(cdo, "beam", CYLINDER, glow, 0.0)
    cdo.set_editor_property("caught_glow_material", caught)
    cdo.set_editor_property("broke_glow_material", broke)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    eal.save_asset(BALL_BP, only_if_is_dirty=False)
    log(f"{BALL_BP}: ball (sphere x{BALL_SCALE}, red), flash (sphere, glow), beam (cylinder, glow)")


def main():
    result = "OK"
    try:
        eal.make_directory(COMBAT_DIR)
        build_blueprint(*build_materials())
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
