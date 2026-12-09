"""The look of L_World01 (ADR-035, the owner's walk of 2026-10-20): textured ground, water with waves and foam.

LOCAL ONLY: the materials use the textures of the locally installed nature and beach packs, so they live in
/Game/_LocalWorld01/Look (git-ignored) and world01_build.py uses them when they exist (else the project's plain ones).

- M_W01_Ground: the pack texture projected from the world on three planes (no stretching on slopes), a second sample
  at a large scale to break the repetition, a tint and a roughness. Instances: grass, sand, dirt, stone, cliff, wood.
- M_W01_Water: translucent, colour by depth (shallow to deep, darker than the pack's), foam where it meets the shore,
  two panning normal maps and a small wave in the vertices.

PT_W01_LOOK=middle: the Megascans ground (MIDDLE below) instead of the stylized one, for the comparison of 2026-10-26.

Idempotent (the assets are made again). Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/world01_look.py" -unattended -AllowCommandletRendering
Last line: "[PT] RESULT: OK".
"""
import os

import unreal

DEST = "/Game/_LocalWorld01/Look"
SO = "/Game/SoStylized/Environment"
BEACH = "/Game/Beach_Environment/Textures"
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()

# Instance: (base colour, normal, metres per repeat, tint, roughness, macro strength).
GROUNDS = {
    "Grass": (f"{SO}/Landscape/Textures/T_Grass1_BC", None, 4.0, (0.85, 1.0, 0.7), 0.9, 0.3),
    "Sand": (f"{BEACH}/T_Sand_octo_basecolor", f"{BEACH}/T_Sand_octo_normal", 2.5, (1.08, 1.0, 0.86), 0.85, 0.25),
    "Dirt": (f"{BEACH}/T_Sand_octo_basecolor", f"{BEACH}/T_Sand_octo_normal", 2.2, (0.82, 0.66, 0.48), 0.9, 0.3),
    "Stone": (f"{BEACH}/T_Rocks_small_ground_stylized_basecolor", f"{BEACH}/T_Rocks_small_ground_stylized_normal", 3.0, (1.12, 1.0, 0.84), 0.8, 0.2),
    "Cliff": (f"{SO}/Rocks/Textures/Classic/T_RockClassic_BC", f"{SO}/Rocks/Textures/Classic/T_RockClassicCliffs_N", 4.0, (1.0, 0.97, 0.94), 0.85, 0.25),
    "Wood": (f"{BEACH}/T_Wood_planks_octo_basecolor", f"{BEACH}/T_Wood_planks_octo_normal", 1.5, (1.05, 0.72, 0.45), 0.75, 0.12),
    # Walls, gates and planters (the owner, 26/10: the street cobblestone on the walls looked wrong): a laid stone wall.
    "Wall": ("/Game/Singapore_Canal/Textures/T_StoneWall_01_B", "/Game/Singapore_Canal/Textures/T_StoneWall_01_N", 2.5, (1.05, 1.0, 0.94), 0.85, 0.15),
}
# Grounds whose colour drifts in large patches (lush and sun-dried), so a lawn is never one flat tone (the owner, 26/10).
PATCHY = {"Grass": 1.0, "Dirt": 0.35, "Stone": 0.3}  # old cobbles: a little moss and sand here and there

