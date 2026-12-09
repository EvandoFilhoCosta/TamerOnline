"""Reusable move silhouettes and looping body states, rebuilt from Niagara emitters.

UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/move_vfx_looks.py" -unattended -AllowCommandletRendering
Never use -nullrhi. Does not import creature data or capture pictures.
"""
import unreal

VFX_DIR = "/Game/TamerOnline/VFX/Looks"
EMITTERS = "/Niagara/DefaultAssets/Templates/Emitters"
PULSE = f"{VFX_DIR}/Emitters/SingleLoopingParticle"
SPOT = "/Game/TamerOnline/VFX/Moves/M_PT_MoveVfxParticle"
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

# Each mask is evaluated in a camera-facing sprite. Age is particle relative time:
# composite marks can animate without additional runtime code or texture assets.
MASKS = {
    "Streak": "float d=length(float2(p.x*1.1,p.y*15)); float m=pow(saturate(1-d),1.5);",
    "Ring": "float r=length(p); float m=1-smoothstep(.018,.045,abs(r-lerp(.16,.41,Age)));",
    "Claws": """float m=0;
        for(int i=0;i<3;i++) { float t=saturate((Age-i*.14)*5);
        float2 q=float2(p.x+p.y*.36,p.y+(i-1)*.22);
        float d=length(float2(q.x*1.35,q.y*28));
        m+=pow(saturate(1-d),1.2)*smoothstep(0,.08,Age-i*.14)*(1-smoothstep(.55,1,Age))
            *(1-smoothstep(-.4+t*.8,-.37+t*.8,q.x)); }""",
    "Flame": """float2 q=p; q.y+=.08;
        q.x+=sin(q.y*19-Time*23+Age*11)*.045+sin(q.y*37-Time*31)*.02;
        float width=lerp(.24,.035,saturate((.22-q.y)*1.8));
        float body=pow(saturate(1-abs(q.x)/width),.7)*(1-smoothstep(.22,.46,abs(q.y)));
        float core=pow(saturate(1-length((p-float2(0,.12))*float2(7,6))),.8);
        float m=max(body*(.8+.2*sin(Time*29+Age*17)),core);""",
    "HotCore": "float m=pow(saturate(1-length(p*2.5)),1.2);",
    "Glow": "float m=pow(saturate(1-length(p*2)),3)*.16;",
    "Jet": "float m=pow(saturate(1-length(p*float2(7,2.1))),.8);",
    "Droplet": "float m=pow(saturate(1-length(p*float2(5,2.7))),1.2);",
    "FlameTrail": """p/=max(.12,1-Age*.85);
        p.x+=sin(p.y*25-Time*24+Age*9)*.06;
        float m=pow(saturate(1-length(p*float2(4,2.3))),.85);""",
    "Cinder": "p/=max(.08,1-Age*.92); float m=pow(saturate(1-length(p*3)),.7);",
    "Flash": "float m=pow(saturate(1-length(p*2.3)),1.4)*(1-smoothstep(.08,.9,Age));",
    "AirArc": """float r=length(p*float2(1,1.4));
        float m=(1-smoothstep(.018,.055,abs(r-.34)))*smoothstep(-.25,.05,p.y);
        m*=1-smoothstep(.45,1,Age);""",
    "GroundRing": """float r=length(p*float2(1,2.1));
        float m=(1-smoothstep(.025,.065,abs(r-lerp(.09,.44,Age))))*(1-Age);""",
    "FlameImpact": """float r=length(p); float a=atan2(p.y,p.x);
        float edge=lerp(.08,.43,Age)+sin(a*13-Time*22)*.018;
        float ring=(1-smoothstep(.02,.065,abs(r-edge)))*(1-smoothstep(.6,1,Age));
        float flash=pow(saturate(1-r*3),1.2)*(1-smoothstep(.04,.3,Age));
        float m=max(ring,flash*2);""",
    "EmberComposite": """float ringWeight=smoothstep(48,100,max(Size.x,Size.y));
        float r=length(p); float a=atan2(p.y,p.x);
        float edge=lerp(.08,.43,Age)+sin(a*13-Time*22)*.018;
        float ring=(1-smoothstep(.02,.065,abs(r-edge)))*(1-smoothstep(.6,1,Age));
        float flash=pow(saturate(1-r*3),1.2)*(1-smoothstep(.04,.3,Age));
        float bit=pow(saturate(1-length(p/max(.08,1-Age*.92)*3)),.7);
        float m=lerp(bit,max(ring,flash*2),ringWeight);""",
    "Fangs": """float gap=lerp(.3,.055,smoothstep(0,.65,Age)); float m=0;
        for(int i=0;i<4;i++) { float x=p.x+(i-1.5)*.18;
        float y=abs(p.y)-gap; float width=.065*saturate((y+.12)/.24);
        m+= (1-smoothstep(width,width+.014,abs(x)))*(1-smoothstep(.12,.16,abs(y))); }
        m*=1-smoothstep(.65,1,Age);""",
    "Zigzag": """float x=(p.x+.5)*4; float zig=(abs(frac(x)-.5)*2-.5)*.37;
        float m=(1-smoothstep(.018,.045,abs(p.y-zig)))*(1-smoothstep(.32,.48,abs(p.x)));""",
    "Leaf": "float m=pow(saturate(1-length(p*float2(2.7,6)+float2(0,p.x*2))),1.2);",
    "Feather": """float shaft=1-smoothstep(.012,.025,abs(p.y));
        float vane=pow(saturate(1-length(p*float2(2.3,6))),1.2);
        float m=max(shaft*(1-smoothstep(.3,.46,abs(p.x))),vane*(.45+.55*abs(sin(p.x*65+p.y*25))));""",
    "SleepZ": """float h=1-smoothstep(.025,.045,abs(abs(p.y)-.28));
        h*=1-smoothstep(.24,.28,abs(p.x));
        float d=1-smoothstep(.025,.045,abs(p.x+p.y*.85));
        float m=max(h,d*(1-smoothstep(.26,.29,abs(p.y))));""",
    "Stars": """float m=0; for(int i=0;i<3;i++) {
        float a=Time*1.8+i*2.094; float2 q=p-float2(cos(a)*.31,sin(a)*.12);
        float r=length(q); float theta=atan2(q.y,q.x);
        float edge=.065+.027*cos(theta*5); m+=1-smoothstep(edge,edge+.012,r); }""",
    "Crystal": """float diamond=abs(p.x)*4+abs(p.y)*2.3;
        float m=(1-smoothstep(.8,1,diamond))*(.3+.7*(1-smoothstep(.02,.05,abs(p.x))));""",
    "Mist": """float r=length(p*float2(2,3));
        float m=pow(saturate(1-r),2)*(.22+.12*sin(p.x*22+Time*2)*sin(p.y*19-Time));""",
    "PoisonBubble": """float r=length(p); float pop=smoothstep(.65,.9,Age);
        float m=(1-smoothstep(.02,.05,abs(r-lerp(.25,.43,pop))))*(1-smoothstep(.88,1,Age));
        m+=pow(saturate(1-length((p-float2(-.11,-.13))*14)),2)*.7;""",
    "Paralysis": """float x=(p.x+.5)*4; float zig=(abs(frac(x)-.5)*2-.5)*.37;
        float m=(1-smoothstep(.015,.035,abs(p.y-zig)))*(1-smoothstep(.3,.47,abs(p.x)));
        m*=step(.42,frac(Time*1.5))*step(.18,frac(Time*13));""",
    "Shield": """float r=length(p); float m=(1-smoothstep(.012,.028,abs(r-.4)))*.55;
        m+=pow(saturate(1-r*2),3)*.06;""",
}


