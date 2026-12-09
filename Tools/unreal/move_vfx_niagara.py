"""Move effects in Niagara: one system per effect kind, made from the engine's template emitters.

Creates under /Game/TamerOnline/VFX/Moves:
  - M_PT_MoveVfxParticle: unlit additive particle material (sprites, ribbons, meshes). A soft round spot, coloured by
    the particle colour times the vector parameter "Tint", which every renderer binds to the user parameter
    User.Color (the move type's colour, set by APTMoveVfxActor).
  - NS_PT_Move_<Kind> for Projectile, Stream, Slash, Burst, Ring, Aura, Shield, Motes: copies of the engine templates
    (/Niagara/DefaultAssets/Templates/Emitters) with their module constants overridden below. Each system is authored
    at the kind's REFERENCE size; the actor scales the component by Size / reference (local-space emitters) and also
    sets User.Size. The motion along a path (projectile, slash arc) is the actor's: these systems only look.

Idempotent (each system is rebuilt from the template). Needs the PTEditor module (UPTNiagaraBuildLibrary). Headless:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/move_vfx_niagara.py" -unattended -AllowCommandletRendering
(not -nullrhi: the material must compile with a renderer.)
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

VFX_DIR = "/Game/TamerOnline/VFX/Moves"
MATERIAL_PATH = f"{VFX_DIR}/M_PT_MoveVfxParticle"
EMITTERS = "/Niagara/DefaultAssets/Templates/Emitters"

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

NO_GRAVITY = "GravityForce.Gravity=0,0,0"

# kind: (template emitters, local space, overrides). "<Emitter>:" limits an override to one emitter.
SYSTEMS = {
    # A glowing orb (local, follows the moving actor) with a trail of sparks left behind (world).
    "Projectile": (["SingleLoopingParticle", "Fountain"], True, [
        "SingleLoopingParticle:Uniform Sprite Size=72",
        "SingleLoopingParticle:Sprite Size Min=66,66",
        "SingleLoopingParticle:Sprite Size Max=76,76",
        "SingleLoopingParticle:Lifetime Min=0.25",
        "SingleLoopingParticle:Lifetime Max=0.25",
        "SingleLoopingParticle:Loop Duration=0.2",
        "Fountain:LocalSpace=0",
        "Fountain:SpawnRate=150",
        "Fountain:Lifetime Min=0.2",
        "Fountain:Lifetime Max=0.35",
        "Fountain:Uniform Sprite Size Min=16",
        "Fountain:Uniform Sprite Size Max=32",
        "Fountain:RandomRangeFloat.Minimum=10",
        "Fountain:RandomRangeFloat.Maximum=60",
        "Fountain:Cone Angle=180",
        "Fountain:Sphere Radius=10",
        NO_GRAVITY,
    ]),
    # A cone of particles along the component's X axis (the actor aims it at the target).
    "Stream": (["Fountain"], True, [
        "SpawnRate=340",
        "Lifetime Min=0.3",
        "Lifetime Max=0.42",
        "Uniform Sprite Size Min=30",
        "Uniform Sprite Size Max=66",
        "RandomRangeFloat.Minimum=850",
        "RandomRangeFloat.Maximum=1050",
        "Cone Axis=1,0,0",
        "Cone Angle=12",
        "Sphere Radius=6",
        "Drag.Drag=0.6",
        "Loop Duration=1.0",
        NO_GRAVITY,
    ]),
    # Sparks left in world space by the component the actor sweeps along the arc: the arc is drawn by them.
    "Slash": (["Fountain"], False, [
        "SpawnRate=650",
        "Lifetime Min=0.22",
        "Lifetime Max=0.34",
        "Uniform Sprite Size Min=26",
        "Uniform Sprite Size Max=46",
        "RandomRangeFloat.Minimum=5",
        "RandomRangeFloat.Maximum=25",
        "Cone Angle=180",
        "Sphere Radius=8",
        NO_GRAVITY,
    ]),
    # A flash and an outward spray.
    "Burst": (["SingleLoopingParticle", "OmnidirectionalBurst"], True, [
        "SingleLoopingParticle:Uniform Sprite Size=180",
        "SingleLoopingParticle:Sprite Size Min=170,170",
        "SingleLoopingParticle:Sprite Size Max=190,190",
        "SingleLoopingParticle:Lifetime Min=0.16",
        "SingleLoopingParticle:Lifetime Max=0.16",
        "SingleLoopingParticle:Loop Duration=5",
        "OmnidirectionalBurst:Spawn Count=55",
        "OmnidirectionalBurst:Lifetime Min=0.22",
        "OmnidirectionalBurst:Lifetime Max=0.4",
        "OmnidirectionalBurst:Uniform Sprite Size Min=16",
        "OmnidirectionalBurst:Uniform Sprite Size Max=34",
        "OmnidirectionalBurst:RandomRangeFloat.Minimum=150",
        "OmnidirectionalBurst:RandomRangeFloat.Maximum=420",
        "OmnidirectionalBurst:Sphere Radius=12",
        "OmnidirectionalBurst:Drag.Drag=3",
        NO_GRAVITY,
    ]),
    # An outward spray the actor flattens on the ground (component scale Z small): an expanding ring.
    "Ring": (["OmnidirectionalBurst"], True, [
        "Spawn Count=120",
        "Lifetime Min=0.5",
        "Lifetime Max=0.75",
        "Uniform Sprite Size Min=20",
        "Uniform Sprite Size Max=32",
        "RandomRangeFloat.Minimum=260",
        "RandomRangeFloat.Maximum=300",
        "Sphere Radius=6",
        "Drag.Drag=1.6",
        "Origin Offset=0,0,0",
        NO_GRAVITY,
    ]),
    # Motes rising around the caster from a ring.
    "Aura": (["Fountain"], True, [
        "SpawnRate=170",
        "Lifetime Min=0.55",
        "Lifetime Max=0.9",
        "Uniform Sprite Size Min=16",
        "Uniform Sprite Size Max=32",
        "RandomRangeFloat.Minimum=70",
        "RandomRangeFloat.Maximum=170",
        "Cone Angle=6",
        "Cone Axis=0,0,1",
        "Sphere Radius=70",
        "Sphere Surface Distribution=1",
        "Non Uniform Scale=1,1,0.15",
        NO_GRAVITY,
    ]),
    # A shimmering shell of sparks on a sphere around the caster.
    "Shield": (["Fountain"], True, [
        "SpawnRate=480",
        "Lifetime Min=0.3",
        "Lifetime Max=0.45",
        "Uniform Sprite Size Min=15",
        "Uniform Sprite Size Max=26",
        "RandomRangeFloat.Minimum=0",
        "RandomRangeFloat.Maximum=8",
        "Sphere Radius=85",
        "Sphere Surface Distribution=1",
        NO_GRAVITY,
    ]),
    # Drifting specks over an area (powder, leaves, wind).
    "Motes": (["HangingParticulates"], True, [
        "SpawnRate=110",
        "Lifetime Min=0.6",
        "Lifetime Max=1.0",
        "Uniform Sprite Size Min=15",
        "Uniform Sprite Size Max=26",
        "Box Size=220,220,160",
    ]),
}


class StageFailed(Exception):
    pass


def log(message):
    unreal.log(f"[PT] {message}")


def connect(source, output, target, name):
    if not mel.connect_material_expressions(source, output, target, name):
        raise StageFailed(f"could not connect {name}")


def build_material():
    material = eal.load_asset(MATERIAL_PATH) if eal.does_asset_exist(MATERIAL_PATH) else asset_tools.create_asset(
        "M_PT_MoveVfxParticle", VFX_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise StageFailed(f"could not create {MATERIAL_PATH}")
    mel.delete_all_material_expressions(material)

    particle = mel.create_material_expression(material, unreal.MaterialExpressionParticleColor, -900, -200)
    tint = mel.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -900, -40)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    uv = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -900, 160)

    # Soft spot with a hot core: white-ish in the middle, the tint at the rim, nothing at the edge.
    spot = mel.create_material_expression(material, unreal.MaterialExpressionCustom, -560, 40)
    spot.set_editor_property("code",
        "float r=saturate(length(UV-0.5)*2.0); float body=pow(1.0-r,2.2); float core=pow(1.0-r,7.0);"
        " float3 rgb=Tint.rgb*Particle.rgb*body*3.0+core*1.2*lerp(Tint.rgb,1.0,0.6);"
        " return rgb*Alpha;")
    spot.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    entries = []
    for input_name in ("UV", "Tint", "Particle", "Alpha"):
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", input_name)
        entries.append(entry)
    spot.set_editor_property("inputs", entries)
    connect(uv, "", spot, "UV")
    connect(tint, "", spot, "Tint")
    connect(particle, "", spot, "Particle")
    connect(particle, "A", spot, "Alpha")
    if not mel.connect_material_property(spot, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise StageFailed("could not connect emissive colour")

    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    for usage in (unreal.MaterialUsage.MATUSAGE_NIAGARA_SPRITES, unreal.MaterialUsage.MATUSAGE_NIAGARA_RIBBONS,
                  unreal.MaterialUsage.MATUSAGE_NIAGARA_MESH_PARTICLES):
        mel.set_base_material_usage(material, usage)
    mel.recompile_material(material)
    errors = unreal.PTEditorLevelLibrary.get_material_compile_errors(material)
    if errors:
        raise StageFailed(f"{MATERIAL_PATH} does not compile: {errors}")
    eal.save_asset(MATERIAL_PATH, only_if_is_dirty=False)
    log(f"{MATERIAL_PATH}: additive particle spot, Tint bound to User.Color")
    return material


def build_systems(material):
    failures = []
    for kind, (emitters, local_space, overrides) in SYSTEMS.items():
        dest = f"{VFX_DIR}/NS_PT_Move_{kind}"
        report = unreal.PTNiagaraBuildLibrary.build_tinted_system(
            [f"{EMITTERS}/{name}" for name in emitters], dest, material, local_space, overrides, [])
        for line in report.splitlines():
            log(f"{kind}: {line}")
        if report.startswith("ERROR") or not eal.does_asset_exist(dest):
            failures.append(kind)
    if failures:
        raise StageFailed(f"systems with errors: {', '.join(failures)}")


def main():
    result = "OK"
    try:
        eal.make_directory(VFX_DIR)
        build_systems(build_material())
    except Exception as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