# The middle path (the owner, 21/10: semi-realistic ground, sand and stone, stylized plants and houses). PT_W01_LOOK=middle
# draws these surfaces instead (Megascans: local Fab downloads, 8K, capped to MEGASCANS_CAP on use; the grass is
# Wildlands'). Default: the stylized look above, so both can be compared at one spot.
MEGA = "/Game/Fab/Megascans/Surfaces"
MEGASCANS_CAP = 2048
MIDDLE = {
    # A natural grass surface with its own normal (Wildlands, local; 26/10), in place of the flat stylized one.
    "Grass": ("/Game/Wildlands/TEXTURE/Landscape/grass/T_Grass", "/Game/Wildlands/TEXTURE/Landscape/grass/T_Grass_Normal", 3.0, (0.95, 1.0, 0.85), 0.9, 0.25),
    "Sand": (f"{MEGA}/Thai_Rippled_Beach_Sand_vb1ldadn/Raw/vb1ldadn_tier_0/Textures/T_vb1ldadn_8K_B",
             f"{MEGA}/Thai_Rippled_Beach_Sand_vb1ldadn/Raw/vb1ldadn_tier_0/Textures/T_vb1ldadn_8K_N", 3.0, (1.32, 1.22, 1.04), 0.9, 0.15),
    "Dirt": (f"{MEGA}/Military_Trenches_Ground_Dirt_Fine_03_yd0jchk/Raw/yd0jchk_tier_0/Textures/T_yd0jchk_8k_B",
             f"{MEGA}/Military_Trenches_Ground_Dirt_Fine_03_yd0jchk/Raw/yd0jchk_tier_0/Textures/T_yd0jchk_8k_N", 2.5, (1.0, 0.95, 0.88), 0.92, 0.15),
    "Stone": (f"{MEGA}/Cobblestone_tbjjai0s/Raw/tbjjai0s_tier_0/Textures/T_tbjjai0s_8K_B",
              f"{MEGA}/Cobblestone_tbjjai0s/Raw/tbjjai0s_tier_0/Textures/T_tbjjai0s_8K_N", 2.0, (1.0, 1.0, 1.0), 0.8, 0.1),
}


def middle_look():
    return os.environ.get("PT_W01_LOOK", "").lower() == "middle"


def ground_entries():
    """GROUNDS, with the middle path's surfaces in place when PT_W01_LOOK=middle and the Fab download is here."""
    entries = dict(GROUNDS)
    if middle_look():
        for name, entry in MIDDLE.items():
            if eal.does_asset_exist(entry[0]):
                entries[name] = entry
            else:
                log(f"middle look: {entry[0]} is not here; {name} stays stylized")
    return entries


def capped(path):
    """Loads a texture; a Megascans one is held to MEGASCANS_CAP (they come at 8K; budgets.md)."""
    texture = eal.load_asset(path) if path else None
    if isinstance(texture, unreal.Texture2D) and path.startswith(MEGA) and texture.get_editor_property("max_texture_size") != MEGASCANS_CAP:
        texture.set_editor_property("max_texture_size", MEGASCANS_CAP)
        eal.save_loaded_asset(texture)
    return texture


TRIPLANAR_COLOR = """
float3 n = pow(abs(normalize(N)), 4.0); n /= (n.x + n.y + n.z);
float3 w = W / (T * 100.0);
float3 c = Tex.Sample(TexSampler, w.xy).rgb * n.z + Tex.Sample(TexSampler, w.xz).rgb * n.y + Tex.Sample(TexSampler, w.yz).rgb * n.x;
float macro = dot(Tex.Sample(TexSampler, w.xy * 0.137 + 0.31).rgb, float3(0.33, 0.33, 0.34));
c *= lerp(1.0 - M, 1.0 + M, macro);
// Large patches: two far-apart samples of the texture's own brightness, lush green to sun-dried (Patchiness 0 = off).
float p1 = dot(Tex.SampleLevel(TexSampler, W.xy / 5200.0 + 0.17, 6.0).rgb, float3(0.33, 0.33, 0.34));
float p2 = dot(Tex.SampleLevel(TexSampler, W.yx / 2300.0 + 0.61, 6.0).rgb, float3(0.33, 0.33, 0.34));
float patch = smoothstep(0.35, 0.65, frac((p1 * 3.1 + p2 * 1.7) * 2.0));
float3 warm = float3(1.12, 1.05, 0.78), lush = float3(0.86, 1.0, 0.9);
return c * lerp(float3(1, 1, 1), lerp(lush, warm, patch), P);
"""
TOP_NORMAL = """
float up = pow(saturate(abs(normalize(N).z)), 2.0);
float3 s = Tex.Sample(TexSampler, (W.xy / (T * 100.0))).rgb * 2.0 - 1.0;
s.z = sqrt(saturate(1.0 - dot(s.xy, s.xy)));  // a two-channel normal map: z rebuilt
return normalize(lerp(float3(0, 0, 1), s, up * Strength));
"""


