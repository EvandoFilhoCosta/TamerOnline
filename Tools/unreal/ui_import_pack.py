"""UI stage, step 1: import the first pieces of the user's art pack (docs/UI, docs/gdd/ui.md §4).

Idempotent. Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/ui_import_pack.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/ui_import_pack.py"
Needs m2s4_creature_assets.py (BP_SelectionRing) and m1b_click_to_move_assets.py (BP_ClickMarker) run before.

What it does:
1. Mouse cursors: copies the pack's 64 px PNGs to Content/Slate/Cursors (hardware cursors are plain files, always
   cooked). DefaultEngine.ini [/Script/Engine.UserInterfaceSettings] HardwareCursors maps them (hotspot top-left).
2. Textures, with the pack's settings (group UI, UserInterface2D, no mips, sRGB, never stream):
   the 18 type icons -> /Game/TamerOnline/UI/Icons/Types, the ground rings and markers -> /Game/TamerOnline/UI/Ground.
3. M_PT_GroundMark (unlit, translucent, one texture, a tint, an optional spin) and one instance per ring and marker.
4. Wires them: BP_SelectionRing uses the attack ring, BP_ClickMarker the destination marker.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import os
import struct
import zlib

import unreal

PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
PACK = os.path.join(PROJECT, "docs", "UI", "icones")
CURSOR_DIR = os.path.join(PROJECT, "Content", "Slate", "Cursors")

# pack file -> cursor file (DefaultEngine.ini names them)
CURSORS = {
    "padrao.png": "PT_Cursor_Default.png",
    "espada.png": "PT_Cursor_Attack.png",
    "espada-alvo.png": "PT_Cursor_AttackTarget.png",
    "falar.png": "PT_Cursor_Talk.png",
    "pegar.png": "PT_Cursor_Take.png",
    "capturar.png": "PT_Cursor_Capture.png",
    "bloqueado.png": "PT_Cursor_Blocked.png",
}

# The cursor's size on screen, as a fraction of the pack's 64 px art (the user found it too big: 0.65 = 35 % smaller).
# Hardware cursors are plain image files, so the size is baked here: change the number and run the script again
# (PT_UI_ONLY=cursors in the environment runs only this step).
CURSOR_SCALE = 0.65

TYPES_DIR = "/Game/TamerOnline/UI/Icons/Types"
GROUND_DIR = "/Game/TamerOnline/UI/Ground"
MATERIAL = f"{GROUND_DIR}/M_PT_GroundMark"
# pack file -> (texture name, instance name, tint, spin in turns per second)
GROUND = {
    "anel-ataque.png": ("T_PT_Ring_Attack", "MI_PT_Ring_Attack", (1.0, 1.0, 1.0), 0.05),
    "anel-foco.png": ("T_PT_Ring_Focus", "MI_PT_Ring_Focus", (1.0, 1.0, 1.0), 0.05),
    "anel-aliado.png": ("T_PT_Ring_Ally", "MI_PT_Ring_Ally", (1.0, 1.0, 1.0), 0.05),
    "anel-branco-para-tingir.png": ("T_PT_Ring_White", "MI_PT_Ring_White", (1.0, 1.0, 1.0), 0.05),
    "marcador-destino.png": ("T_PT_Mark_Destination", "MI_PT_Mark_Destination", (1.0, 1.0, 1.0), 0.0),
    "marcador-ataque.png": ("T_PT_Mark_Attack", "MI_PT_Mark_Attack", (1.0, 1.0, 1.0), 0.0),
}
RING_BP = "/Game/TamerOnline/Core/BP_SelectionRing"
MARKER_BP = "/Game/TamerOnline/Core/BP_ClickMarker"
MARKER_SCALE = unreal.Vector(0.6, 0.6, 0.02)

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def read_png(path):
    """An 8-bit RGBA, non-interlaced PNG as (width, height, rows of bytes). The pack's cursors are all that."""
    data = open(path, "rb").read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise StageFailed(f"{path} is not a PNG")
    pos, width, height, idat = 8, 0, 0, b""
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + length]
        if kind == b"IHDR":
            width, height, depth, color, _, _, interlace = struct.unpack(">IIBBBBB", body)
            if depth != 8 or color != 6 or interlace != 0:
                raise StageFailed(f"{path}: only 8-bit RGBA non-interlaced PNGs are handled")
        elif kind == b"IDAT":
            idat += body
        pos += 12 + length
    raw = zlib.decompress(idat)
    stride, rows, previous = width * 4, [], bytearray(width * 4)
    for y in range(height):
        start = y * (stride + 1)
        kind, line = raw[start], bytearray(raw[start + 1:start + 1 + stride])
        for i in range(stride):
            left = line[i - 4] if i >= 4 else 0
            up = previous[i]
            corner = previous[i - 4] if i >= 4 else 0
            if kind == 1:
                line[i] = (line[i] + left) & 255
            elif kind == 2:
                line[i] = (line[i] + up) & 255
            elif kind == 3:
                line[i] = (line[i] + (left + up) // 2) & 255
            elif kind == 4:
                p = left + up - corner
                pa, pb, pc = abs(p - left), abs(p - up), abs(p - corner)
                line[i] = (line[i] + (left if pa <= pb and pa <= pc else up if pb <= pc else corner)) & 255
        rows.append(line)
        previous = line
    return width, height, rows


def write_png(path, width, height, rows):
    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF)
    raw = b"".join(b"\x00" + bytes(row) for row in rows)
    with open(path, "wb") as out:
        out.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
                  + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def scale_png(source, target, scale):
    """Area-averaged (alpha-weighted) downscale, so the thin outline of a cursor survives."""
    width, height, rows = read_png(source)
    new_w, new_h = max(1, round(width * scale)), max(1, round(height * scale))
    out = []
    for y in range(new_h):
        y0, y1 = y * height / new_h, (y + 1) * height / new_h
        line = bytearray(new_w * 4)
        for x in range(new_w):
            x0, x1 = x * width / new_w, (x + 1) * width / new_w
            total = [0.0, 0.0, 0.0]
            alpha = area = 0.0
            for sy in range(int(y0), min(height, int(y1) + 1)):
                wy = min(y1, sy + 1) - max(y0, sy)
                if wy <= 0:
                    continue
                for sx in range(int(x0), min(width, int(x1) + 1)):
                    wx = min(x1, sx + 1) - max(x0, sx)
                    if wx <= 0:
                        continue
                    weight = wx * wy
                    a = rows[sy][sx * 4 + 3] / 255.0
                    for c in range(3):
                        total[c] += rows[sy][sx * 4 + c] * a * weight
                    alpha += a * weight
                    area += weight
            for c in range(3):
                line[x * 4 + c] = int(round(total[c] / alpha)) if alpha > 0 else 0
            line[x * 4 + 3] = int(round(255 * alpha / area)) if area > 0 else 0
        out.append(line)
    write_png(target, new_w, new_h, out)
    return new_w, new_h