class StageFailed(Exception):
    pass


def log(message):
    unreal.log(f"[PT] {message}")


def build_material(name, mask):
    path = f"{VFX_DIR}/M_PT_Look{name}"
    material = eal.load_asset(path) if eal.does_asset_exist(path) else asset_tools.create_asset(
        f"M_PT_Look{name}", VFX_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise StageFailed(f"could not create {path}")
    mel.delete_all_material_expressions(material)
    node = mel.create_material_expression(material, unreal.MaterialExpressionCustom, -300, 0)
    palette = {
        "HotCore": "float3(1,.82,.35)",
        "Flame": "lerp(float3(1,.24,.015),float3(1,.8,.17),pow(saturate(m),3))",
        "FlameTrail": "lerp(lerp(float3(1,.75,.12),float3(1,.09,.005),saturate(Age*1.7)),float3(.055,.035,.03),smoothstep(.55,1,Age))",
        "Cinder": "lerp(float3(1,.85,.25),float3(.35,.008,.001),Age)",
        "EmberComposite": "lerp(lerp(float3(1,.85,.25),float3(.35,.008,.001),Age),float3(1,.28,.015),ringWeight)",
        "Flash": "float3(1,1,.9)",
    }.get(name, "Tint.rgb")
    node.set_editor_property("code", "float2 p=UV-.5; " + mask +
        " float fade=1-smoothstep(.72,1,Age);"
        f" float3 colour={palette};"
        " return (colour*Particle.rgb*m*9.6+lerp(colour,float3(1,1,.9),.8)*pow(saturate(m),5)*4.8)*Alpha*fade;")
    node.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    if name == "Mist":
        # Smoke needs extinction: additive dark pixels cannot darken the scene.
        node.set_editor_property("code", "float2 p=UV-.5; " + mask +
            " return float4(Tint.rgb*.025,saturate(m*2.8)*(1-smoothstep(.65,1,Age)));")
        node.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    sources = [
        ("UV", unreal.MaterialExpressionTextureCoordinate, ""),
        ("Tint", unreal.MaterialExpressionVectorParameter, ""),
        ("Particle", unreal.MaterialExpressionParticleColor, ""),
        ("Alpha", unreal.MaterialExpressionParticleColor, "A"),
        ("Age", unreal.MaterialExpressionParticleRelativeTime, ""),
        ("Time", unreal.MaterialExpressionTime, ""),
    ]
    if name == "EmberComposite":
        sources.append(("Size", unreal.MaterialExpressionParticleSize, ""))
    inputs = []
    for key, _, _ in sources:
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", key)
        inputs.append(entry)
    node.set_editor_property("inputs", inputs)
    for index, (key, cls, output) in enumerate(sources):
        source = mel.create_material_expression(material, cls, -800, index * 130)
        if key == "Tint":
            source.set_editor_property("parameter_name", "Tint")
            source.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
        if not mel.connect_material_expressions(source, output, node, key):
            raise StageFailed(f"{path}: could not connect {key}")
    if not mel.connect_material_property(node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise StageFailed(f"{path}: could not connect emissive")
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    if name == "Mist":
        material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        opacity = mel.create_material_expression(material, unreal.MaterialExpressionComponentMask, 0, 200)
        for channel in ("r", "g", "b"):
            opacity.set_editor_property(channel, False)
        opacity.set_editor_property("a", True)
        if not mel.connect_material_expressions(node, "", opacity, "") or not mel.connect_material_property(
                opacity, "", unreal.MaterialProperty.MP_OPACITY):
            raise StageFailed(f"{path}: could not connect smoke opacity")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    for usage in (unreal.MaterialUsage.MATUSAGE_NIAGARA_SPRITES, unreal.MaterialUsage.MATUSAGE_NIAGARA_RIBBONS):
        mel.set_base_material_usage(material, usage)
    mel.recompile_material(material)
    errors = unreal.PTEditorLevelLibrary.get_material_compile_errors(material)
    if errors:
        raise StageFailed(f"{path}: {errors}")
    if not eal.save_asset(path, only_if_is_dirty=False):
        raise StageFailed(f"could not save {path}")
    return material


def fountain(rate, life, size, speed, radius=5, axis="0,0,1", angle=12, origin="0,0,0"):
    return [f"SpawnRate={rate}", f"Lifetime Min={life*.8}", f"Lifetime Max={life}",
            f"Uniform Sprite Size Min={size*.7}", f"Uniform Sprite Size Max={size}",
            f"RandomRangeFloat.Minimum={speed*.7}", f"RandomRangeFloat.Maximum={speed}",
            f"Sphere Radius={radius}", f"Cone Axis={axis}", f"Cone Angle={angle}",
            f"Position Offset={origin}", "GravityForce.Gravity=0,0,0",
            "Sprite Rotation Angle Min=0", "Sprite Rotation Angle Max=0"]


def single(size, life, loop=5):
    # A stationary one-particle burst exposes a real finite lifetime. The engine's
    # SingleLoopingParticle uses a fixed lifetime mode that ignores min/max edits.
    return ["Spawn Count=1", f"Uniform Sprite Size Min={size}", f"Uniform Sprite Size Max={size}",
            f"Lifetime Min={life}", f"Lifetime Max={life}", "Sphere Radius=0",
            "RandomRangeFloat.Minimum=0", "RandomRangeFloat.Maximum=0", "GravityForce.Gravity=0,0,0",
            "Sprite Rotation Angle Min=0", "Sprite Rotation Angle Max=0",
            f"Loop Duration={loop}", f"Loop Count Limit={2147483647 if loop < life else 1}"]


def burst(count, size, speed, life=.4):
    return [f"Spawn Count={count}", f"Lifetime Min={life*.7}", f"Lifetime Max={life}",
            f"Uniform Sprite Size Min={size*.6}", f"Uniform Sprite Size Max={size}",
            f"RandomRangeFloat.Minimum={speed*.6}", f"RandomRangeFloat.Maximum={speed}",
            "Sphere Radius=4", "GravityForce.Gravity=0,0,0", "Loop Duration=5"]


def hanging(rate, size, box, origin="0,0,0", life=1.2):
    return [f"SpawnRate={rate}", f"Uniform Sprite Size Min={size*.8}",
            f"Uniform Sprite Size Max={size}", f"Box Size={box}",
            f"Position Offset={origin}", f"Lifetime Min={life*.8}", f"Lifetime Max={life}",
            "WindForce.Wind Speed=0,0,8", "WindForce.Scale=0.4"]


def scoped(emitter, values):
    return [f"{emitter}:{value}" for value in values]


# material, templates, local space, overrides. Slash uses dense world-space streaks
# rather than a Ribbon: the library cannot author ribbon links/width bindings.
LOOKS = {
    "ClawMarks": ("Claws", ["SingleLoopingParticle"], True, single(110, .44)),
    "Fireball": ("Flame", ["SingleLoopingParticle", "Fountain"], True,
                 ["SingleLoopingParticle:"+v for v in single(48, .22, .18)] +
                 ["Fountain:"+v for v in fountain(95, .18, 24, 35)] + ["Fountain:LocalSpace=0"]),
    "WaterJet": ("Jet", ["Fountain"], True, fountain(240, .4, 17, 1100, 4, "1,0,0", 7)),
    "VineWhip": ("Streak", ["Fountain"], False, fountain(430, .2, 40, 7, 2)),
    "ImpactBurst": ("Streak", ["OmnidirectionalBurst"], True, burst(18, 48, 240, .28)),
    "Fangs": ("Fangs", ["SingleLoopingParticle"], True, single(95, .42)),
    "WingSlash": ("Feather", ["Fountain"], False, fountain(180, .3, 58, 20, 6)),
    "Stinger": ("Streak", ["SingleLoopingParticle"], True, single(65, .18, .15)),
    "Spark": ("Zigzag", ["Fountain"], False, fountain(70, .12, 65, 25, 6)),
    "MouthGlow": ("spot", ["SingleLoopingParticle"], True, single(34, .22)),
    "Embers": ("Flame", ["OmnidirectionalBurst"], True, burst(20, 28, 170, .48)),
    "Splash": ("Ring", ["OmnidirectionalBurst"], True, burst(26, 30, 220, .4)),
    "LeafBits": ("Leaf", ["OmnidirectionalBurst"], True, burst(14, 30, 140, .5)),
    "DustRing": ("Ring", ["SingleLoopingParticle"], True, single(125, .35)),
    "Feathers": ("Feather", ["OmnidirectionalBurst"], True, burst(12, 38, 95, .6)),
    "Prick": ("Streak", ["OmnidirectionalBurst"], True, burst(5, 40, 70, .5)),
    "Sparks": ("Zigzag", ["OmnidirectionalBurst"], True, burst(7, 55, 100, .5)),
    "ElectricPop": ("Zigzag", ["OmnidirectionalBurst"], True, burst(14, 65, 180, .5)),
    "FlameStream": ("Flame", ["Fountain", "SingleLoopingParticle"], True,
                    scoped("Fountain", fountain(320, .5, 65, 1100, 12, "1,0,0", 10)) +
                    scoped("SingleLoopingParticle", single(72, .24, .18))),
    "DragonStream": ("TintedFlame", ["Fountain", "HangingParticulates"], True,
                     scoped("Fountain", fountain(240, .5, 56, 1150, 10, "1,0,0", 9)) +
                     scoped("HangingParticulates", hanging(65, 28, "420,45,45", "210,0,0", .35))),
    "WaterBlast": ("Jet", ["Fountain", "HangingParticulates"], True,
                   scoped("Fountain", fountain(380, .55, 70, 1300, 18, "1,0,0", 9)) +
                   scoped("HangingParticulates", hanging(90, 35, "500,55,55", "250,0,0", .4))),
    "Bubbles": ("PoisonBubble", ["Fountain"], True, fountain(22, .65, 48, 65, 22, "1,0,0", 24)),
    "DragonFire": ("TintedFlame", ["SingleLoopingParticle", "Fountain"], True,
                   scoped("SingleLoopingParticle", single(88, .3, .22)) +
                   scoped("Fountain", fountain(100, .4, 40, 28, 10) + ["LocalSpace=0"])),
    "FireRing": ("FlameImpact", ["SingleLoopingParticle", "Fountain"], True,
                 scoped("SingleLoopingParticle", single(260, 1.1)) +
                 scoped("Fountain", fountain(140, .45, 48, 75, 100, angle=8))),
    "LeafStorm": ("Leaf", ["Fountain"], True,
                  fountain(95, .65, 48, 650, 16, "1,0,0", 32) +
                  ["Sprite Rotation Angle Min=-180", "Sprite Rotation Angle Max=180"]),
    "PoisonCloud": ("Mist", ["Fountain", "HangingParticulates"], True,
                    scoped("Fountain", fountain(55, 1.1, 95, 160, 45, "1,0,0", 45)) +
                    scoped("HangingParticulates", hanging(45, 18, "170,130,90", "85,0,0", 1.0))),
    "SleepCloud": ("Mist", ["Fountain", "HangingParticulates"], True,
                   scoped("Fountain", fountain(40, 1.2, 110, 115, 50, "1,0,0", 50)) +
                   scoped("HangingParticulates", hanging(24, 24, "180,140,100", "90,0,0", 1.1))),
    "SunBeam": ("Streak", ["Fountain", "SingleLoopingParticle"], True,
                scoped("Fountain", fountain(600, .6, 110, 1800, 9, "1,0,0", 2)) +
                scoped("SingleLoopingParticle", single(85, .3, .22))),
    "WindGust": ("AirArc", ["Fountain"], True,
                 fountain(35, .65, 100, 540, 28, "1,0,0", 20) +
                 ["Sprite Rotation Angle Min=-35", "Sprite Rotation Angle Max=35"]),
    "FairySparkle": ("Stars", ["Fountain", "HangingParticulates"], True,
                     scoped("Fountain", fountain(65, .75, 40, 430, 24, "1,0,0", 24)) +
                     scoped("HangingParticulates", hanging(12, 110, "240,70,50", "120,0,0", .65))),
    "PsyWaves": ("Ring", ["SingleLoopingParticle"], True, single(180, .6, .24)),
    "ThunderStrike": ("Zigzag", ["SingleLoopingParticle", "Fountain"], True,
                      scoped("SingleLoopingParticle", single(170, .22, .16)) +
                      scoped("Fountain", fountain(120, .18, 110, 35, 12))),
    "RockShot": ("TintedCinder", ["Fountain"], True,
                 fountain(24, .6, 60, 45, 18, "1,0,0", 20) +
                 ["Sprite Rotation Angle Min=-180", "Sprite Rotation Angle Max=180"]),
    "MudShot": ("Droplet", ["Fountain"], True, fountain(60, .5, 42, 90, 14, "1,0,0", 18)),
    "IceShot": ("Crystal", ["Fountain"], True,
                fountain(32, .45, 58, 95, 12, "1,0,0", 14) +
                ["Sprite Rotation Angle Min=-30", "Sprite Rotation Angle Max=30"]),
}
STATES = {
    "Poison": ("PoisonBubble", ["Fountain"], True, fountain(12, 1.4, 22, 32, 38)),
    "Burn": ("Flame", ["Fountain"], True, fountain(35, .65, 35, 65, 38)),
    "Paralysis": ("Paralysis", ["Fountain"], True, fountain(24, .18, 42, 8, 48, angle=180)),
    "Sleep": ("SleepZ", ["Fountain"], True, fountain(1.4, 2.4, 33, 22, 8, origin="0,0,25")),
    "Confusion": ("Stars", ["SingleLoopingParticle"], True, single(125, .9, .85) + ["Position Offset=0,0,75"]),
    "Freeze": ("Crystal", ["Fountain"], True, fountain(18, 1.1, 40, 1, 48, angle=180)),
    "Buff": ("Streak", ["Fountain"], True, fountain(20, .8, 40, 65, 40)),
    "Shield": ("Shield", ["SingleLoopingParticle"], True, single(160, 1.1, 1)),
    "Debuff": ("Streak", ["Fountain"], True, fountain(13, 1.1, 28, 30, 38, "0,0,-1")),
    "Shadow": ("Mist", ["Fountain"], True, fountain(20, 1.4, 90, 18, 48)),
}

# The builder binds Tint on every renderer. Replacing a renderer's material keeps
# that binding, allowing a core, smoke and fragments in the same reusable system.
LAYERS = {
    ("Look", "FlameStream"): {"SingleLoopingParticle": "HotCore"},
    ("Look", "DragonStream"): {"HangingParticulates": "Stars"},
    ("Look", "WaterBlast"): {"HangingParticulates": "Droplet"},
    ("Look", "DragonFire"): {"Fountain": "TintedCinder"},
    ("Look", "FireRing"): {"Fountain": "Flame"},
    ("Look", "PoisonCloud"): {"HangingParticulates": "TintedCinder"},
    ("Look", "SleepCloud"): {"HangingParticulates": "Glow"},
    ("Look", "SunBeam"): {"SingleLoopingParticle": "Flash"},
    ("Look", "FairySparkle"): {"HangingParticulates": "AirArc"},
    ("Look", "Fireball"): {"SingleLoopingParticle": "spot"},
    ("Look", "WaterJet"): {"Fountain": "spot", "OmnidirectionalBurst": "Streak"},
    ("Look", "Embers"): {"HangingParticulates": "Mist"},
    ("State", "Poison"): {"HangingParticulates": "Streak"},
    ("State", "Burn"): {"HangingParticulates": "Mist", "OmnidirectionalBurst": "spot"},
    ("State", "Freeze"): {"HangingParticulates": "Mist"},
}


def layered_specs():
    # Work on new lists so repeated main() calls in an editor session stay identical.
    looks = {key: (m, list(t), local, list(o)) for key, (m, t, local, o) in LOOKS.items()}
    states = {key: (m, list(t), local, list(o)) for key, (m, t, local, o) in STATES.items()}
    for collection, name, base_emitter in (
            (looks, "WaterJet", "Fountain"), (looks, "Embers", "OmnidirectionalBurst"),
            (states, "Poison", "Fountain"), (states, "Burn", "Fountain"), (states, "Freeze", "Fountain")):
        m, t, local, o = collection[name]
        collection[name] = (m, t, local, scoped(base_emitter, o))
    looks["WaterJet"][1].append("OmnidirectionalBurst")
    looks["WaterJet"][3].extend(scoped("OmnidirectionalBurst", burst(12, 22, 150, .3)))
    for collection, name, rate, size, box, origin in (
            (looks, "Embers", 9, 65, "30,30,25", "0,0,12"),
            (states, "Poison", 4, 18, "60,60,45", "0,0,-12"),
            (states, "Burn", 7, 70, "65,65,35", "0,0,30"),
            (states, "Freeze", 10, 75, "95,95,8", "0,0,-55")):
        collection[name][1].append("HangingParticulates")
        collection[name][3].extend(scoped("HangingParticulates", hanging(rate, size, box, origin)))
    states["Burn"][1].append("OmnidirectionalBurst")
    states["Burn"][3].extend(scoped("OmnidirectionalBurst", burst(5, 10, 55, .6) +
                                  ["Loop Duration=0.7", "Loop Count Limit=2147483647"]))
    states["Poison"][3].extend(scoped("HangingParticulates", [
        "WindForce.Wind Speed=0,0,-15", "Sprite Rotation Angle Min=90", "Sprite Rotation Angle Max=90"]))
    # These body lines point vertically instead of using the template's random angle.
    for name in ("Buff", "Debuff"):
        states[name][3].extend(["Sprite Rotation Angle Min=90", "Sprite Rotation Angle Max=90"])
    # Scope single-template specifications before adding independent layers.
    for collection in (looks, states):
        for name, (m, t, local, o) in list(collection.items()):
            if len(t) == 1:
                collection[name] = (m, t, local, scoped(t[0], o))

    def add(collection, name, emitter, material, values):
        collection[name][1].append(emitter)
        collection[name][3].extend(scoped(emitter, values))
        LAYERS.setdefault(("Look" if collection is looks else "State", name), {})[emitter] = material

    # Detached flame bits shrink and cool; the core and halo follow the projectile.
    looks["Fireball"] = ("FlameTrail", ["SingleLoopingParticle", "Fountain"], True,
        scoped("SingleLoopingParticle", single(84, .24, .18)) +
        scoped("Fountain", fountain(180, .52, 44, 28, 10) + ["LocalSpace=0"]))
    LAYERS[("Look", "Fireball")] = {"SingleLoopingParticle": "HotCore"}
    add(looks, "Fireball", "HangingParticulates", "Glow", hanging(16, 170, "5,5,5", life=.18))
    add(looks, "Fireball", "OmnidirectionalBurst", "Cinder", burst(12, 13, 85, .48) +
        ["Loop Duration=0.16", "Loop Count Limit=2147483647", "LocalSpace=0", "GravityForce.Gravity=0,0,-110"])
    looks["MouthGlow"] = ("Flash", ["SingleLoopingParticle"], True, scoped("SingleLoopingParticle", single(85, .45)))
    add(looks, "MouthGlow", "OmnidirectionalBurst", "Cinder", burst(9, 15, 110, .4))
    looks["Embers"] = ("EmberComposite", ["OmnidirectionalBurst"], True,
        scoped("OmnidirectionalBurst", burst(32, 24, 240, .65) + ["GravityForce.Gravity=0,0,-380"]))
    LAYERS[("Look", "Embers")] = {"OmnidirectionalBurst": "Cinder"}
    add(looks, "Embers", "SingleLoopingParticle", "FlameImpact", single(180, .48))
    add(looks, "Embers", "HangingParticulates", "Mist", hanging(14, 95, "45,45,25", "0,0,15", .65))
    add(looks, "ClawMarks", "OmnidirectionalBurst", "Streak", burst(10, 24, 180, .32))
    add(looks, "ClawMarks", "HangingParticulates", "Glow", hanging(8, 135, "15,15,5", life=.25))
    add(looks, "Fangs", "OmnidirectionalBurst", "Flash", burst(6, 48, 90, .22))
    add(looks, "Fangs", "HangingParticulates", "Glow", hanging(8, 140, "8,8,8", life=.22))
    add(looks, "ImpactBurst", "SingleLoopingParticle", "Flash", single(145, .22))
    add(looks, "ImpactBurst", "HangingParticulates", "GroundRing", hanging(6, 225, "5,5,1", "0,0,-40", .36))
    add(looks, "ImpactBurst", "Fountain", "Crystal", fountain(60, .32, 16, 160, 10, angle=70) + ["GravityForce.Gravity=0,0,-500"])
    # Keep the jet dense without exceeding a few hundred live particles.
    looks["WaterJet"][3][:] = scoped("Fountain", fountain(200, .4, 30, 1100, 5, "1,0,0", 7)) + scoped("OmnidirectionalBurst", burst(24, 38, 220, .35))
    LAYERS[("Look", "WaterJet")]["Fountain"] = "Jet"
    add(looks, "WaterJet", "HangingParticulates", "Droplet", hanging(30, 25, "150,18,18", life=.3))
    add(looks, "Splash", "SingleLoopingParticle", "GroundRing", single(210, .4))
    add(looks, "Splash", "Fountain", "Droplet", fountain(80, .35, 14, 230, 10, angle=60) + ["GravityForce.Gravity=0,0,-480"])
    add(looks, "VineWhip", "OmnidirectionalBurst", "Leaf", burst(16, 36, 150, .45))
    add(looks, "VineWhip", "SingleLoopingParticle", "Zigzag", single(140, .25))
    add(looks, "WingSlash", "SingleLoopingParticle", "AirArc", single(175, .38))
    add(looks, "WingSlash", "OmnidirectionalBurst", "Feather", burst(12, 36, 130, .5))
    add(looks, "Stinger", "OmnidirectionalBurst", "Crystal", burst(4, 36, 40, .2))
    add(looks, "Stinger", "HangingParticulates", "Glow", hanging(12, 100, "4,4,4", life=.15))
    add(looks, "Spark", "SingleLoopingParticle", "Zigzag", single(100, .16, .12))
    add(looks, "Spark", "OmnidirectionalBurst", "Flash", burst(8, 34, 100, .2))
    add(looks, "ElectricPop", "SingleLoopingParticle", "Flash", single(135, .4))
    add(states, "Paralysis", "SingleLoopingParticle", "Paralysis", single(125, .3, .25))
    add(states, "Sleep", "HangingParticulates", "Glow", hanging(3, 65, "15,15,15", "0,0,45", 1.2))
    add(states, "Confusion", "HangingParticulates", "Glow", hanging(4, 110, "20,20,5", "0,0,75", .5))
    return looks, states


def build_system(name, spec, materials, prefix="Look"):
    material, templates, local, overrides = spec
    dest = f"{VFX_DIR}/NS_PT_{prefix}_{name}"
    report = unreal.PTNiagaraBuildLibrary.build_tinted_system(
        [PULSE if t == "SingleLoopingParticle" else f"{EMITTERS}/{t}" for t in templates],
        dest, materials[material], local, overrides, [])
    for line in report.splitlines():
        log(f"{prefix} {name}: {line}")
    if any(line.startswith("ERROR") for line in report.splitlines()) or not eal.does_asset_exist(dest):
        raise StageFailed(f"{dest}: build failed")
    layers = LAYERS.get((prefix, name), {})
    if layers:
        system = eal.load_asset(dest)
        found = set()
        for renderer in unreal.ObjectIterator(unreal.NiagaraSpriteRendererProperties):
            if not renderer.get_path_name().startswith(system.get_path_name() + ":"):
                continue
            emitter = renderer.get_outer().get_name()
            if emitter in layers:
                renderer.set_editor_property("material", materials[layers[emitter]])
                found.add(emitter)
        if found != set(layers):
            raise StageFailed(f"{dest}: missing material layers {set(layers)-found}")
        if not eal.save_loaded_asset(system, only_if_is_dirty=False):
            raise StageFailed(f"could not save layered system {dest}")
        log(f"{prefix} {name}: bound material layers {sorted(found)}")


def main():
    result = "OK"
    try:
        eal.make_directory(VFX_DIR)
        eal.make_directory(f"{VFX_DIR}/Emitters")
        if not eal.does_asset_exist(PULSE):
            template = unreal.load_object(None, f"{EMITTERS}/OmnidirectionalBurst.OmnidirectionalBurst")
            if template is None or asset_tools.duplicate_asset("SingleLoopingParticle", f"{VFX_DIR}/Emitters", template) is None:
                raise StageFailed("could not create finite pulse emitter")
            if not eal.save_asset(PULSE, only_if_is_dirty=False):
                raise StageFailed("could not save finite pulse emitter")
        materials = {name: build_material(name, mask) for name, mask in MASKS.items()}
        # Reuse silhouettes without the fire palette baked into their original materials.
        materials["TintedFlame"] = build_material("TintedFlame", MASKS["Flame"])
        materials["TintedCinder"] = build_material("TintedCinder", MASKS["Cinder"])
        materials["spot"] = eal.load_asset(SPOT)
        if materials["spot"] is None:
            raise StageFailed(f"missing existing particle spot {SPOT}")
        looks, states = layered_specs()
        for name, spec in looks.items():
            build_system(name, spec, materials)
        for name, spec in states.items():
            build_system(name, spec, materials, "State")
    except Exception as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