def log(message):
    unreal.log(f"[PT] {message}")


def fresh(name, asset_class, factory):
    path = f"{DEST}/{name}"
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    return tools.create_asset(name, DEST, asset_class, factory)


def custom(material, code, inputs, x, y, output=unreal.CustomMaterialOutputType.CMOT_FLOAT3):
    node = mel.create_material_expression(material, unreal.MaterialExpressionCustom, x, y)
    node.set_editor_property("code", code)
    node.set_editor_property("output_type", output)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    node.set_editor_property("inputs", pins)
    return node


def scalar(material, name, value, x, y):
    node = mel.create_material_expression(material, unreal.MaterialExpressionScalarParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", value)
    return node


def vector(material, name, value, x, y):
    node = mel.create_material_expression(material, unreal.MaterialExpressionVectorParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", unreal.LinearColor(*value))
    return node


def texture_object(material, name, texture, x, y, normal=False):
    node = mel.create_material_expression(material, unreal.MaterialExpressionTextureObjectParameter, x, y)
    node.set_editor_property("parameter_name", name)
    if texture is not None:
        node.set_editor_property("texture", texture)
    if normal:
        node.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    return node


def ground_master():
    material = fresh("M_W01_Ground", unreal.Material, unreal.MaterialFactoryNew())
    world = mel.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -1400, 0)
    normal_ws = mel.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS, -1400, 150)
    tex = texture_object(material, "BaseTex", eal.load_asset(GROUNDS["Grass"][0]), -1400, -200)
    tiling = scalar(material, "MetresPerRepeat", 3.0, -1400, 300)
    macro = scalar(material, "MacroStrength", 0.3, -1400, 400)
    patchy = scalar(material, "Patchiness", 0.0, -1400, 470)
    color = custom(material, TRIPLANAR_COLOR, ["Tex", "W", "N", "T", "M", "P"], -900, 0)
    for source, pin in ((tex, "Tex"), (world, "W"), (normal_ws, "N"), (tiling, "T"), (macro, "M"), (patchy, "P")):
        mel.connect_material_expressions(source, "", color, pin)
    tint = vector(material, "Tint", (1.0, 1.0, 1.0, 1.0), -900, 200)
    multiply = mel.create_material_expression(material, unreal.MaterialExpressionMultiply, -600, 0)
    mel.connect_material_expressions(color, "", multiply, "A")
    mel.connect_material_expressions(tint, "", multiply, "B")
    mel.connect_material_property(multiply, "", unreal.MaterialProperty.MP_BASE_COLOR)
    flat = eal.load_asset(f"{BEACH}/T_Sand_octo_normal")  # any normal map: NormalStrength 0 leaves it unused
    normal_tex = texture_object(material, "NormalTex", flat, -1400, 550, normal=True)
    strength = scalar(material, "NormalStrength", 0.0, -1400, 700)
    normal = custom(material, TOP_NORMAL, ["Tex", "W", "N", "T", "Strength"], -900, 500)
    for source, pin in ((normal_tex, "Tex"), (world, "W"), (normal_ws, "N"), (tiling, "T"), (strength, "Strength")):
        mel.connect_material_expressions(source, "", normal, pin)
    mel.connect_material_property(normal, "", unreal.MaterialProperty.MP_NORMAL)
    roughness = scalar(material, "Roughness", 0.85, -600, 300)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    material.set_editor_property("tangent_space_normal", False)  # the normal above is in world space
    mel.recompile_material(material)
    eal.save_loaded_asset(material)
    return material


