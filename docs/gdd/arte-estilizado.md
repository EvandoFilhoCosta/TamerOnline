# Art direction: stylized world (PROVISIONAL DRAFT, 2026-10-05)

**Status: a draft for the user to review. `docs/gdd/arte.md` stays the art direction in force until this is
approved** (ADR-022, proposed). Written after the user decided that the world will be stylized, to match the
creatures, and after the first test map (`L_ArtTest_Stylized`, local; screenshots in
`docs/media/screenshots/2026-10-06/`).

## 1. The style in one sentence
A stylized, hand-painted-looking world with simple shapes and clear color areas, read from a high camera, in the same
visual family as the creatures: soft vinyl creatures on a painted world, not on a photographic one.

## 2. What changes from `arte.md`
| Topic | `arte.md` (in force) | This draft |
|---|---|---|
| Environment materials | Honed marble, weathered stone, worn steel, glossy blue stone (hard-surface, semi-realistic) | Painted diffuse, broad color areas, little micro detail; roughness high and even |
| Texture look | Baked AO and curvature, normal-map micro detail | Hand-painted or stylized diffuse; the normal map only for big forms |
| Vegetation | Not detailed | Chunky canopies, big leaves, saturated but few hues per biome |
| Ground | Kit floors and Landscape layers | The same structure (`mundo.md`), stylized tileable textures, strong large-scale variation |
| Water | Planes with a stylized water material | The same, opaque or lightly translucent, readable from above (the test's translucent pack water came out white seen from above) |
| Accents and emissive | Cyan inlays as light and guidance | Kept: emissive is still the light in caves and the guide to paths |
| Usable things | Yellow outline (ADR-020) | Kept |

## 3. What does not change
- The budgets (`docs/budgets.md`) and ADR-001: no Nanite, Lumen, VSM or lightmaps; forward + MSAA on mobile.
- The camera readability rule (`arte.md` §2): silhouette first; nothing may hide the trainer or the creatures.
- The modular kit on the 2 m grid and the world pipeline (`docs/gdd/mundo.md`).
- Creatures: `M_PT_Creature` as it is (roughness 0.65, specular 0.35, the soft rim).

## 4. What the first test showed (2026-10-05)
- **It fits the creatures better** than the gray blockout: saturated ground, big simple shapes, no fine noise.
- **Scale and occlusion are the real risk:** the packs' rocks, cliffs and palms are built for a third-person camera;
  at the gameplay camera a cliff rock fills the screen and a palm hides the trainer. Rules to adopt: tall props only
  at the edge of walkable areas; canopies never over a path; a maximum prop height near paths (to decide).
- **The packs are far over budget as delivered** (Nanite on, pines of 13–62 k triangles, 8192² textures): usable only
  after a reduction pass (LOD0 dropped or decimated, textures at 1024²–2048²).
- **Shadows are heavy** with the L_Dev light: stylized foliage casts dense shadows that darken the ground. To tune:
  softer or lighter shadows, or no cast shadow on low foliage.
- **Mixing packs works for ground and rocks, less for trees:** the MegaKit trees (CC0) and the Wildlands pines differ
  in leaf style. One tree family per biome.

## 5. Open decisions for the user
1. Approve the stylized direction as the one in force (then this file replaces `arte.md` and ADR-022 is accepted).
2. One reference pack as the style anchor, or our own models in that style? (Licenses per pack:
   `docs/pipeline/external-art.md`.)
3. The palette per biome (the test used the packs' own colors).
4. Maximum prop height near paths, and whether canopies fade like roofs.
5. Shadow softness for the stylized look.
