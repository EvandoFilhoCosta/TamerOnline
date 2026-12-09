# ADR-007: Trainer appearance: ids from a registry, a record on the PlayerState, dye through Custom Primitive Data

- **Status:** Accepted
- **Date:** 2026-09-30
- **Milestone / chapter:** M1 · Vol. 1 ch. 12 (Stage 12a) · Vol. 0 ch. 2 (F13)

## Context
F13 asks for a layered trainer look: base body → outfit slots → transform → zone outfit → transport, where the highest
active layer wins. Chapter 12 adds:
- male and female bodies;
- outfits as data;
- Tibia-style dye colors that change for everyone without changing the mesh;
- parts that follow the body's skeleton on PC and are merged on mobile (12b).

The look reaches everyone nearby, so it has to be small on the wire. A shop or wardrobe will later have to check that
the player owns an outfit (F16).

## Decision

### Addendum — authorized body part catalog (2026-10-08 continuation)

The original record below has 18 bytes; the requested five uint8 parts, two palette indices and three slider
values add exactly 10 bytes. The extended record is 28 bytes, plus the existing 4-byte overrides: 32 bytes of
values. Keep the same architecture, stable IDs and plain property replication; no paths/names/custom NetSerialize.
The regression test keeps the original 22-byte assertion and adds a separate exact 10-byte extension assertion.
This updates the local appearance value allowance, not the per-player bandwidth budget in budgets.md.
Packet overhead and traffic remain separate measurements; 32 value bytes are not a measured packet size.
The extension allowance is recorded as a provisional decision for review. Do not reinterpret this as permission
to grow other replicated fields or claim bandwidth/performance approval without measuring.

### Original decision (before the part extension)
- **Ids, not names.** Bodies (uint8), outfits and looks (uint16) and palette colors (uint8) are small ids from one
  registry asset, `DA_PT_AppearanceCatalog`. Id 0 = none, and ids are never reused.
- **Record and view:**
  - The chosen look (`FPTAppearance`, 18 bytes) is a server-only record on `APTPlayerState`. It survives respawn and is
    persisted at M5. It is not replicated from the PlayerState, which is always relevant.
  - `UPTAppearanceComponent` on the trainer replicates the record and the overrides (`FPTAppearanceOverrides`,
    4 bytes). It therefore follows the trainer's relevancy: about 40 bytes when a trainer becomes relevant, 2–3 bytes
    per change (`rede.md` §2).
  - Plain uint8/uint16 properties and no custom `NetSerialize`, so it keeps working if Iris is turned on (off today).
- **One server entry point:** `APTPlayerState::TryApplyAppearance(Requested, Source)`. It validates against the catalog,
  then checks ownership for Player requests through `PTAppearance::OwnsOutfit`, which is a stub (starters only) until
  entitlements (F16). Staff and System requests skip ownership, but not validation.
- **The stack** is a pure function of the record and the overrides (`PTAppearance::Resolve`): Zone > Transform >
  Outfits > Base. Transform and Zone live on the body: a transformation ends on death, and the zone system re-applies
  zone looks on entry.
- **Outfits occupy slots**, and one outfit may occupy several. The four dye colors belong to the player (Tibia) and
  apply to every worn outfit through **one RGBA mask per outfit** (R, G, B, A = Head, Body, Legs, Feet).
- **Dye through Custom Primitive Data (CPD), not material instances.** Every body and outfit keeps its shared material
  instance of `M_PT_Outfit`; the colors are written as CPD (dye at indices 0/4/8/12, skin at 16). Verified in the 5.8
  source:
  - CPD reaches every primitive proxy, the skeletal one included (`PrimitiveSceneProxyDesc.cpp:202`), and is written
    into the primitive uniform buffer (`PrimitiveSceneProxy.cpp:815`);
  - skeletal batches use that buffer (`SkeletalMeshSceneProxy.cpp:816/877`);
  - runtime updates replace the proxy's data and refresh the buffer (`RendererScene.cpp:6654-6659`);
  - the shaders read CPD from GPU Scene and from the uniform-buffer fallback used on mobile (`SceneData.ush:211/482`);
  - each leader-pose follower is its own proxy and gets the same values.

  Checked in PIE with the Android ES3.1 preview.
- **Visuals only where they are drawn:** a dedicated server never loads outfit meshes. Parts are leader-pose followers
  of the body. Covered body regions are hidden by material slot; an unsplit body is hidden whole when the outfits cover
  every region.
- **Graybox:** split. Blender cuts the mannequins into bodies with region slots and Top/Bottom/Shoes/Suit parts.
  12a first shipped a whole-body fallback: the unsplit mannequins, whole-body outfit copies made in Unreal and an
  all-Body mask, because the Blender round trip onto `SK_Mannequin` failed its gate twice. Gate run 3
  (`ignore_leaf_bones=False`) passed, and the split graybox replaced it the same day (`docs/pipeline/trainer-fbx.md`).
  Outfit id 5 (the whole-body `SuitAlt`) is retired.
- **Trainer base MoveSpeed 600** (data and the C++ fallback): the jog sample of `BS_Idle_Walk_Run` (walk at 300, jog
  at 600). It was 400 (a walking pace) at first; 600 was chosen on 2026-09-30 for the faster pace. There is no sprint
  key; speed comes from the attribute layers.

## Alternatives considered
| Alternative | Why not |
|---|---|
| Replicate asset names or soft paths | 20–90 bytes per reference instead of 1–2; about 400–500 bytes for six outfits. |
| Replicate the look from the PlayerState | Always relevant: every player would receive every look in the world. |
| Asset Manager scan for ids (asset registry tags) | Works, but one explicit registry is simpler to validate and to read; the catalog is small. |
| Pure Tibia (one outfit id plus addons) | No mixing of tops and bottoms; the chapter asks for slots. |
| Per-slot pieces with their own colors | Four times the dye bytes, and colors don't carry over when clothes change. |
| Free RGB dye | Three times the bytes, and colors that break readability (`arte.md`). |
| One dynamic material instance per part | A material instance per part per trainer; worse for the 12b mesh merge. CPD stays the same after a merge. It remains the fallback if CPD fails on a device. |
| Custom `NetSerialize` bit-packing | It saves ~15 bytes once per relevancy, and it would need an Iris serializer later. |

## Consequences
- **Positive:**
  - A few bytes per trainer.
  - Recolors are free: no mesh, material or instance changes.
  - The look is fully data-driven; the backend stores numbers.
  - The ownership hook exists before the shop does.
- **Negative / costs:**
  - Ids must be managed by hand; the catalog validator enforces unique non-zero ids.
  - No graybox part covers the Head, so the Head dye shows nothing until real parts (a hat, hair) exist.
  - CPD on a real Android device is still to be verified (M10), like MSAA in ADR-001.
- **Follow-ups:**
  - The mesh merge on mobile and the draw-call measurement: moved from 12b to **M10**, where mobile optimization and
    the real trainer parts exist.
  - **Open: per-part dye colors** (`aparencia.md` §8). With shared regions a hat and the hair share the Head color,
    and a backpack and the top share the Body color. Revisit when the real outfits are designed (before M10), weighing
    the byte cost and the mobile mesh merge. Until then this decision stands.
  - A wardrobe/shop RPC with entitlements (M5).
  - The transport layer (M9).