def ground_instances(master):
    made = []
    for name, (base, normal, metres, tint, rough, macro) in ground_entries().items():
        base_texture = capped(base)
        if base_texture is None:
            log(f"ground {name}: {base} is not here; skipped")
            continue
        instance = fresh(f"MI_W01_{name}", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(instance, master)
        mel.set_material_instance_texture_parameter_value(instance, "BaseTex", base_texture)
        mel.set_material_instance_scalar_parameter_value(instance, "MetresPerRepeat", metres)
        mel.set_material_instance_scalar_parameter_value(instance, "MacroStrength", macro)
        mel.set_material_instance_scalar_parameter_value(instance, "Roughness", rough)
        mel.set_material_instance_scalar_parameter_value(instance, "Patchiness", PATCHY.get(name, 0.0))
        mel.set_material_instance_vector_parameter_value(instance, "Tint", unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
        normal_texture = capped(normal) if normal else None
        if normal_texture is not None:
            mel.set_material_instance_texture_parameter_value(instance, "NormalTex", normal_texture)
            mel.set_material_instance_scalar_parameter_value(instance, "NormalStrength", 0.6)
        # The ground's kind for the game: sand keeps footprints, grass gets the grass tufts (Tools/unreal/footprint_assets.py).
        kind = {"Sand": "PM_PT_Sand", "Grass": "PM_PT_Grass"}.get(name)
        if kind and eal.does_asset_exist(f"/Game/TamerOnline/Physics/{kind}"):
            instance.set_editor_property("phys_material", eal.load_asset(f"/Game/TamerOnline/Physics/{kind}"))
        eal.save_loaded_asset(instance)
        made.append(name)
    return made


# Tones of the stylized grass for the ground's patches (the owner, 26/10: few kinds of grass). The other packs' grass
# drew dark from the game camera, so the variety is this grass in several tones. Name -> (base colour, hue variation).
GRASS_TONES = {"MI_W01_GrassLush": ((0.07, 0.30, 0.03), 0.08), "MI_W01_GrassDry": ((0.30, 0.29, 0.06), 0.12)}


def grass_tones():
    parent = eal.load_asset(f"{SO}/Foliage/Materials/MI_Grass_NoRVT")
    if parent is None:
        return 0
    for name, (colour, hue) in GRASS_TONES.items():
        instance = fresh(name, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(instance, parent)
        mel.set_material_instance_vector_parameter_value(instance, "Base Color", unreal.LinearColor(colour[0], colour[1], colour[2], 1.0))
        mel.set_material_instance_scalar_parameter_value(instance, "Hue Variation", hue)
        eal.save_loaded_asset(instance)
    return len(GRASS_TONES)


def water(name, shallow, deep, foam_distance, wave, deep_distance=160.0):
    material = fresh(name, unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    # Depth: how much water lies under this pixel (0 at the shore, 1 deep).
    depth = mel.create_material_expression(material, unreal.MaterialExpressionDepthFade, -1200, 0)
    depth_far = scalar(material, "DeepDistance", deep_distance, -1500, 50)
    mel.connect_material_expressions(depth_far, "", depth, "FadeDistance")
    foam = mel.create_material_expression(material, unreal.MaterialExpressionDepthFade, -1200, 250)
    foam_far = scalar(material, "FoamDistance", foam_distance, -1500, 300)
    mel.connect_material_expressions(foam_far, "", foam, "FadeDistance")
    time = mel.create_material_expression(material, unreal.MaterialExpressionTime, -1500, 500)
    world = mel.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -1500, 650)
    foam_tex = texture_object(material, "FoamTex", eal.load_asset(f"{BEACH}/T_water_stylized_foam_inv"), -1500, 800)
    normal_tex = texture_object(material, "NormalTex", eal.load_asset(f"{BEACH}/T_water_stylized_normal"), -1500, 950, normal=True)
    shallow_p = vector(material, "Shallow", shallow, -900, -300)
    deep_p = vector(material, "Deep", deep, -900, -150)
    code = """
float t = Time;
float2 uv = W.xy / 600.0;
float f = 1.0 - saturate(Foam);
float noise = FoamTex.Sample(FoamTexSampler, uv * 1.7 + float2(t * 0.02, t * 0.013)).r;
float edge = smoothstep(0.5, 0.95, f) * lerp(0.35, 0.8, noise);
// A soft depth (the shore's steps never show as bands) and a slow brightness drift, as light on moving water.
float d = smoothstep(0.0, 1.0, saturate(Depth));
float drift = FoamTex.Sample(FoamTexSampler, uv * 0.23 - float2(t * 0.006, t * 0.004)).r;
float3 c = lerp(Shallow.rgb, Deep.rgb, d) * lerp(0.9, 1.15, drift);
return lerp(c, float3(0.95, 0.98, 1.0), edge);
"""
    color = custom(material, code, ["Time", "W", "Foam", "Depth", "FoamTex", "Shallow", "Deep"], -500, -100)
    for source, pin in ((time, "Time"), (world, "W"), (foam, "Foam"), (depth, "Depth"), (foam_tex, "FoamTex"), (shallow_p, "Shallow"), (deep_p, "Deep")):
        mel.connect_material_expressions(source, "", color, pin)
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    opacity_code = """
float f = 1.0 - saturate(Foam);
return saturate(lerp(0.82, 0.97, saturate(Depth)) + smoothstep(0.55, 0.95, f) * 0.3);
"""
    opacity = custom(material, opacity_code, ["Foam", "Depth"], -500, 150, unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    mel.connect_material_expressions(foam, "", opacity, "Foam")
    mel.connect_material_expressions(depth, "", opacity, "Depth")
    mel.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
    normal_code = """
float2 uv = W.xy / 900.0;
float3 a = NormalTex.Sample(NormalTexSampler, uv + float2(Time * 0.015, Time * 0.01)).rgb * 2.0 - 1.0;
float3 b = NormalTex.Sample(NormalTexSampler, uv * 1.9 - float2(Time * 0.011, -Time * 0.017)).rgb * 2.0 - 1.0;
return normalize(float3((a.xy + b.xy) * 0.22, 1.0));
"""
    normal = custom(material, normal_code, ["W", "Time", "NormalTex"], -500, 400)
    for source, pin in ((world, "W"), (time, "Time"), (normal_tex, "NormalTex")):
        mel.connect_material_expressions(source, "", normal, pin)
    mel.connect_material_property(normal, "", unreal.MaterialProperty.MP_NORMAL)
    # Sun glints: small bright sparks where two moving ripple layers peak together (the camera looks down, so the
    # engine's own reflection of the sun is rarely seen).
    glint_code = """
float2 uv = W.xy / 420.0;
// The foam picture is light cells with dark lines: a spark only where the lines of both moving layers cross.
float a = 1.0 - FoamTex.Sample(FoamTexSampler, uv + float2(Time * 0.03, Time * 0.017)).r;
float b = 1.0 - FoamTex.Sample(FoamTexSampler, uv * 1.6 - float2(Time * 0.021, -Time * 0.026)).r;
float s = smoothstep(0.72, 0.92, a * b) * saturate(Depth * 3.0);
return float3(1.0, 0.97, 0.88) * s * Glint;
"""
    glint = custom(material, glint_code, ["W", "Time", "FoamTex", "Depth", "Glint"], -500, 520)
    for source, pin in ((world, "W"), (time, "Time"), (foam_tex, "FoamTex"), (depth, "Depth"), (scalar(material, "Glint", 1.5, -900, 560), "Glint")):
        mel.connect_material_expressions(source, "", glint, pin)
    mel.connect_material_property(glint, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    wave_code = f"return float3(0, 0, sin(Time * 1.3 + W.x * 0.004 + W.y * 0.003) * {wave:.1f});"
    offset = custom(material, wave_code, ["Time", "W"], -500, 650)
    mel.connect_material_expressions(time, "", offset, "Time")
    mel.connect_material_expressions(world, "", offset, "W")
    mel.connect_material_property(offset, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    roughness = scalar(material, "Roughness", 0.45, -500, 850)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    specular = scalar(material, "Specular", 0.15, -500, 950)
    mel.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(material)
    eal.save_loaded_asset(material)


BLEND = """
float3 b = Baked.SampleLevel(BakedSampler, UV, 5.0).rgb;  // the regions only, never the bake's own lines
float3 n = pow(abs(normalize(N)), 4.0); n /= (n.x + n.y + n.z);
float3 w = W / 100.0;
float3 g = (Grass.Sample(GrassSampler, w.xy / GM).rgb * n.z + Grass.Sample(GrassSampler, w.xz / GM).rgb * n.y + Grass.Sample(GrassSampler, w.yz / GM).rgb * n.x) * GrassTint.rgb;
float3 d = (Dirt.Sample(DirtSampler, w.xy / DM).rgb * n.z + Dirt.Sample(DirtSampler, w.xz / DM).rgb * n.y + Dirt.Sample(DirtSampler, w.yz / DM).rgb * n.x) * DirtTint.rgb;
float3 s = (Stone.Sample(StoneSampler, w.xy / SM).rgb * n.z + Stone.Sample(StoneSampler, w.xz / SM).rgb * n.y + Stone.Sample(StoneSampler, w.yz / SM).rgb * n.x) * StoneTint.rgb;
float p1 = dot(Grass.SampleLevel(GrassSampler, W.xy / 5200.0 + 0.17, 6.0).rgb, float3(0.33, 0.33, 0.34));
float p2 = dot(Grass.SampleLevel(GrassSampler, W.yx / 2300.0 + 0.61, 6.0).rgb, float3(0.33, 0.33, 0.34));
float patch = smoothstep(0.35, 0.65, frac((p1 * 3.1 + p2 * 1.7) * 2.0));
g *= lerp(float3(0.86, 1.0, 0.9), float3(1.12, 1.05, 0.78), patch);  // lush and sun-dried patches
float green = saturate((b.g - max(b.r, b.b)) * 9.0 + 0.15);
float sat = max(b.r, max(b.g, b.b)) - min(b.r, min(b.g, b.b));
float grey = saturate(1.0 - sat * 7.0) * (1.0 - green);
float3 c = lerp(d, g, green);
c = lerp(c, s, grey);
float macro = dot(Grass.Sample(GrassSampler, w.xy / (GM * 9.0) + 0.37).rgb, float3(0.33, 0.33, 0.34));
float lum = dot(b, float3(0.3, 0.59, 0.11));
return c * lerp(0.94, 1.06, saturate(lum * 1.7)) * lerp(0.85, 1.15, macro);
"""


BUILDING = """
float3 a = Atlas.Sample(AtlasSampler, UV).rgb;
float3 n = normalize(N);
float3 w = W / 100.0;
float up = n.z;
float3 plank = Planks.Sample(PlanksSampler, w.xy / 1.4).rgb * WoodTint.rgb;
float2 slope = normalize(n.xy + 1e-4);
float3 tile = Tiles.Sample(TilesSampler, float2(dot(w.xy, float2(-slope.y, slope.x)), dot(w.xy, slope) * 0.8 + w.z) / 1.6).rgb;
float tl = dot(tile, float3(0.33, 0.33, 0.34)) / 0.42;
float2 wuv = abs(n.x) > abs(n.y) ? w.yz : w.xz;
float pl = dot(Plaster.Sample(PlasterSampler, wuv / 1.2).rgb, float3(0.33, 0.33, 0.34)) / 0.6;
float3 wall = a * lerp(0.9, 1.1, saturate(pl));
float3 roof = a * clamp(tl, 0.55, 1.35);
float3 c = up > 0.92 ? lerp(a, plank, 0.75) : (up > 0.2 ? roof : wall);
return c;
"""


def building_master():
    """The buildings of version 05 (one colour atlas each): the atlas keeps each face's colour; floors get planks, roofs
    tiles, walls a light plaster grain (the owner, 20/10: plain floors and walls)."""
    material = fresh("M_W01_Building", unreal.Material, unreal.MaterialFactoryNew())
    uv = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -1500, -300)
    world = mel.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -1500, -150)
    normal_ws = mel.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS, -1500, 0)
    pins = {"UV": uv, "W": world, "N": normal_ws,
            "Atlas": texture_object(material, "AtlasTex", eal.load_asset(GROUNDS["Sand"][0]), -1500, 150),
            "Planks": texture_object(material, "PlanksTex", eal.load_asset(GROUNDS["Wood"][0]), -1500, 300),
            "Tiles": texture_object(material, "TilesTex", eal.load_asset(f"{BEACH}/T_Roof_tiles_octo_basecolor"), -1500, 450),
            "Plaster": texture_object(material, "PlasterTex", eal.load_asset(GROUNDS["Sand"][0]), -1500, 600),
            "WoodTint": vector(material, "WoodTint", (0.95, 0.68, 0.45, 1.0), -1200, 700)}
    node = custom(material, BUILDING, list(pins), -800, 0)
    for name, source in pins.items():
        mel.connect_material_expressions(source, "", node, name)
    mel.connect_material_property(node, "", unreal.MaterialProperty.MP_BASE_COLOR)
    roughness = scalar(material, "Roughness", 0.8, -600, 300)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(material)
    eal.save_loaded_asset(material)


def blend_master():
    """The baked grounds: their picture only says where grass, dirt and stone are; the packs' textures are drawn there."""
    material = fresh("M_W01_Blend", unreal.Material, unreal.MaterialFactoryNew())
    uv = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -1500, -300)
    world = mel.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -1500, -150)
    normal_ws = mel.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS, -1500, 0)
    baked = texture_object(material, "BakedTex", eal.load_asset(GROUNDS["Grass"][0]), -1500, 150)
    grounds = ground_entries()
    grass = texture_object(material, "GrassTex", capped(grounds["Grass"][0]), -1500, 300)
    dirt = texture_object(material, "DirtTex", capped(grounds["Dirt"][0]), -1500, 450)
    stone = texture_object(material, "StoneTex", capped(grounds["Stone"][0]), -1500, 600)
    pins = {"UV": uv, "W": world, "N": normal_ws, "Baked": baked, "Grass": grass, "Dirt": dirt, "Stone": stone,
            "GM": scalar(material, "GrassMetres", 3.0, -1200, 700), "DM": scalar(material, "DirtMetres", 2.5, -1200, 800),
            "SM": scalar(material, "StoneMetres", 2.0, -1200, 900),
            "GrassTint": vector(material, "GrassTint", (0.84, 1.1, 0.6, 1.0), -1200, 1000),
            "DirtTint": vector(material, "DirtTint", (1.15, 1.02, 0.86, 1.0), -1200, 1100),
            "StoneTint": vector(material, "StoneTint", (0.95, 0.95, 1.0, 1.0), -1200, 1200)}
    node = custom(material, BLEND, list(pins), -800, 0)
    for name, source in pins.items():
        mel.connect_material_expressions(source, "", node, name)
    mel.connect_material_property(node, "", unreal.MaterialProperty.MP_BASE_COLOR)
    roughness = scalar(material, "Roughness", 0.88, -600, 300)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(material)
    eal.save_loaded_asset(material)


