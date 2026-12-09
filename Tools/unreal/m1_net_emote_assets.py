"""Stage 2 assets: the placeholder emote montage, the emote set and the BP_Trainer wiring (ADR-003, docs/gdd/rede.md).

Idempotent: the in-place sequence, the montage and the data asset are created once and re-configured on every run.
The only deletion: a montage that plays anything other than the in-place sequence (e.g. the pre-fix one built from
MM_Attack_01, which has root motion) is deleted and rebuilt at the same path, because Python can't edit its segments.
Run inside the editor (Output Log > Python):  py "C:/games/TamerOnline/Tools/unreal/m1_net_emote_assets.py"
Needs the Stage 2 C++ (UPTEmoteSet, UPTEmoteComponent on APTTrainerCharacter) built.
"""
import unreal

EMOTE_DIR = "/Game/TamerOnline/Emotes"
MONTAGE_PATH = f"{EMOTE_DIR}/AM_PT_Emote_Cheer"
EMOTE_SET_PATH = f"{EMOTE_DIR}/DA_PT_Emotes"
TRAINER_BP = "/Game/TamerOnline/Core/BP_Trainer"

# Placeholder: the UE5 mannequin has no emote, so a short unarmed attack stands in for a "cheer".
# MM_Attack_01 has root motion (a lunge). Emotes always play in place, so the montage is built from an in-place copy:
# root motion off, root bone forced to the reference pose. The engine asset itself is never modified.
SOURCE_ANIM = "/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01"
INPLACE_ANIM_PATH = f"{EMOTE_DIR}/AS_PT_Emote_Cheer_InPlace"
FALLBACK_SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
BLEND_TIME = 0.2
EMOTE_ID = "Cheer"

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[PT] {msg}")


def warn(msg):
    unreal.log_warning(f"[PT] {msg}")


def error(msg):
    unreal.log_error(f"[PT] {msg}")


def split(path):
    return path.rsplit("/", 1)


# --- 1. AS_PT_Emote_Cheer_InPlace + AM_PT_Emote_Cheer: montage on DefaultGroup.DefaultSlot (ABP_Unarmed has that
#        slot, full body), playing the in-place sequence ---------------------------------------------------------------
def set_blend(montage, prop):
    try:
        blend = montage.get_editor_property(prop)
        blend.set_editor_property("blend_time", BLEND_TIME)
        montage.set_editor_property(prop, blend)
    except Exception as exc:  # the property layout of FAlphaBlend is engine-owned
        warn(f"could not set {prop} on the montage ({exc}); set it by hand to {BLEND_TIME} s")


def build_inplace_anim():
    """AS_PT_Emote_Cheer_InPlace: a copy of SOURCE_ANIM that never moves the body (re-configured on every run)."""
    anim = eal.load_asset(INPLACE_ANIM_PATH) if eal.does_asset_exist(INPLACE_ANIM_PATH) else None
    if anim is None:
        if not eal.does_asset_exist(SOURCE_ANIM):
            error(f"{SOURCE_ANIM} not found")
            return None
        anim = eal.duplicate_asset(SOURCE_ANIM, INPLACE_ANIM_PATH)
        if anim is None:
            error(f"could not duplicate {SOURCE_ANIM} to {INPLACE_ANIM_PATH}")
            return None
        log(f"created {INPLACE_ANIM_PATH} from {SOURCE_ANIM}")

    anim.set_editor_property("enable_root_motion", False)
    anim.set_editor_property("force_root_lock", True)
    lock = getattr(unreal.RootMotionRootLock, "REF_POSE", None) or getattr(unreal.RootMotionRootLock, "RefPose")
    anim.set_editor_property("root_motion_root_lock", lock)
    eal.save_asset(INPLACE_ANIM_PATH, only_if_is_dirty=False)
    log(f"{INPLACE_ANIM_PATH}: root motion off, root locked to the reference pose")
    return anim


