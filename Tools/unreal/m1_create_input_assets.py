"""Creates (or updates) the M1 Enhanced Input assets: input actions, the 3 mapping contexts and DA_PT_InputConfig.

Idempotent: existing assets are loaded and their mappings rewritten, so running it twice gives the same result.
Run inside the editor (Output Log > Python):  py "C:/games/TamerOnline/Tools/unreal/m1_create_input_assets.py"
Bindings: Vol. 1 ch. 9 (docs/prompts/M1-ch09-11.md), ADR-002, and the C13 input audit (docs/gdd/controles.md).
The on-screen touch buttons are written by m1c13_touch_controls.py; run it after this one.
PT.UI.Input.DeviceCoverage checks the result: every action is bound on every device or has a reason below.
"""
import unreal

ACTIONS_DIR = "/Game/TamerOnline/Input/Actions"
CONTEXTS_DIR = "/Game/TamerOnline/Input/Contexts"
CONFIG_PATH = "/Game/TamerOnline/Input/DA_PT_InputConfig"

VT = unreal.InputActionValueType
BOOL, AXIS1D, AXIS2D = VT.BOOLEAN, VT.AXIS1D, VT.AXIS2D

# Name -> value type. IA_SwitchTarget is an addition to the brief (ADR-002).
ACTIONS = {
    "IA_Move": AXIS2D,
    "IA_Zoom": AXIS1D,
    "IA_SelectTarget": BOOL,
    "IA_SwitchTarget": AXIS2D,
    "IA_Interact": BOOL,
    **{f"IA_Skill{i}": BOOL for i in range(1, 9)},  # eight moves on the bar since 2026-10-11
    "IA_ThrowBall": BOOL,
    "IA_QuickItem": BOOL,
    "IA_ItemWheel": BOOL,  # the quick items' wheel (ui.md 4.5, 2026-10-14): the gamepad only, D-pad Right held
    "IA_TogglePartner": BOOL,
    **{f"IA_Party{i}": BOOL for i in range(1, 7)},
    "IA_Emote": BOOL,
    "IA_Bag": BOOL,  # M3: opens and closes the bag panel (docs/gdd/itens.md)
    "IA_Dex": BOOL,  # M4: opens and closes the creature index panel (docs/gdd/bestiary.md)
    "IA_Moves": BOOL,  # M4: opens and closes the moves panel of a creature (docs/gdd/golpes.md)
    "IA_Menu": BOOL,  # the menu (2026-10-22): Esc, Start
    "IA_Map": BOOL,  # the map (2026-10-22): M; on the gamepad it is IA_Dex held
    # ADR-025 (2026-10-08), the gamepad layout: the bar's cursor, and the modifier of attacks 5 and up.
    "IA_TeamPrevious": BOOL,
    "IA_TeamNext": BOOL,
    "IA_SkillModifier": BOOL,
    "IA_CycleBall": BOOL,  # the next kind of ball becomes the one IA_ThrowBall throws (2026-10-11)
    "IA_PartnerStay": BOOL,  # M4 (Vol. 2 ch. 6.3): the partner stays where it is, or comes back
    "IA_ToggleCamera": BOOL,  # the top-down camera or the third-person one (the owner, 26/10)
    "IA_DirectControl": BOOL,  # the trainer hides in the creature and the player steers it, anywhere (the owner, 26/10)
}

# Retired in the C13 audit: the party wheel replaces cycling (docs/gdd/equipe.md). Deleted if nothing references them.
RETIRED_ACTIONS = ["IA_PartyPrev", "IA_PartyNext"]

# Keys held for systems that don't exist yet. No row below may use them (the script stops if one does).
RESERVED = {
    "C": "party wheel, keyboard (M4, docs/gdd/equipe.md)",
}

JOYSTICK = "covered by the virtual joystick (UPTVirtualJoystick injects IA_Move)"
PICK_BY_WHEEL = ("not applicable: on the gamepad D-pad Up / Down move the party bar's cursor (IA_TeamPrevious / "
                 "IA_TeamNext) and RT (IA_TogglePartner) releases or swaps to that slot (ADR-025)")