# The nature pack's own leaf switches (local pack, adjusted here so a rebuild gets them back): the leaves between the
# camera and the trainer fade (the owner, 20/10: the canopies hid the trainer under a camera from above), and the
# trees move in the wind.
LEAF_SWITCHES = {"CameraOcclusion?": False, "UseWind?": True, "Tree Sway?": True}
LEAF_SCALARS = {"Occlusion Scale": 2.6, "Occlusion Fade Length": 260.0}


def leaf_fade():
    changed = 0
    for path in eal.list_assets(f"{SO}/Trees/Materials", recursive=True, include_folder=False):
        asset = eal.load_asset(path)
        if not isinstance(asset, unreal.MaterialInstanceConstant):
            continue
        switches = [str(n) for n in mel.get_static_switch_parameter_names(asset)]
        if "CameraOcclusion?" not in switches:
            continue
        for name, value in LEAF_SWITCHES.items():
            if name in switches:
                mel.set_material_instance_static_switch_parameter_value(asset, name, value)
        scalars = [str(n) for n in mel.get_scalar_parameter_names(asset)]
        for name, value in LEAF_SCALARS.items():
            if name in scalars:
                mel.set_material_instance_scalar_parameter_value(asset, name, value)
        mel.update_material_instance(asset)
        eal.save_loaded_asset(asset)
        changed += 1
    return changed


