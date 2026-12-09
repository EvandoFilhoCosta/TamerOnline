"""M2 S6 assets: the projectile move's cosmetic ball and the move bar on the player controller.

Idempotent. Committed assets only. Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2s6_move_assets.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/m2s6_move_assets.py"
Run m2s4_creature_assets.py first (M_PT_Creature).

- BP_PT_MoveProjectile (APTMoveProjectileFx): an engine sphere with a glowing M_PT_Creature instance. A placeholder until
  the VFX library (Niagara, Vol. 2 ch. 3); UPTCombatSettings::MoveProjectileClass points here.
- BP_PTPlayerController.MoveBarWidgetClass = UPTMoveBarWidget (the move bar is built in code).
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

COMBAT_DIR = "/Game/TamerOnline/Combat"
PROJECTILE_BP = f"{COMBAT_DIR}/BP_PT_MoveProjectile"  # = UPTCombatSettings::MoveProjectileClass
PROJECTILE_MI = f"{COMBAT_DIR}/MI_PT_MoveProjectile"
CREATURE_MATERIAL = "/Game/TamerOnline/Materials/Creatures/M_PT_Creature"
SPHERE = "/Engine/BasicShapes/Sphere"
BALL_SCALE = 0.3  # a 30 cm ball
CONTROLLER_BP = "/Game/TamerOnline/Core/BP_PTPlayerController"
MOVE_BAR_WIDGET = "/Script/PTUI.PTMoveBarWidget"

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def load(path):
    return eal.load_asset(path) if eal.does_asset_exist(path) else None


def build_ball_material():
    parent = load(CREATURE_MATERIAL)
    if parent is None:
        raise StageFailed(f"{CREATURE_MATERIAL} not found: run m2s4_creature_assets.py first")
    instance = load(PROJECTILE_MI) or asset_tools.create_asset("MI_PT_MoveProjectile", COMBAT_DIR, unreal.MaterialInstanceConstant,
                                                                unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(instance, parent)
    # The base color glows (the default white texture): a bright placeholder ball.
    mel.set_material_instance_scalar_parameter_value(instance, "EmissiveFromBaseColor", 1.0)
    mel.set_material_instance_scalar_parameter_value(instance, "EmissiveStrength", 3.0)
    mel.update_material_instance(instance)
    eal.save_asset(PROJECTILE_MI, only_if_is_dirty=False)
    return instance


def build_ball_blueprint(material):
    bp = load(PROJECTILE_BP)
    if bp is None:
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", unreal.PTMoveProjectileFx)
        bp = asset_tools.create_asset("BP_PT_MoveProjectile", COMBAT_DIR, unreal.Blueprint, factory)
        if bp is None:
            raise StageFailed(f"could not create {PROJECTILE_BP}")
        log(f"created {PROJECTILE_BP}")
    cdo = unreal.get_default_object(bp.generated_class())
    mesh = cdo.get_editor_property("mesh")
    mesh.set_editor_property("static_mesh", unreal.load_asset(SPHERE))
    mesh.set_material(0, material)
    mesh.set_editor_property("relative_scale3d", unreal.Vector(BALL_SCALE, BALL_SCALE, BALL_SCALE))
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    eal.save_asset(PROJECTILE_BP, only_if_is_dirty=False)
    log(f"{PROJECTILE_BP}: sphere x{BALL_SCALE}, glowing")


def wire_move_bar():
    bp = load(CONTROLLER_BP)
    widget = unreal.load_class(None, MOVE_BAR_WIDGET)
    if bp is None or widget is None:
        raise StageFailed("BP_PTPlayerController or UPTMoveBarWidget not found: build the C++ first")
    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("move_bar_widget_class", widget)
    eal.save_asset(CONTROLLER_BP, only_if_is_dirty=False)
    log("BP_PTPlayerController.MoveBarWidgetClass = PTMoveBarWidget")


def main():
    result = "OK"
    try:
        eal.make_directory(COMBAT_DIR)
        build_ball_blueprint(build_ball_material())
        wire_move_bar()
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
