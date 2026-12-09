# Trainer appearance (aparência)

Vol. 1 ch. 12, foundation **F13**. Decisions: **ADR-007**. Art rules: `docs/gdd/arte.md` §4. Mesh pipeline:
`docs/pipeline/trainer-fbx.md`. Networking and bytes: `docs/gdd/rede.md` §2 and §6.

## 1. The stack (F13)
Bottom to top: **base body** (male or female, with skin tone) → **worn outfits** (slots, with the player's dye) →
**transform** (the whole look and scale, never the collision capsule) → **zone outfit** (e.g. a diving suit put on by
the area) → **transport** (bike, mount, surf, fly; reserved for M9).

- The highest active layer wins. Clearing it shows the one below again by itself, because the look is always
  recomputed from the record and the overrides (`PTAppearance::Resolve`).
- **Death:** the body, outfits and dye come back with the respawned body, because the record lives on the PlayerState.
  Transform and zone overrides live on the body, so they end with it:
  - **transformations end on death**;
  - **zone looks are re-applied by the zone system** when the player enters the zone (from M7). Nothing has to
    remember them across a respawn.

## 2. Data
Everything that replicates is a small id from **`DA_PT_AppearanceCatalog`** (the registry).
- **Id 0 = none.** Ids are stable forever: M5 stores them in the database, so a retired id is never reused.
- **Assets:**
  - **Body** (catalog entry): id, name, mesh, skin material, starter outfits. A split body has one material slot per
    region: `Head`, `Body`, `Legs`, `Feet`.
  - **`UPTOutfitDefinition`** (`DA_PT_Outfit_*`): id, the slots it occupies, the body regions it hides, its dye
    regions, `bStarter`, one mesh per body, and an instance of `M_PT_Outfit` with its **one RGBA dye mask**.
  - **`UPTLookDefinition`** (`DA_PT_Look_*`): id, the layer it is for (Transform or Zone), an optional mesh per body,
    material and animation class, a visual scale, and whether it keeps the dye.
- **Slots:** Hair, Hat, Top, Bottom, Shoes, Accessory. An outfit may occupy several (a full outfit: Top + Bottom +
  Shoes). Worn outfits never share a slot; wearing one takes off what it overlaps.
- **Dye (Tibia-style):** the player's four colors (Head, Body, Legs, Feet) are palette indices and apply to every
  worn outfit.
  - Mask channels: R = Head, G = Body, B = Legs, A = Feet.
  - Palettes: `Tools/unreal/data/dye_palette.csv` (133 colors: 7 rows × 19 columns, gray then 18 hues) and
    `skin_palette.csv` (8 tones). Edit the CSVs, then re-run the script.

## 3. Real trainer vs graybox
**With the real trainer, outfits are separate parts**, for example:
- hair (Hair);
- top (Top);
- backpack (Accessory);
- bottom (Bottom);
- shoes (Shoes).

Each part is a leader-pose follower of the body and has **its own painted RGBA mask**, so **each region dyes
independently**. A red jacket with blue trim is one top whose mask paints the jacket G (Body) and the trim R (Head).

**The graybox is split** (since 2026-09-30: the Blender round trip passes its gate, `docs/pipeline/trainer-fbx.md`):
- **Bodies:** `SKM_PT_Body_M/F`, the mannequins with one material slot per region (Head, Body, Legs, Feet), so each
  worn part hides the body section under it.
- **Outfits,** cut in Blender from the same vertices, with one `Outfit` slot and UVs laid out on the quadrant mask
  `T_PT_Graybox_DyeMask` (R/G/B/A = Head/Body/Legs/Feet):
  - `DA_PT_Outfit_Top` (id 1), `DA_PT_Outfit_Bottom` (id 2) and `DA_PT_Outfit_Shoes` (id 3): the starters;
  - `DA_PT_Outfit_Suit` (id 4, not a starter, the F16 stub test): one mesh occupying the Top, Bottom and Shoes slots,
    with the Body, Legs and Feet dyes each on their own faces.
- **No graybox part covers the Head,** so `PTDye Head` shows nothing yet. The head is always skin.
- **Retired id:** 5 (`DA_PT_Outfit_SuitAlt`, the whole-body graybox). Never reused.
- **The whole-body fallback** (`GRAYBOX_MODE = "whole_body"`) stays in the script in case a Blender change fails the
  gate. Unsplit bodies are still supported: one is hidden whole when the worn outfits cover every region.

## 4. Server path
1. **One entry point:** `APTPlayerState::TryApplyAppearance(Requested, Source)`.
   - **Validate:** the body exists; the outfits exist, are unique, fit the body and don't share slots; the colors are
     inside the palettes.
   - **Ownership:** for Player requests, **`PTAppearance::OwnsOutfit`**. It is a **stub** until entitlements (F16, M5):
     starter outfits only. A future wardrobe or shop RPC goes through the same function and rejects `NotOwned` as
     Invalid.
   - **Store:** the record, then push it to the trainer.
2. **The pick screen:** `ServerSelectBody` (`Net.Action.SelectBody`), once per session until login (M5). It applies the
   body's starter look.
3. **Staff commands** (`rede.md` §6):
   - `PTDye <Head|Body|Legs|Feet|Skin> <index>`;
   - `PTWear <id>` / `PTUnwear <id>`;
   - `PTSetBody <id>`;
   - `PTLook <Transform|Zone> <id|0>`.

## 5. Client visuals
- **Where they're built:** only on machines that draw. A dedicated server never loads an outfit mesh.
- **Load:** meshes, materials and looks are soft references, loaded asynchronously. A newer change supersedes a load
  still in flight.
- **Leader pose:** the body mesh is the leader; each worn outfit is a follower.
- **Colors:** written as **Custom Primitive Data**. Dye Head, Body, Legs, Feet at indices 0, 4, 8, 12; skin at 16. The
  materials stay shared: a recolor never creates a material instance or changes a mesh. Verified in the 5.8 source
  (ADR-007) and in the Android ES3.1 preview.
- **Scale:** a look scales the mesh around its origin (the feet). The capsule never changes.

## 6. Speed
- **Trainer base MoveSpeed: 600** (the faster pace; decided 2026-09-30, replacing the earlier 400 walking pace).
  `BS_Idle_Walk_Run` walks at 300 and jogs at 600, so the trainer plays the jog.
- **No sprint key:** faster comes from progression, items and mounts, through the attribute layers.

## 7. Open
- **Mobile mesh merge** (was 12b, now **M10**): merge the parts into one mesh on mobile, and measure draw calls and
  frame time, once mobile optimization and the real trainer parts exist.
- **Per-part dye colors** (§8): revisit before M10, when the real outfits are designed.
- **Full-skin looks** (§8): which stack layer a player-chosen full skin uses.
- **Outfit bonuses** (§8): which attribute layer they use (ADR-005).
- **Later:** a wardrobe UI and its Player-source RPC (with entitlements, M5); a hat that hides hair (an outfit hiding
  another slot); the transport layer (M9).

## 8. Customization and outfit bonuses (design decision, 2026-09-30)
**What the player builds:**
- **A base naked body:** male or female. With the real trainer the body is skin only; the graybox uses the mannequin.
- **Parts:** hair, top, bottom and shoes, in the Hair, Top, Bottom and Shoes slots. Hat and Accessory stay available
  for later cosmetics.
- **Colors, as in ADR-007:**
  - the player picks a **skin tone** (skin palette) and the **four region dye colors** (Head, Body, Legs, Feet) from
    the dye palette;
  - every worn part shows those colors through its own mask;
  - **every cosmetic the player unlocks can be dyed freely**, with no per-item restriction and no cost.

**Looks that aren't customizable:** some full skins and body looks replace the whole trainer. They use a look
(`UPTLookDefinition`, the look layers of §1) and **ignore the player's dye and skin**; their colors come from their own
material.

**Outfit bonuses:** some outfits grant bonuses while worn:
- trainer **MoveSpeed**;
- **small stat boosts to the player's creatures**.

The server applies them as `UPTGameplayEffect`s while the outfit is worn. The boosts to creatures need the partner and
party (M4), and bonus outfits come with entitlements (F16, M5).

**Open:**
- **Per-part colors.** Shared regions mean shared colors: a hat and the hair share the Head color, and a backpack and
  the top share the Body color. Revisit per-part colors when the real outfits are designed (before M10), weighing the
  byte cost (ADR-007) and the mobile mesh merge (M10). Until then, ADR-007 stands.
- **Full skins in the stack.** Today looks live in the Transform and Zone layers, which are temporary and end with the
  body. A full skin the player chooses is persistent, so it needs its place: a new layer or a field in the record
  (`FPTAppearance`).
- **Outfit bonus layer.** Which F6 attribute layer outfit bonuses use, possibly a dedicated "Outfit" layer in a spare
  channel (8 or 9). Recorded as an open item in ADR-005.
