"""C13 input audit: writes the on-screen touch buttons and the joystick class on WBP_TouchControls.

Idempotent: the button list is rewritten on every run. Run it after m1_create_input_assets.py:
    py "C:/games/TamerOnline/Tools/unreal/m1c13_touch_controls.py"
UPTTouchControlsWidget builds these into a safe-zone canvas at runtime (the WBP has no layout of its own yet), plus
a joystick when the WBP has none. Labels come from the PTUI String Table ("Touch.<action>"), so they stay empty here.
Positions are placeholders in widget units (1080p reference); anchor (1, 1) = offset from the bottom-right corner.
The binding table lives in docs/gdd/controles.md.
"""
import unreal

TOUCH_CONTROLS_BP = "/Game/TamerOnline/UI/Touch/WBP_TouchControls"
BUTTON_CLASS = "/Game/TamerOnline/UI/Touch/WBP_TouchActionButton.WBP_TouchActionButton_C"
JOYSTICK_CLASS = "/Game/TamerOnline/UI/Touch/WBP_VirtualJoystick.WBP_VirtualJoystick_C"
ACTIONS_DIR = "/Game/TamerOnline/Input/Actions"

BOTTOM_RIGHT = (1.0, 1.0)
RIGHT_MIDDLE = (1.0, 0.5)

# (action, anchor, position, size). Skills sit in an arc around Skill 1 (the thumb's rest spot); Ball, Item and
# Partner in a row above; Emote and Switch at the right edge. Party wheel button: reserved for M4.
BUTTONS = [
    ("IA_Skill1", BOTTOM_RIGHT, (-60, -60), 140),
    ("IA_Skill2", BOTTOM_RIGHT, (-230, -50), 100),
    ("IA_Skill3", BOTTOM_RIGHT, (-280, -160), 100),
    ("IA_Skill4", BOTTOM_RIGHT, (-160, -240), 100),
    ("IA_Skill5", BOTTOM_RIGHT, (-360, -50), 100),
    ("IA_Skill6", BOTTOM_RIGHT, (-40, -240), 100),
    ("IA_Skill7", BOTTOM_RIGHT, (-470, -50), 100),
    ("IA_Skill8", BOTTOM_RIGHT, (-390, -160), 100),
    ("IA_ThrowBall", BOTTOM_RIGHT, (-40, -380), 90),
    ("IA_QuickItem", BOTTOM_RIGHT, (-150, -380), 90),
    ("IA_TogglePartner", BOTTOM_RIGHT, (-260, -380), 90),
    ("IA_CycleBall", BOTTOM_RIGHT, (-40, -480), 80),  # the next kind of ball (above the Ball button)
    ("IA_PartnerStay", BOTTOM_RIGHT, (-370, -380), 90),  # M4: the partner stays / comes back
    ("IA_Emote", RIGHT_MIDDLE, (-40, -60), 90),
    ("IA_SwitchTarget", RIGHT_MIDDLE, (-40, 60), 90),  # injects X = 1: "next target"
    ("IA_Bag", RIGHT_MIDDLE, (-40, 180), 90),  # M3: the bag panel
    ("IA_Dex", RIGHT_MIDDLE, (-150, 180), 90),  # M4: the creature index panel
    ("IA_Moves", RIGHT_MIDDLE, (-260, 180), 90),  # M4: the moves panel
    ("IA_ToggleCamera", RIGHT_MIDDLE, (-150, 60), 90),  # the owner, 26/10: top-down or third person
    ("IA_DirectControl", RIGHT_MIDDLE, (-260, 60), 90),  # the owner, 26/10: steer the creature
]

eal = unreal.EditorAssetLibrary


def vec2(x, y):
    return unreal.Vector2D(float(x), float(y))


def main():
    bp = eal.load_asset(TOUCH_CONTROLS_BP)
    button_class = unreal.load_class(None, BUTTON_CLASS)
    joystick_class = unreal.load_class(None, JOYSTICK_CLASS)
    if not bp or not button_class or not joystick_class:
        raise RuntimeError("[PT] WBP_TouchControls, WBP_TouchActionButton or WBP_VirtualJoystick not found")

    specs = []
    for action_name, anchor, position, size in BUTTONS:
        action = eal.load_asset(f"{ACTIONS_DIR}/{action_name}")
        if not action:
            raise RuntimeError(f"[PT] {action_name} not found; run m1_create_input_assets.py first")
        spec = unreal.PTTouchButtonSpec()
        spec.set_editor_property("action", action)
        spec.set_editor_property("anchor", vec2(*anchor))
        spec.set_editor_property("position", vec2(*position))
        spec.set_editor_property("size", vec2(size, size))
        spec.set_editor_property("press_value", unreal.Vector(1.0, 0.0, 0.0))
        specs.append(spec)

    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("buttons", specs)
    cdo.set_editor_property("button_class", button_class)
    cdo.set_editor_property("joystick_class", joystick_class)
    eal.save_asset(TOUCH_CONTROLS_BP, only_if_is_dirty=False)
    unreal.log(f"[PT] WBP_TouchControls: {len(specs)} buttons, joystick {joystick_class.get_name()}")


main()