PICK_DIRECTLY = "not applicable: F1-F6 (or a click on the party bar) pick the slot directly"
FIVE_AND_SIX = "not applicable: attacks 5 to 8 have their own keys (5 to 8) and their own on-screen buttons"

PICK_BY_TAP = "covered by the party bar: tapping a slot asks for that creature (UPTPartyBarWidget, equipe.md)"
NO_POINTER = ("not applicable: no pointer. The focus service picks the nearest valid target in front of the trainer; "
              "IA_SwitchTarget changes it")

# (action, device, reason): the devices an action is deliberately not bound on (CLAUDE.md "Input on every device").
DEVICE = unreal.PTInputDevice
NOT_APPLICABLE = [
    ("IA_SwitchTarget", DEVICE.KEYBOARD_MOUSE, "not applicable: the mouse picks the target (hover shows the attack "
                                               "cursor, LMB selects exactly that creature; ADR-013, 2026-10-02). "
                                               "Cycling stays on gamepad and touch, which have no pointer"),
    ("IA_Zoom", DEVICE.GAMEPAD, "not applicable: the right stick switches targets; fixed camera distance on gamepad "
                                "(D4 console). A camera-distance option comes with the options menu"),
    ("IA_SelectTarget", DEVICE.GAMEPAD, NO_POINTER),
    *[(f"IA_Party{i}", DEVICE.GAMEPAD, PICK_BY_WHEEL) for i in range(1, 7)],
    ("IA_Move", DEVICE.TOUCH, JOYSTICK),
    ("IA_Zoom", DEVICE.TOUCH, "covered by the two-finger pinch on UPTTouchControlsWidget"),
    ("IA_SelectTarget", DEVICE.TOUCH, NO_POINTER + ". Tap-to-select comes with tap-to-move (M10)"),
    ("IA_Interact", DEVICE.TOUCH, "covered by the interaction prompt: tapping it injects IA_Interact (Vol. 1 ch. 13)"),
    *[(f"IA_Party{i}", DEVICE.TOUCH, PICK_BY_TAP) for i in range(1, 7)],
    ("IA_TeamPrevious", DEVICE.KEYBOARD_MOUSE, PICK_DIRECTLY),
    ("IA_TeamNext", DEVICE.KEYBOARD_MOUSE, PICK_DIRECTLY),
    ("IA_TeamPrevious", DEVICE.TOUCH, PICK_BY_TAP),
    ("IA_TeamNext", DEVICE.TOUCH, PICK_BY_TAP),
    ("IA_SkillModifier", DEVICE.KEYBOARD_MOUSE, FIVE_AND_SIX),
    ("IA_SkillModifier", DEVICE.TOUCH, FIVE_AND_SIX),
    # The user's answer of 2026-10-22: Start is the menu; the bag is a tile of it on the gamepad. View tapped is the
    # index and View held the map (IA_Dex). On touch the HUD's icon buttons open the menu and the map.
    ("IA_Bag", DEVICE.GAMEPAD, "not applicable: on the gamepad the bag is a tile of the menu (Start, IA_Menu)"),
    ("IA_Map", DEVICE.GAMEPAD, "covered by IA_Dex: View tapped is the index, View held is the map"),
    ("IA_Menu", DEVICE.TOUCH, "covered by the HUD's Menu icon button (UPTHudFrameWidget)"),
    ("IA_Map", DEVICE.TOUCH, "covered by the HUD's Map icon button (UPTHudFrameWidget)"),
    # The quick items' wheel is the gamepad's (Wheels.dc.html: "only on the controller"): the others reach every item.
    ("IA_ItemWheel", DEVICE.KEYBOARD_MOUSE, "not applicable: the keys of the quick slots and a click in the bag use any item"),
    ("IA_ItemWheel", DEVICE.TOUCH, "not applicable: the on-screen quick item buttons and the bag use any item"),
]

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary


def load_or_create(path, asset_class, factory):
    if eal.does_asset_exist(path):
        return eal.load_asset(path)
    folder, name = path.rsplit("/", 1)
    return asset_tools.create_asset(name, folder, asset_class, factory)


def key(name):
    k = unreal.Key()
    k.set_editor_property("key_name", name)
    return k


# --- Modifiers and triggers (instanced objects, outered to their mapping context) ---
def swizzle(outer):
    m = unreal.new_object(unreal.InputModifierSwizzleAxis, outer)
    m.set_editor_property("order", unreal.InputAxisSwizzle.YXZ)
    return m


def negate(outer):
    return unreal.new_object(unreal.InputModifierNegate, outer)


def dead_zone(outer, lower, radial=True):
    m = unreal.new_object(unreal.InputModifierDeadZone, outer)
    m.set_editor_property("lower_threshold", lower)
    m.set_editor_property("type", unreal.DeadZoneType.RADIAL if radial else unreal.DeadZoneType.AXIAL)
    return m


def pressed(outer):
    return unreal.new_object(unreal.InputTriggerPressed, outer)


def chord(action_name):
    """The mapping only fires while action_name is held (LT + a face button). Enhanced Input then blocks the plain
    mapping of the same key by itself (its implicit chord blocker)."""
    def make(outer):
        trigger = unreal.new_object(unreal.InputTriggerChordAction, outer)
        trigger.set_editor_property("chord_action", actions[action_name])
        return trigger
    return make


def check_reserved(name, rows):
    for action_name, key_name, _, _ in rows:
        if key_name in RESERVED:
            raise RuntimeError(f"[PT] {name}: {action_name} uses {key_name}, reserved for the {RESERVED[key_name]}")


def build_context(name, rows, description):
    """rows: list of (action_name, key_name, [modifier factories], [trigger factories])."""
    check_reserved(name, rows)
    imc = load_or_create(f"{CONTEXTS_DIR}/{name}", unreal.InputMappingContext, unreal.InputMappingContext_Factory())
    mappings = []
    for action_name, key_name, mods, trigs in rows:
        mapping = unreal.EnhancedActionKeyMapping()
        mapping.set_editor_property("action", actions[action_name])
        mapping.set_editor_property("key", key(key_name))
        mapping.set_editor_property("modifiers", [f(imc) for f in mods])
        mapping.set_editor_property("triggers", [f(imc) for f in trigs])
        mappings.append(mapping)
    data = unreal.InputMappingContextMappingData()
    data.set_editor_property("mappings", mappings)
    imc.set_editor_property("default_key_mappings", data)
    imc.set_editor_property("context_description", unreal.Text(description))
    eal.save_loaded_asset(imc)
    unreal.log(f"[PT] {name}: {len(mappings)} mappings")
    return imc


# --- Input actions ---
actions = {}
for action_name, value_type in ACTIONS.items():
    ia = load_or_create(f"{ACTIONS_DIR}/{action_name}", unreal.InputAction, unreal.InputAction_Factory())
    ia.set_editor_property("value_type", value_type)
    eal.save_loaded_asset(ia)
    actions[action_name] = ia

# --- Keyboard and mouse ---
kbm_rows = [
    ("IA_Move", "W", [swizzle], []),
    ("IA_Move", "S", [swizzle, negate], []),
    ("IA_Move", "A", [negate], []),
    ("IA_Move", "D", [], []),
    ("IA_SelectTarget", "LeftMouseButton", [], []),
    ("IA_Interact", "E", [], []),
    ("IA_Interact", "RightMouseButton", [], []),
    *[(f"IA_Skill{i}", k, [], []) for i, k in enumerate(["One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight"], start=1)],
    ("IA_ThrowBall", "Q", [], []),
    ("IA_QuickItem", "R", [], []),
    ("IA_TogglePartner", "SpaceBar", [], []),
    *[(f"IA_Party{i}", f"F{i}", [], []) for i in range(1, 7)],
    ("IA_Zoom", "MouseWheelAxis", [], []),
    # Tap = quick emote; hold = the emote wheel when it exists. T is reachable from WASD while the mouse picks.
    ("IA_Emote", "T", [], []),
    ("IA_Bag", "B", [], []),
    ("IA_Menu", "Escape", [], []),
    ("IA_Map", "M", [], []),
    ("IA_Dex", "P", [], []),
    ("IA_Moves", "K", [], []),
    ("IA_PartnerStay", "G", [], []),
    ("IA_CycleBall", "Z", [], []),
    ("IA_ToggleCamera", "V", [], []),
    ("IA_DirectControl", "X", [], []),
]