def montage_source(montage):
    """The sequence the montage's first segment plays, or None."""
    try:
        tracks = montage.get_editor_property("slot_anim_tracks")
        segments = tracks[0].get_editor_property("anim_track").get_editor_property("anim_segments")
        return segments[0].get_editor_property("anim_reference")
    except Exception:
        return None


def build_montage(anim):
    montage = eal.load_asset(MONTAGE_PATH) if eal.does_asset_exist(MONTAGE_PATH) else None
    if montage is not None:
        source = montage_source(montage)
        if source is None or source.get_path_name() != anim.get_path_name():
            # SlotAnimTracks is read-only from Python, so a montage that plays another sequence is rebuilt at the same
            # path. DA_PT_Emotes references it by path and keeps working.
            log(f"{MONTAGE_PATH} plays {source.get_name() if source else 'nothing'}; rebuilding it from {anim.get_name()}")
            if not eal.delete_asset(MONTAGE_PATH):
                error(f"could not delete {MONTAGE_PATH}; delete it by hand and run again")
                return None
            montage = None
    if montage is None:
        skeleton = None
        try:
            skeleton = anim.get_editor_property("skeleton")
        except Exception:
            pass
        skeleton = skeleton or eal.load_asset(FALLBACK_SKELETON)

        factory = unreal.AnimMontageFactory()
        factory.set_editor_property("target_skeleton", skeleton)
        factory.set_editor_property("source_animation", anim)
        folder, name = split(MONTAGE_PATH)
        montage = asset_tools.create_asset(name, folder, unreal.AnimMontage, factory)
        if montage is None:
            error(f"could not create {MONTAGE_PATH}")
            return None
        log(f"created {MONTAGE_PATH} from {anim.get_name()}")
    else:
        log(f"{MONTAGE_PATH} already plays {anim.get_name()}; re-configuring")

    set_blend(montage, "blend_in")
    set_blend(montage, "blend_out")
    eal.save_asset(MONTAGE_PATH, only_if_is_dirty=False)
    return montage


# --- 2. DA_PT_Emotes: the emote set (index 0 = the quick emote on IA_Emote) ----------------------------------------
def build_emote_set(montage):
    emote_set = eal.load_asset(EMOTE_SET_PATH) if eal.does_asset_exist(EMOTE_SET_PATH) else None
    if emote_set is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.PTEmoteSet)
        folder, name = split(EMOTE_SET_PATH)
        emote_set = asset_tools.create_asset(name, folder, unreal.PTEmoteSet, factory)
        if emote_set is None:
            error(f"could not create {EMOTE_SET_PATH}")
            return None
        log(f"created {EMOTE_SET_PATH}")

    cheer = unreal.PTEmoteDefinition()
    cheer.set_editor_property("id", EMOTE_ID)
    cheer.set_editor_property("montage", montage)
    emote_set.set_editor_property("emotes", [cheer])
    eal.save_asset(EMOTE_SET_PATH, only_if_is_dirty=False)
    log(f"DA_PT_Emotes: [0] {EMOTE_ID} -> {montage.get_name()}")
    return emote_set


# --- 3. BP_Trainer: Emote.EmoteSet ----------------------------------------------------------------------------------
def wire_trainer(emote_set):
    bp = eal.load_asset(TRAINER_BP)
    if not bp:
        error(f"{TRAINER_BP} not found")
        return
    cdo = unreal.get_default_object(bp.generated_class())
    emote = cdo.get_editor_property("emote")
    if emote is None:
        error("BP_Trainer has no Emote component; rebuild the C++ (Stage 2) and restart the editor")
        return
    emote.set_editor_property("emote_set", emote_set)
    eal.save_asset(TRAINER_BP, only_if_is_dirty=False)
    log(f"BP_Trainer.Emote.EmoteSet = {emote_set.get_name()}")


def main():
    anim = build_inplace_anim()
    if not anim:
        return
    montage = build_montage(anim)
    if not montage:
        return
    emote_set = build_emote_set(montage)
    if not emote_set:
        return
    wire_trainer(emote_set)
    log("Stage 2 emote assets done")


main()