def copy_cursors():
    os.makedirs(CURSOR_DIR, exist_ok=True)
    size = (0, 0)
    for source, target in CURSORS.items():
        path = os.path.join(PACK, "cursores", source)
        if not os.path.isfile(path):
            raise StageFailed(f"{path} not found: extract the pack into docs/UI first")
        size = scale_png(path, os.path.join(CURSOR_DIR, target), CURSOR_SCALE)
    log(f"{len(CURSORS)} cursors written to Content/Slate/Cursors at {size[0]} x {size[1]} px (scale {CURSOR_SCALE})")


def import_texture(path, folder, name):
    if not os.path.isfile(path):
        raise StageFailed(f"{path} not found")
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    asset_tools.import_asset_tasks([task])
    texture = eal.load_asset(f"{folder}/{name}")
    if texture is None:
        raise StageFailed(f"could not import {path}")
    texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property("srgb", True)
    texture.set_editor_property("never_stream", True)
    eal.save_asset(f"{folder}/{name}", only_if_is_dirty=False)
    return texture


def import_types():
    folder = os.path.join(PACK, "tipos")
    files = sorted(f for f in os.listdir(folder) if f.lower().endswith(".png"))
    for file in files:
        # tipo-fogo.png -> T_PT_Type_fogo (the key is the pack's own name; the HUD maps a type tag to it later)
        key = os.path.splitext(file)[0].replace("tipo-", "").replace("-", "_")
        import_texture(os.path.join(folder, file), TYPES_DIR, f"T_PT_Type_{key}")
    log(f"{len(files)} type icons in {TYPES_DIR}")
    return len(files)