# --- Gamepad ---
pad_rows = [
    ("IA_Move", "Gamepad_Left2D", [lambda o: dead_zone(o, 0.2)], []),
    # The layout of ADR-025 (the user's, 2026-10-08): the face buttons are the attacks, in the HUD's order.
    # 2026-10-14 (the user's answer, twice): A is move 1 (and the contextual interact button), so X and A swapped.
    ("IA_Skill1", "Gamepad_FaceButton_Bottom", [], []),  # A
    ("IA_Skill2", "Gamepad_FaceButton_Top", [], []),     # Y
    ("IA_Skill3", "Gamepad_FaceButton_Left", [], []),    # X
    ("IA_Skill4", "Gamepad_FaceButton_Right", [], []),   # B
    ("IA_SkillModifier", "Gamepad_LeftTrigger", [], []), # LT, held: X / Y become attacks 5 / 6 (A / B: 7 / 8, reserved)
    ("IA_Skill5", "Gamepad_FaceButton_Bottom", [], [chord("IA_SkillModifier")]),  # LT + A
    ("IA_Skill6", "Gamepad_FaceButton_Top", [], [chord("IA_SkillModifier")]),
    ("IA_Skill7", "Gamepad_FaceButton_Left", [], [chord("IA_SkillModifier")]),    # LT + X
    ("IA_Skill8", "Gamepad_FaceButton_Right", [], [chord("IA_SkillModifier")]),   # LT + B
    ("IA_Emote", "Gamepad_LeftShoulder", [], []),        # LB: tap = quick emote, hold = the radial (the emote wheel today)
    ("IA_ThrowBall", "Gamepad_RightShoulder", [], []),   # RB: capture
    ("IA_CycleBall", "Gamepad_RightShoulder", [], [chord("IA_SkillModifier")]),  # LT + RB: the next kind of ball
    ("IA_TogglePartner", "Gamepad_RightTrigger", [], []),  # RT: release / recall, or swap to the bar's cursor
    # LT + RT (provisional, not in the user's table): RT is "the partner", LT the modifier. Alone, RT still releases.
    ("IA_PartnerStay", "Gamepad_RightTrigger", [], [chord("IA_SkillModifier")]),
    ("IA_TeamPrevious", "Gamepad_DPad_Up", [], []),
    ("IA_TeamNext", "Gamepad_DPad_Down", [], []),
    ("IA_Interact", "Gamepad_DPad_Left", [], []),        # the contextual action (interact today; mount, surf later)
    ("IA_ItemWheel", "Gamepad_DPad_Right", [], []),      # held: the quick items' wheel (ui.md 4.5, 2026-10-14)
    ("IA_QuickItem", "Gamepad_RightThumbstick", [], []), # R3 (not in the user's table: quick items get their own design later)
    # Flick: only a strong push counts, and only once per push.
    ("IA_SwitchTarget", "Gamepad_Right2D", [lambda o: dead_zone(o, 0.7)], [pressed]),
    ("IA_Menu", "Gamepad_Special_Right", [], []),  # Start: the menu (2026-10-22; the bag is one of its tiles)
    ("IA_Dex", "Gamepad_Special_Left", [], []),  # View / Select (M4)
    ("IA_Moves", "Gamepad_LeftThumbstick", [], []),  # L3, the left stick's click (M4)
    # The owner, 26/10 (provisional, not in the user's table): LT + L3 the camera, LT + R3 steering the creature.
    ("IA_ToggleCamera", "Gamepad_LeftThumbstick", [], [chord("IA_SkillModifier")]),
    ("IA_DirectControl", "Gamepad_RightThumbstick", [], [chord("IA_SkillModifier")]),
]

