"""Bridges that meet their banks (the owner, 2026-10-21: from Aurora to Route 1 the bridge dropped the player in the water).

Measured in Unreal (navigation and capsule traces along each deck):
- Aurora's north bridge started 0.6-0.7 m under Aurora's ground: a ledge the navigation never joins, so a click on
  Route 1 gives a partial path that ends at the bank.
- Route 1's outlet bridge stood about 3 m above its south bank and 4 m above its north bank: nobody could step on it.
Verdélia's two bridges already meet their banks and are left alone.

For each deck: its long axis (from its own vertices), the bank under each end (Terrain and Paths only, the bridge
hidden), where each bank's level ends (the lip), and a new top that runs straight from lip to lip; past a lip the deck
is tucked just under the bank. Its rails and posts move by the same amount at the same place along the axis.

Run on the v05 copy (saves it; once, like every v05 step); `--dry` only prints the plan:
  blender --background Art/blender/mapa_regional_v01/world01_v05/TamerOnline_World01_v05.blend --python Tools/blender/world01_v05_14_bridges.py [-- --dry]
Then export Aurora and Route1 again (world01_export.py) and rebuild L_World01 (docs/pipeline/world01.md).
"""
import sys

sys.path.insert(0, "C:/games/TamerOnline/Tools/blender")
from world01_v05_common import *  # noqa: E402,F403

STEP = "14_bridges"
DRY = "--dry" in sys.argv
# Deck object -> words of the names of the pieces that ride on it (rails, posts, supports on the deck).
DECKS = {"Pallet_north_connection": ("Pallet_North_rail_post", "Pallet_North_continuous_rail"),
         "R1_Outlet_bridge_deck": ("R1_bridge_", "R1_Outlet_bridge_deck_")}
# Collections whose surfaces are the banks.
BANK_COLLECTIONS = ("Terrain", "Paths")
# A bank's level ends where its ground falls this far below the ground at the deck's end (m).
LIP_DROP = 0.25
# How far past each end of the deck the bank is read (m), and the sampling step along the axis (m).
REACH, STEP_M = 1.0, 0.25
# Past a lip the deck sits this far under the bank (m), so the bank is what is walked and drawn.
TUCK = 0.05


def bank_objects():
    return [o for o in bpy.data.objects if o.type == "MESH" and o.users_collection
            and o.users_collection[0].name.split(" / ")[-1] in BANK_COLLECTIONS]


def ground_at(scene, depsgraph, banks, x, y):
    """The highest bank surface under (x, y), or None (rays skip everything that is not a bank)."""
    start = Vector((x, y, 200.0))
    for _ in range(64):
        ok, location, _normal, _index, obj, _matrix = scene.ray_cast(depsgraph, start, Vector((0.0, 0.0, -1.0)))
        if not ok:
            return None
        if obj.name in banks:
            return location.z
        start = location + Vector((0.0, 0.0, -0.01))
    return None


def axis_of(points):
    """The deck's middle and long axis (unit, in XY) from its vertices."""
    xy = points[:, :2]
    middle = xy.mean(axis=0)
    _values, vectors = np.linalg.eigh(np.cov((xy - middle).T))
    axis = vectors[:, -1]
    if axis[1] < 0.0 or (abs(axis[1]) < 1e-6 and axis[0] < 0.0):
        axis = -axis  # southern end first
    return middle, axis


def old_top(points, along):
    """The deck's current top height as a function of the distance along the axis (the highest vertex per bin)."""
    bins = {}
    for t, z in zip(along, points[:, 2]):
        key = round(float(t) / STEP_M)
        bins[key] = max(bins.get(key, -1e9), float(z))
    keys = sorted(bins)
    ts = np.array([k * STEP_M for k in keys])
    zs = np.array([bins[k] for k in keys])
    return lambda t: float(np.interp(t, ts, zs))


def lip(ground, ts, from_start):
    """Walking in from one end, the last sample still at the bank's level: (t, z)."""
    order = range(len(ts)) if from_start else range(len(ts) - 1, -1, -1)
    level, found = None, None
    for i in order:
        g = ground[i]
        if g is None or (level is not None and g < level - LIP_DROP):
            break
        level = g if level is None else level
        found = (float(ts[i]), g)
    return found


def plan(deck, scene, depsgraph, banks):
    points = world_vertices(deck)
    middle, axis = axis_of(points)
    along = (points[:, :2] - middle) @ axis
    t0, t1 = float(along.min()), float(along.max())
    ts = np.arange(t0 - REACH, t1 + REACH + 1e-6, STEP_M)
    ground = [ground_at(scene, depsgraph, banks, *(middle + axis * t)) for t in ts]
    start, end = lip(ground, ts, True), lip(ground, ts, False)
    if start is None or end is None or start[0] >= end[0]:
        raise RuntimeError(f"{deck.name}: no bank found at both ends")
    before = old_top(points, along)

    def new_top(t):
        if t <= start[0]:
            g = float(np.interp(t, ts, [v if v is not None else start[1] for v in ground]))
            return min(g, start[1]) - TUCK
        if t >= end[0]:
            g = float(np.interp(t, ts, [v if v is not None else end[1] for v in ground]))
            return min(g, end[1]) - TUCK
        f = (t - start[0]) / (end[0] - start[0])
        return start[1] + (end[1] - start[1]) * f

    return middle, axis, (t0, t1), start, end, before, new_top


def main():
    if not DRY:
        start(STEP)
    scene = bpy.context.scene
    hidden = []
    for name, words in DECKS.items():
        deck = bpy.data.objects[name]
        riders = [o for o in bpy.data.objects if o.type == "MESH" and o is not deck and any(o.name.startswith(w) for w in words)]
        for o in [deck] + riders:
            o.hide_viewport = True
            hidden.append(o)
    bpy.context.view_layer.update()
    depsgraph = bpy.context.evaluated_depsgraph_get()
    banks = {o.name for o in bank_objects()}
    report = {}
    plans = {}
    for name, words in DECKS.items():
        deck = bpy.data.objects[name]
        plans[name] = plan(deck, scene, depsgraph, banks)
        middle, axis, (t0, t1), lip0, lip1, before, new_top = plans[name]
        slope = math.degrees(math.atan2(abs(lip1[1] - lip0[1]), lip1[0] - lip0[0]))
        report[name] = {"length_m": round(t1 - t0, 2), "south_lip": [round(lip0[0] - t0, 2), round(lip0[1], 2)],
                        "north_lip": [round(lip1[0] - t0, 2), round(lip1[1], 2)], "slope_deg": round(slope, 1),
                        "old_ends_m": [round(before(t0), 2), round(before(t1), 2)], "new_ends_m": [round(new_top(t0), 2), round(new_top(t1), 2)]}
        print("BRIDGE", name, report[name], flush=True)
    for o in hidden:
        o.hide_viewport = False
    if DRY:
        return
    for name, words in DECKS.items():
        deck = bpy.data.objects[name]
        middle, axis, _span, _l0, _l1, before, new_top = plans[name]
        riders = [o for o in bpy.data.objects if o.type == "MESH" and o is not deck and any(o.name.startswith(w) for w in words)]
        for o in [deck] + riders:
            a = world_vertices(o)
            t = (a[:, :2] - middle) @ axis
            # Each vertex moves by how much the deck's top moves at its place along the axis.
            a[:, 2] += np.array([new_top(v) - before(v) for v in t], dtype=np.float32)
            set_world(o, a)
        report[name]["moved"] = [o.name for o in riders]
        print("MOVED", name, len(riders), "riders", flush=True)
    save(STEP, report)


main()