CANOPY_FADE = """
float keep = 1.0 - saturate(Fade) * 0.88;
float2 pix = Parameters.SvPosition.xy;
float noise = frac(52.9829189 * frac(dot(pix, float2(0.06711056, 0.00583715))));
return Mask * (keep > noise ? 1.0 : 0.0);
"""


def canopy_fade(master_path):
    """The pack's leaf master: its opacity mask goes through a dither by the tree's custom data 0 (UPTViewOcclusionSubsystem
    sets it on the trees near the trainer), once. A material may read only two collections: the pack's leaves use both."""
    material = eal.load_asset(master_path)
    if material is None:
        return False
    current = mel.get_material_property_input_node(material, unreal.MaterialProperty.MP_OPACITY_MASK)
    if isinstance(current, unreal.MaterialExpressionCustom) and current.get_editor_property("description") == "PTCanopyFade":
        return True  # patched already
    output = mel.get_material_property_input_node_output_name(material, unreal.MaterialProperty.MP_OPACITY_MASK)
    fade = custom(material, CANOPY_FADE, ["Mask", "Fade"], -400, 1400, unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    fade.set_editor_property("description", "PTCanopyFade")
    data = mel.create_material_expression(material, unreal.MaterialExpressionPerInstanceCustomData, -800, 1500)
    data.set_editor_property("data_index", 0)
    pins = {"Fade": data}
    if current is not None:
        mel.connect_material_expressions(current, output or "", fade, "Mask")
    else:
        one = mel.create_material_expression(material, unreal.MaterialExpressionConstant, -800, 1300)
        one.set_editor_property("r", 1.0)
        mel.connect_material_expressions(one, "", fade, "Mask")
    for pin, source in pins.items():
        mel.connect_material_expressions(source, "", fade, pin)
    mel.connect_material_property(fade, "", unreal.MaterialProperty.MP_OPACITY_MASK)
    mel.recompile_material(material)
    eal.save_loaded_asset(material)
    return True


def main():
    result = "OK"
    try:
        eal.make_directory(DEST)
        master = ground_master()
        made = ground_instances(master)
        # Fresh water (lakes, rivers) and the sea: darker than the pack's, so it reads from above (the owner, 20/10).
        blend_master()
        building_master()
        log(f"look: {grass_tones()} grass tones")
        log(f"look: {leaf_fade()} leaf materials with wind")
        log(f"look: canopy fade {'on' if canopy_fade(f'{SO}/Trees/Materials/M_Leaves') else 'not possible'} (the leaves around the trainer, above it)")
        if middle_look():
            # Middle path: a clear turquoise in the shallows that deepens slowly to a blue-green, a thin foam line and
            # glints (the owner, 26/10: the navy water looked dead; the shore's steps showed through).
            water("M_W01_Water", (0.12, 0.31, 0.29, 1.0), (0.025, 0.11, 0.15, 1.0), 5.0, 2.0, 420.0)
            water("M_W01_Ocean", (0.13, 0.35, 0.34, 1.0), (0.02, 0.10, 0.18, 1.0), 6.0, 6.0, 650.0)
        else:
            water("M_W01_Water", (0.03, 0.22, 0.30, 1.0), (0.01, 0.05, 0.12, 1.0), 12.0, 2.0)
            water("M_W01_Ocean", (0.03, 0.25, 0.34, 1.0), (0.01, 0.05, 0.13, 1.0), 15.0, 6.0)
        log(f"look: ground {', '.join(made)}; water and ocean")
    except Exception as error:  # a missing pack or a renamed node: say it, never half a result unseen
        unreal.log_error(f"[PT] {error}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