kbm = build_context("IMC_KBM", kbm_rows, "Keyboard and mouse")
pad = build_context("IMC_Gamepad", pad_rows, "Gamepad")
# Touch has no hardware keys: the on-screen controls inject actions directly (ADR-002). The context exists so
# the touch mode has its own slot for future touch-only mappings (e.g. gestures).
touch = build_context("IMC_Touch", [], "Touch (on-screen controls inject actions)")

# --- Input config data asset ---
factory = unreal.DataAssetFactory()
factory.set_editor_property("data_asset_class", unreal.PTInputConfig)
config = load_or_create(CONFIG_PATH, unreal.PTInputConfig, factory)
config.set_editor_property("keyboard_mouse_context", kbm)
config.set_editor_property("gamepad_context", pad)
config.set_editor_property("touch_context", touch)
for prop, action_name in [
    ("move", "IA_Move"), ("zoom", "IA_Zoom"), ("select_target", "IA_SelectTarget"),
    ("switch_target", "IA_SwitchTarget"), ("interact", "IA_Interact"), ("throw_ball", "IA_ThrowBall"),
    ("quick_item", "IA_QuickItem"), ("item_wheel", "IA_ItemWheel"), ("toggle_partner", "IA_TogglePartner"), ("emote", "IA_Emote"),
    ("bag", "IA_Bag"), ("dex", "IA_Dex"), ("moves", "IA_Moves"), ("menu", "IA_Menu"), ("map", "IA_Map"),
    ("partner_stay", "IA_PartnerStay"), ("cycle_ball", "IA_CycleBall"), ("team_previous", "IA_TeamPrevious"), ("team_next", "IA_TeamNext"), ("skill_modifier", "IA_SkillModifier"),
    ("toggle_camera", "IA_ToggleCamera"), ("direct_control", "IA_DirectControl"),
]:
    config.set_editor_property(prop, actions[action_name])
config.set_editor_property("skills", [actions[f"IA_Skill{i}"] for i in range(1, 9)])
config.set_editor_property("party_slots", [actions[f"IA_Party{i}"] for i in range(1, 7)])

exceptions = []
for action_name, device, reason in NOT_APPLICABLE:
    entry = unreal.PTInputDeviceException()
    entry.set_editor_property("action", actions[action_name])
    entry.set_editor_property("device", device)
    entry.set_editor_property("reason", reason)
    exceptions.append(entry)
config.set_editor_property("device_exceptions", exceptions)
eal.save_loaded_asset(config)
unreal.log(f"[PT] {CONFIG_PATH} saved ({len(actions)} actions, {len(exceptions)} device exceptions)")

# --- Retired actions: the contexts and the config above no longer reference them ---
# The asset registry keeps the dependencies it had before the saves above, so without a rescan it still reports
# the contexts and the config as referencers.
unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(["/Game/TamerOnline/Input"], True)
for action_name in RETIRED_ACTIONS:
    path = f"{ACTIONS_DIR}/{action_name}"
    if not eal.does_asset_exist(path):
        continue
    referencers = [r for r in eal.find_package_referencers_for_asset(path, False) if not r.endswith(tuple(RETIRED_ACTIONS))]
    if referencers:
        unreal.log_warning(f"[PT] {action_name} not deleted, still referenced by: {', '.join(referencers)}")
    elif eal.delete_asset(path):
        unreal.log(f"[PT] {action_name} deleted (retired in the C13 input audit)")
    else:
        unreal.log_warning(f"[PT] {action_name} could not be deleted; remove it with git rm with the editor closed")