def build_material(default_texture):
    material = eal.load_asset(MATERIAL) if eal.does_asset_exist(MATERIAL) else None
    if material is None:
        material = asset_tools.create_asset("M_PT_GroundMark", GROUND_DIR, unreal.Material, unreal.MaterialFactoryNew())
        if material is None:
            raise StageFailed(f"could not create {MATERIAL}")
    mel.delete_all_material_expressions(material)

    def expr(cls, x, y):
        return mel.create_material_expression(material, cls, x, y)

    # UVs turned around the centre by Time x Spin (0 = still).
    time = expr(unreal.MaterialExpressionTime, -1500, 200)
    spin = expr(unreal.MaterialExpressionScalarParameter, -1500, 350)
    spin.set_editor_property("parameter_name", "Spin")
    spin.set_editor_property("default_value", 0.0)
    turn = expr(unreal.MaterialExpressionMultiply, -1300, 250)
    mel.connect_material_expressions(time, "", turn, "A")
    mel.connect_material_expressions(spin, "", turn, "B")
    rotator = expr(unreal.MaterialExpressionRotator, -1100, 100)
    rotator.set_editor_property("speed", 6.2831853)  # one turn per unit of Time x Spin
    mel.connect_material_expressions(turn, "", rotator, "Time")

    mark = expr(unreal.MaterialExpressionTextureSampleParameter2D, -850, 100)
    mark.set_editor_property("parameter_name", "Mark")
    mark.set_editor_property("texture", default_texture)
    mel.connect_material_expressions(rotator, "", mark, "UVs")

    tint = expr(unreal.MaterialExpressionVectorParameter, -850, -150)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    color = expr(unreal.MaterialExpressionMultiply, -550, -50)
    mel.connect_material_expressions(mark, "RGB", color, "A")
    mel.connect_material_expressions(tint, "", color, "B")
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(mark, "A", unreal.MaterialProperty.MP_OPACITY)

    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    mel.recompile_material(material)
    eal.save_asset(MATERIAL, only_if_is_dirty=False)
    log(f"{MATERIAL}: unlit translucent ground mark (Mark, Tint, Spin)")
    return material


def build_ground():
    textures = {}
    for file, (texture_name, _, _, _) in GROUND.items():
        textures[file] = import_texture(os.path.join(PACK, "cursores", file), GROUND_DIR, texture_name)
    material = build_material(textures["anel-branco-para-tingir.png"])
    instances = {}
    for file, (_, instance_name, tint, spin) in GROUND.items():
        path = f"{GROUND_DIR}/{instance_name}"
        instance = eal.load_asset(path) if eal.does_asset_exist(path) else asset_tools.create_asset(
            instance_name, GROUND_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        if instance is None:
            raise StageFailed(f"could not create {path}")
        mel.set_material_instance_parent(instance, material)
        mel.set_material_instance_texture_parameter_value(instance, "Mark", textures[file])
        mel.set_material_instance_vector_parameter_value(instance, "Tint", unreal.LinearColor(*tint, 1.0))
        mel.set_material_instance_scalar_parameter_value(instance, "Spin", spin)
        mel.update_material_instance(instance)
        eal.save_asset(path, only_if_is_dirty=False)
        instances[instance_name] = instance
    log(f"{len(instances)} ground marks in {GROUND_DIR}")
    return instances


def wire(instances):
    ring_bp = eal.load_asset(RING_BP) if eal.does_asset_exist(RING_BP) else None
    marker_bp = eal.load_asset(MARKER_BP) if eal.does_asset_exist(MARKER_BP) else None
    if ring_bp is None or marker_bp is None:
        raise StageFailed("BP_SelectionRing or BP_ClickMarker not found: run m2s4_creature_assets.py and m1b_click_to_move_assets.py first")
    ring = unreal.get_default_object(ring_bp.generated_class()).get_editor_property("mesh")
    ring.set_material(0, instances["MI_PT_Ring_Attack"])
    unreal.BlueprintEditorLibrary.compile_blueprint(ring_bp)
    eal.save_asset(RING_BP, only_if_is_dirty=False)

    marker = unreal.get_default_object(marker_bp.generated_class()).get_editor_property("mesh")
    marker.set_material(0, instances["MI_PT_Mark_Destination"])
    marker.set_editor_property("relative_scale3d", MARKER_SCALE)
    unreal.BlueprintEditorLibrary.compile_blueprint(marker_bp)
    eal.save_asset(MARKER_BP, only_if_is_dirty=False)
    log("BP_SelectionRing = the attack ring; BP_ClickMarker = the destination marker")


def main():
    result = "OK"
    try:
        copy_cursors()
        if os.environ.get("PT_UI_ONLY", "") != "cursors":
            import_types()
            wire(build_ground())
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
