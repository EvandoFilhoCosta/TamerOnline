"""The user's block 6 (2026-10-02): calibrate the L_Dev light so it isn't blown out (no Lumen, ADR-001).

Run headless (editor closed):
  UnrealEditor-Cmd.exe TamerOnline.uproject -run=pythonscript -script="C:/games/TamerOnline/Tools/unreal/m2b6_dev_lighting.py"

Why it was blown out: auto exposure is off (ADR-001, manual exposure), so the default fixed exposure (EV100 about 0,
with r.DefaultFeature.AutoExposure.Bias=1) lit the 10 lux sun scene about two stops too bright. The fix, per area as
arte.md §7 asks: one unbound PostProcessVolume with Manual exposure (no physical camera) and a negative compensation,
plus a warm sun and a cool sky fill (arte.md §6). Idempotent: the volume is found by its tag.

All numbers are PROVISIONAL, judged by eye at the gameplay camera; change them here and run again.
The last log line is "[PT] RESULT: OK" or "[PT] RESULT: FAILED".
"""
import unreal

MAP_PATH = "/Game/TamerOnline/Maps/L_Dev"
VOLUME_TAG = "PT_DevExposure"
VOLUME_LABEL = "PT_DevExposure"

# Manual exposure: EV compensation applied to EV100 0 (physical camera off). -2 puts a 10 lux sun near the incident
# meter's EV100 2 (E x 100 / 250 = 4 -> log2 = 2).
EXPOSURE_COMPENSATION = -2.0
BLOOM_INTENSITY = 0.4          # subtle: the flame and inlays glow, nothing smears
SUN_INTENSITY_LUX = 10.0
SUN_COLOR = unreal.Color(r=255, g=240, b=219, a=255)   # warm sunlit side (arte.md §6); FColor is sRGB
SKY_INTENSITY = 1.0
SKY_COLOR = unreal.Color(r=209, g=224, b=255, a=255)   # cool blue-gray fill in the shade

eal = unreal.EditorAssetLibrary
actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


class StageFailed(Exception):
    pass


def log(msg):
    unreal.log(f"[PT] {msg}")


def error(msg):
    unreal.log_error(f"[PT] {msg}")


def by_label(label):
    return next((a for a in actors_sub.get_all_level_actors() if a.get_actor_label() == label), None)


def exposure_volume():
    found = [a for a in actors_sub.get_all_level_actors() if a.actor_has_tag(VOLUME_TAG)]
    volume = found[0] if found else actors_sub.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 300))
    if volume is None:
        raise StageFailed("could not place the exposure volume")
    volume.set_actor_label(VOLUME_LABEL)
    volume.set_folder_path("M1/Lighting")
    if VOLUME_TAG not in [str(t) for t in volume.tags]:
        volume.tags = list(volume.tags) + [VOLUME_TAG]
    volume.set_editor_property("unbound", True)
    settings = volume.get_editor_property("settings")
    for prop, value in (
        ("override_auto_exposure_method", True), ("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL),
        ("override_auto_exposure_apply_physical_camera_exposure", True), ("auto_exposure_apply_physical_camera_exposure", False),
        ("override_auto_exposure_bias", True), ("auto_exposure_bias", EXPOSURE_COMPENSATION),
        ("override_bloom_intensity", True), ("bloom_intensity", BLOOM_INTENSITY),
    ):
        settings.set_editor_property(prop, value)
    volume.set_editor_property("settings", settings)
    return volume


def main():
    result = "OK"
    try:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        if world is None or world.get_path_name().split(".")[0] != MAP_PATH:
            if not level_sub.load_level(MAP_PATH):
                raise StageFailed(f"could not load {MAP_PATH}")
        sun = by_label("Sun")
        sky = by_label("SkyLight")
        if sun is None or sky is None:
            raise StageFailed("the Sun or SkyLight actor is missing (Tools/unreal/m1_build_dev_map.py places them)")
        light = sun.get_component_by_class(unreal.DirectionalLightComponent)
        light.set_editor_property("intensity", SUN_INTENSITY_LUX)
        light.set_editor_property("light_color", SUN_COLOR)
        sky_comp = sky.get_component_by_class(unreal.SkyLightComponent)
        sky_comp.set_editor_property("intensity", SKY_INTENSITY)
        sky_comp.set_editor_property("light_color", SKY_COLOR)
        sky_comp.recapture_sky()
        exposure_volume()
        if not level_sub.save_current_level():
            raise StageFailed(f"could not save {MAP_PATH}")
        log(f"L_Dev light: manual exposure {EXPOSURE_COMPENSATION:+.1f} EV, bloom {BLOOM_INTENSITY}, sun {SUN_INTENSITY_LUX} lux warm, "
            f"sky {SKY_INTENSITY} cool")
    except StageFailed as failure:
        error(str(failure))
        result = "FAILED"
    log(f"RESULT: {result}")


main()
