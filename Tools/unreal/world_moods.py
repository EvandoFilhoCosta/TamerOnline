"""The mood of each kind of place (ADR-025 §10, docs/gdd/arte.md §12): lighting, sky fill, fog and grading as data.

Idempotent. Run with the editor closed:
  UnrealEditor-Cmd.exe "C:/games/TamerOnline/TamerOnline.uproject" -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/world_moods.py" -unattended -nullrhi
or in the editor (Output Log > Python): py "C:/games/TamerOnline/Tools/unreal/world_moods.py"
Needs the C++ built (UPTBiomeMood, APTMoodVolume) and m2b8_biomes.py run before (the test biomes of L_Dev).

1. One UPTBiomeMood per kind of place in /Game/TamerOnline/World/Moods. There is no day and night cycle: a place always
   looks like itself. The numbers are PROVISIONAL, to be judged on screen by the user; change them here and run again.
2. L_Dev: a height fog actor (the moods drive it), one mood volume over the whole map (Forest) and one over each test
   biome strip (Ice = Snow, Fire = Volcano, Rock = Ghost), so walking between them shows the change.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

MOODS_DIR = "/Game/TamerOnline/World/Moods"
MAP_PATH = "/Game/TamerOnline/Maps/L_Dev"
TAG = "PT_Mood"

# name: sun color, sun lux, sun pitch, sun yaw, sky color, sky intensity, fog color, fog density,
#       exposure compensation, saturation, contrast, tint, blend seconds
MOODS = {
    # Daytime, strong contrast, green and alive; open shadows (a strong sky fill) so the floor reads from above.
    "Forest": ((1.0, 0.96, 0.86), 11.0, -58.0, -35.0, (0.78, 0.90, 1.0), 1.7, (0.55, 0.70, 0.60), 0.006, -2.0, 1.18, 1.10, (1.0, 1.0, 0.97), 2.0),
    # Aurora, Route 1 and Verdélia use Forest via world01_build.py's shared World01 mood volume.
    # Route 2 (PROVISIONAL): cooler sun/fill than Route 1's Forest, greener tint and denser green haze.
    # Keep open shadows and the same exposure; the owner's map script will place its volume, not L_Dev.
    "Route2": ((0.94, 0.97, 1.0), 10.0, -58.0, -35.0, (0.74, 0.92, 1.0), 1.8, (0.48, 0.72, 0.58), 0.008, -2.0, 1.20, 1.10, (0.97, 1.03, 0.98), 2.0),
    # The islands (L_Pirate, 27/10: "the same light as L_World01"): Forest's sun, angle and sky; the packs' sand and
    # wood are darker than World01's grass and stone, so a stop more exposure, a stronger fill and a lighter sea haze.
    "Island": ((1.0, 0.95, 0.84), 11.0, -58.0, -35.0, (0.80, 0.90, 1.0), 2.2, (0.62, 0.78, 0.88), 0.004, -1.0, 1.20, 1.08, (1.02, 1.0, 0.96), 2.0),
    # Overcast and cold, never dark: a weak sun, a big cool fill, pale fog, less color.
    "Snow": ((0.85, 0.90, 1.0), 5.0, -65.0, -20.0, (0.85, 0.92, 1.0), 2.6, (0.80, 0.87, 0.95), 0.03, -2.1, 0.80, 0.94, (0.94, 0.98, 1.05), 2.5),
    # The Ghost island: dark and atmospheric, a low violet moon-like sun, thick dark fog.
    "Ghost": ((0.55, 0.50, 0.90), 4.5, -35.0, 140.0, (0.45, 0.38, 0.70), 1.1, (0.16, 0.11, 0.26), 0.03, -1.6, 0.70, 1.12, (0.92, 0.88, 1.05), 3.0),
    # Desert: a high hot sun, warm fill, dust in the air.
    "Desert": ((1.0, 0.90, 0.70), 14.0, -70.0, -60.0, (1.0, 0.93, 0.80), 1.4, (0.90, 0.75, 0.50), 0.01, -2.2, 1.05, 1.05, (1.04, 1.0, 0.92), 2.0),
    # The deserted island of ruins (Psychic): a low pink-violet light.
    "Ruins": ((1.0, 0.70, 0.85), 7.0, -25.0, 60.0, (0.75, 0.60, 0.95), 1.3, (0.60, 0.40, 0.70), 0.015, -2.0, 1.10, 1.05, (1.03, 0.96, 1.05), 2.5),
    # Volcanic ground (the Fire test strip): red light from low, smoke.
    "Volcano": ((1.0, 0.60, 0.40), 6.0, -40.0, 10.0, (0.60, 0.35, 0.30), 1.0, (0.35, 0.12, 0.06), 0.025, -2.1, 1.05, 1.12, (1.05, 0.95, 0.90), 2.5),
}
# L_Dev volumes: label, mood, center, half size, priority, whole map
VOLUMES = (
    ("Mood_WholeMap_Forest", "Forest", (0.0, 0.0, 300.0), (500.0, 500.0, 500.0), 0, True),
    ("Mood_Rock_Ghost", "Ghost", (2900.0, -1333.0, 300.0), (900.0, 666.0, 1500.0), 10, False),
    ("Mood_Fire_Volcano", "Volcano", (2900.0, 0.0, 300.0), (900.0, 666.0, 1500.0), 10, False),
    ("Mood_Ice_Snow", "Snow", (2900.0, 1333.0, 300.0), (900.0, 666.0, 1500.0), 10, False),
)
BOX_HALF = 500.0  # APTMoodVolume's box before scaling
AMBIENT_CUBEMAP = "/Engine/EngineResources/GrayLightTextureCube"

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def color(rgb):
    return unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0)


def build_moods():
    eal.make_directory(MOODS_DIR)
    assets = {}
    for name, (sun, lux, pitch, yaw, sky, sky_i, fog, fog_d, exposure, saturation, contrast, tint, blend) in MOODS.items():
        path = f"{MOODS_DIR}/DA_PT_Mood_{name}"
        mood = eal.load_asset(path) if eal.does_asset_exist(path) else None
        if mood is None:
            factory = unreal.DataAssetFactory()
            factory.set_editor_property("data_asset_class", unreal.PTBiomeMood)
            mood = asset_tools.create_asset(f"DA_PT_Mood_{name}", MOODS_DIR, unreal.PTBiomeMood, factory)
        if mood is None:
            raise StageFailed(f"could not create {path}")
        values = unreal.PTMoodValues()
        values.set_editor_property("sun_color", color(sun))
        values.set_editor_property("sun_intensity", lux)
        values.set_editor_property("sun_pitch", pitch)
        values.set_editor_property("sun_yaw", yaw)
        values.set_editor_property("sky_color", color(sky))
        values.set_editor_property("sky_intensity", sky_i)
        values.set_editor_property("fog_color", color(fog))
        values.set_editor_property("fog_density", fog_d)
        values.set_editor_property("exposure_compensation", exposure)
        values.set_editor_property("saturation", saturation)
        values.set_editor_property("contrast", contrast)
        values.set_editor_property("tint", color(tint))
        mood.set_editor_property("values", values)
        mood.set_editor_property("blend_seconds", blend)
        eal.save_asset(path, only_if_is_dirty=False)
        assets[name] = mood
    log(f"{len(assets)} moods in {MOODS_DIR}")
    return assets


def place_in_dev_map(assets):
    if not level_sub.load_level(MAP_PATH):
        raise StageFailed(f"could not open {MAP_PATH}")
    for actor in [a for a in actors_sub.get_all_level_actors() if a.actor_has_tag(TAG)]:
        actors_sub.destroy_actor(actor)

    fog = actors_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0.0, 0.0, 0.0))
    fog.set_actor_label("Mood_HeightFog")
    fog.set_folder_path("World/Mood")
    fog.tags = list(fog.tags) + [TAG]
    component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    component.set_editor_property("fog_density", 0.0)  # the moods set it; outside every volume there is none
    component.set_editor_property("fog_height_falloff", 0.2)
    component.set_mobility(unreal.ComponentMobility.MOVABLE)

    # The sky light is the fill in the shade. Capturing the sky gave almost nothing (the shadows came out black, which
    # the user pointed at): a flat gray cubemap makes it a plain ambient light that the moods tint and scale.
    for sky in [a for a in actors_sub.get_all_level_actors() if isinstance(a, unreal.SkyLight)]:
        sky_component = sky.get_component_by_class(unreal.SkyLightComponent)
        sky_component.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
        sky_component.set_editor_property("cubemap", unreal.load_asset(AMBIENT_CUBEMAP))
        sky_component.set_editor_property("real_time_capture", False)

    for label, mood, center, half, priority, whole in VOLUMES:
        volume = actors_sub.spawn_actor_from_class(unreal.PTMoodVolume, unreal.Vector(*center))
        if volume is None:
            raise StageFailed(f"could not place {label}")
        volume.set_actor_label(label)
        volume.set_folder_path("World/Mood")
        volume.tags = list(volume.tags) + [TAG]
        volume.set_actor_scale3d(unreal.Vector(half[0] / BOX_HALF, half[1] / BOX_HALF, half[2] / BOX_HALF))
        volume.set_editor_property("mood", assets[mood])
        volume.set_editor_property("priority", priority)
        volume.set_editor_property("whole_map", whole)
    if not level_sub.save_current_level():
        raise StageFailed(f"could not save {MAP_PATH}")
    log(f"L_Dev: a height fog and {len(VOLUMES)} mood volumes")


def main():
    result = "OK"
    try:
        place_in_dev_map(build_moods())
    except StageFailed as failure:
        unreal.log_error(f"[PT] {failure}")
        result = "FAILED"
    log(f"RESULT: {result}")


main()
