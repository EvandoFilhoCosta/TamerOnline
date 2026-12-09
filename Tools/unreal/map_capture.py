"""The maps' pictures from above (2026-10-14, ui.md 7.1 and 2.1: the big map and the minimap's ground).

For each map of MAPS: opens it, frames everything built of static meshes, puts an orthographic scene capture straight
above it (the top of the picture is +X, where the game's camera looks; its right is +Y) and saves the picture as
/Game/TamerOnline/UI/Maps/T_PT_Map_<Map> (ours: committed; the maps are made only of project materials). The framing
(center and size in cm) is logged as the line to paste into DefaultGame.ini [/Script/PTUI.PTMapSettings].

Idempotent. Headless (a renderer is needed: never -nullrhi):
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/map_capture.py" -unattended -AllowCommandletRendering
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import os
import struct
import zlib

import unreal

MAPS = ("/Game/TamerOnline/Maps/L_Starter", "/Game/TamerOnline/Maps/L_Dev")
FOLDER = "/Game/TamerOnline/UI/Maps"
SOURCE_DIR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art", "UI", "Maps")
LONG_SIDE = 2048  # pixels on the picture's long side
MARGIN = 300.0    # cm around what is built

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(message):
    unreal.log(f"[PT] {message}")


def make_opaque(path):
    """The capture writes alpha 0 everywhere: the PNG is rewritten with every pixel opaque (8-bit RGBA only)."""
    data = open(path, "rb").read()
    pos, chunks, idat = 8, [], b""
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + length]
        if kind == b"IDAT":
            idat += body
        else:
            chunks.append((kind, body))
        pos += 12 + length
    width, height, depth, colour = struct.unpack(">IIBB", chunks[0][1][:10])
    if depth != 8 or colour != 6:
        raise RuntimeError(f"{path}: expected 8-bit RGBA, got depth {depth} colour type {colour}")
    raw, stride = zlib.decompress(idat), width * 4
    rows, previous = [], bytearray(stride)
    for y in range(height):
        start = y * (stride + 1)
        kind, row = raw[start], bytearray(raw[start + 1:start + 1 + stride])
        if kind == 1:
            for i in range(4, stride):
                row[i] = (row[i] + row[i - 4]) & 255
        elif kind == 2:
            for i in range(stride):
                row[i] = (row[i] + previous[i]) & 255
        elif kind == 3:
            for i in range(stride):
                row[i] = (row[i] + (((row[i - 4] if i >= 4 else 0) + previous[i]) >> 1)) & 255
        elif kind == 4:
            for i in range(stride):
                a, b, c = (row[i - 4] if i >= 4 else 0), previous[i], (previous[i - 4] if i >= 4 else 0)
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                row[i] = (row[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        previous = row
        opaque = bytearray(row)
        opaque[3::4] = b"\xff" * width
        rows.append(b"\x00" + bytes(opaque))
    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF)
    out = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", chunks[0][1]) + chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b"")
    open(path, "wb").write(out)


def frame(world):
    meshes = [a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.StaticMeshActor)]
    if not meshes:
        raise RuntimeError("nothing built of static meshes")
    origin, extent = unreal.GameplayStatics.get_actor_array_bounds(meshes, False)
    return origin, extent


def capture(map_path):
    name = map_path.rsplit("/", 1)[1]
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(map_path)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    origin, extent = frame(world)
    span_x = 2.0 * extent.x + 2.0 * MARGIN  # up the picture
    span_y = 2.0 * extent.y + 2.0 * MARGIN  # across the picture
    if span_x >= span_y:
        height, width = LONG_SIDE, max(64, int(round(LONG_SIDE * span_y / span_x / 4.0)) * 4)
    else:
        width, height = LONG_SIDE, max(64, int(round(LONG_SIDE * span_x / span_y / 4.0)) * 4)
    # The picture's own aspect decides the final span (a pixel is square).
    span_y = span_x * width / height if span_x >= span_y else span_y
    span_x = span_y * height / width

    target_path = f"{FOLDER}/RT_PT_MapCapture"
    if eal.does_asset_exist(target_path):
        eal.delete_asset(target_path)
    factory = unreal.TextureRenderTargetFactoryNew()
    target = asset_tools.create_asset("RT_PT_MapCapture", FOLDER, unreal.TextureRenderTarget2D, factory)
    target.set_editor_property("size_x", width)
    target.set_editor_property("size_y", height)
    target.set_editor_property("render_target_format", unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)

    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    top = origin.z + extent.z + 5000.0
    camera = actors.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(origin.x, origin.y, top), unreal.Rotator(0.0, -90.0, 0.0))
    try:
        component = camera.get_component_by_class(unreal.SceneCaptureComponent2D)
        component.set_editor_property("projection_type", unreal.CameraProjectionMode.ORTHOGRAPHIC)
        component.set_editor_property("ortho_width", span_y)
        component.set_editor_property("texture_target", target)
        # The materials' own colours, no light and no shadow: a map reads better flat (and needs no exposure).
        component.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_BASE_COLOR)
        component.set_editor_property("capture_every_frame", False)
        component.set_editor_property("capture_on_movement", False)
        component.capture_scene()
        lit = sum(1 for gx in range(16) for gy in range(16)
                  if sum(unreal.RenderingLibrary.read_render_target_pixel(world, target, (gx * width) // 16, (gy * height) // 16).to_tuple()[:3]) > 0)
        log(f"{name}: {lit} of 256 sample pixels have something")
        texture_name = f"T_PT_Map_{name}"
        texture_path = f"{FOLDER}/{texture_name}"
        # The render target is written out as a picture (Art/UI/Maps, the source) and imported as the texture: a
        # texture made straight from the target comes out black in a commandlet.
        os.makedirs(SOURCE_DIR, exist_ok=True)
        unreal.RenderingLibrary.export_render_target(world, target, SOURCE_DIR, f"{texture_name}.png")
        make_opaque(os.path.join(SOURCE_DIR, f"{texture_name}.png"))
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", os.path.join(SOURCE_DIR, f"{texture_name}.png"))
        task.set_editor_property("destination_path", FOLDER)
        task.set_editor_property("destination_name", texture_name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", False)
        asset_tools.import_asset_tasks([task])
        texture = eal.load_asset(texture_path)
        if texture is None:
            raise RuntimeError(f"{name}: the picture was not imported")
        texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
        texture.set_editor_property("srgb", True)
        texture.set_editor_property("compression_no_alpha", True)  # the capture leaves alpha at 0: the picture is opaque
        eal.save_loaded_asset(texture, only_if_is_dirty=False)
    finally:
        actors.destroy_actor(camera)
    eal.delete_asset(target_path)
    log(f"{name}: {width}x{height}; ini line: +Maps=(Map=\"{name}\",Picture=\"{texture_path}.{texture_name}\",Center=(X={origin.x:.0f},Y={origin.y:.0f}),Size=(X={span_x:.0f},Y={span_y:.0f}))")


def main():
    global MAPS, FOLDER, SOURCE_DIR
    result = "OK"
    # PT_MAP_CAPTURE=/Game/_LocalWorld01/L_World01: a local map (git-ignored), its picture kept local too (beside the
    # map, and its source in Saved/MapPictures), never in /Game/TamerOnline or Art/.
    wanted = [m.strip() for m in os.environ.get("PT_MAP_CAPTURE", "").split(",") if m.strip()]
    if wanted:
        MAPS = tuple(wanted)
        if all(m.startswith("/Game/_Local") for m in wanted):
            FOLDER = wanted[0].rsplit("/", 1)[0] + "/UI"
            SOURCE_DIR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "MapPictures")
    try:
        if not eal.does_directory_exist(FOLDER):
            eal.make_directory(FOLDER)
        # The first capture of a session comes out empty (the renderer is still waking up): the first map is taken
        # twice, the second time for real.
        for map_path in (MAPS[0],) + MAPS:
            capture(map_path)
    except Exception as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


if __name__ == "__main__":
    main()
