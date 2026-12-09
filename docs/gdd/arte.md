# Art direction (arte)

Decided 2026-09-30. Constraints: **ADR-001** (rendering baseline) and **`docs/budgets.md`** (triangles, textures, draw
calls, presets). Read this file, together with the budgets, before any content task: modeling, texturing, materials,
lighting, VFX or UI art.

## 1. The style in one sentence
Semi-realistic, stylized real-time 3D that runs on a phone. It uses PBR materials and a single strong sun, with no
Lumen, Nanite, VSM or ray tracing (ADR-001). Cute, warm creatures stand in a cooler, grounded world.

| We use | We never use |
|---|---|
| PBR materials (legacy shading model, no Substrate) | Outlines or inverted-hull shells |
| One strong directional sun with cascaded shadow maps | Cel or toon shading, stepped lighting ramps |
| Cool blue-gray sky fill (sky light captured once) | Painterly, hand-painted-look or pixel-art textures |
| Strong ambient occlusion baked into the textures | Depth of field (also no motion blur, per ADR-001) |
| Contact shadows under characters | Dynamic GI, ray-traced reflections or shadows |
| Emissive accents with bloom | Lightmaps (ADR-001) |

## 2. Camera readability rule
**Everything is judged at the gameplay camera, and then on a phone screen.** Never sign off an asset from a close-up
in the asset editor.

- Gameplay camera (`APTTrainerCharacter`): pitch −52°, FOV 50, arm 1300–1900 cm (default 1600).
  - At the default arm the view is about 15 m wide. A 1.8 m trainer is roughly 140 px tall at 1080p and about 1 cm
    tall on a 6" phone.
- **Silhouette first.** At that size a character reads by shape and two or three color masses, not by texture detail.
  If a design only reads up close, simplify it.
- **Value separation.** Characters must separate from the ground by value, not only by hue. Check it with the
  viewport in grayscale.
- **Test on the Android preview** (Mobile Previewer, Android_Mid and Android_High) before an asset is called done.
- Close-ups (trainer profile preview, cutscenes) are a bonus. They never drive a design decision.

## 3. Creatures
- **Cute mascot designs with chibi proportions:** oversized rounded head (around a third to half of the total height),
  short chubby body, stubby limbs.
- **Surface:** smooth matte vinyl-toy look. Low specular, soft broad roughness, no pores, scales or fur strands. Only
  minimal skin detail: a few large shapes (belly plate, flame tip, stripes) carry the design.
- **Color:** warm, saturated focal colors. Creatures are the warmest and most saturated thing on screen (§6).
- **Emissive parts** (flame tails, glowing markings) use the emissive channel, so bloom picks them up on presets that
  have it.
- **Budgets:** triangles, bones, material count and texture size per creature class are in `docs/budgets.md` §3.
  Rounded shapes spend triangles on the silhouette, not on interior detail.

## 4. Humans (trainers and NPCs)
- **Realistic adult proportions,** about 7 heads tall, on the **UE mannequin skeleton** (Manny/Quinn), so engine and
  marketplace locomotion works unchanged. Until the Blender trainer exists, Manny and Quinn are the graybox bodies.
- **Simple, readable outfits** with **clear color regions.** Each outfit is split into up to 4 dyeable regions (for
  example head, body, legs, feet), Tibia-style. A region is one clean color mass, so a recolor reads at gameplay
  distance.
  - Regions are authored as an RGBA mask texture, one channel per region, used by the shared outfit master material.
    See `docs/gdd/aparencia.md`.
  - Avoid prints, small logos and fine patterns: they alias and vanish at gameplay distance.
- Humans are slightly less saturated than creatures, so creatures stay the focal point.

## 5. Environments
- **Shapes:** beveled or chamfered hard-surface forms. No razor-sharp edges: a bevel catches the sun and makes a
  highlight line that reads from above, even without bounce light.
- **Materials:** honed (satin) marble, weathered warm-gray stone, worn dark steel, glossy blue stone, recessed cyan
  emissive inlays, carved runes.
- **It is not only ruins.** The same language must cover towns, routes and caves:
  - **Towns:** warm-gray stone and beige plaster, dark steel fittings and roofs, cyan inlays as signage and lamps.
  - **Routes:** grass, earth and rock in desaturated warm tones; stone markers and bridges from the same kit.
  - **Caves:** darker stone, glossy blue stone and crystals as the light source (emissive), with pools of cyan light.
  - **Ruins and dungeons:** marble, runes and inlays at full strength.
- Built from the modular kit on a fixed grid (Vol. 3 ch. 1). Kit pieces and houses follow `docs/budgets.md` §3.

## 6. Palette
- **World:** desaturated warm grays and beiges carry most of the screen.
- **Accents:** cool cyan and azure for emissive inlays, water, glossy stone and UI highlights. **Usable things are
  marked yellow** (an outline on PC, a rim on phones; the user's choice, ADR-020).
- **Focal point:** warm creatures (orange, red, yellow, warm greens). Nothing in the environment is as warm and
  saturated as a creature.
- The sky fill is cool blue-gray, so shadowed areas lean cool and sunlit areas lean warm. That temperature split does
  much of the work that bounce light would do.

## 7. What we lose without full UE5 lighting, and how we compensate
| We lose | Effect on screen | We compensate with |
|---|---|---|
| Bounce light (no dynamic GI, no lightmaps) | Shadows are flat and dark; interiors and caves go black | Cool sky-light fill; strong baked AO in textures; emissive props as fake local light; a light warm tint in the albedo of surfaces that would receive bounce |
| Soft area shadows (no VSM, 1–2 cascades) | Harder, lower-resolution sun shadows | Contact shadows under characters; blob shadow decal on Android_Mid (`docs/budgets.md` §6); baked AO in every crevice |
| Rich reflections (no Lumen reflections, SSR only on PC High) | Glossy surfaces look dull or wrong | Keep glossy materials rough enough to read with the sky light; a few static reflection captures per area; honed (satin) instead of mirror polish |
| Dynamic ambient occlusion (off in ADR-001) | Objects look pasted onto the ground | AO baked into textures and vertex color; grime decals at the base of walls and props |
| Many dynamic local lights (0–8 by preset) | Night, caves and interiors lack light pools | Emissive inlays and crystals with bloom; light cards and decals for fake pools on low presets |
| Auto exposure (off) | No adaptation between bright and dark areas | Manual exposure per area; caves are lit, not simply dark |

### 7.1 The numbers in use (2026-10-02, PROVISIONAL, the user's block 6)
- **Creatures** (`M_PT_Creature`, `Tools/unreal/m2s4_creature_assets.py`): Roughness 0.65, Specular 0.35 and a soft
  rim light (`RimStrength` 0.12: Fresnel × base color in the emissive), the middle between the first plastic (0.7 /
  0.5) and the too-matte pass (0.85 / 0.2): still vinyl, with a little shine and a readable silhouette (the user's
  night block 6, 2026-10-03).
- **L_Dev** (`Tools/unreal/m2b6_dev_lighting.py`): the light was blown out because auto exposure is off and the default
  fixed exposure (about EV100 0, with `r.DefaultFeature.AutoExposure.Bias=1`) suits a much dimmer scene than a 10 lux
  sun. Now one unbound PostProcessVolume, `PT_DevExposure`: Manual exposure, no physical camera, compensation -2 EV
  (a 10 lux sun meters at about EV100 2), bloom 0.4. Sun 10 lux, warm (255, 240, 219); sky light 1.0, cool tint
  (209, 224, 255). Each area of the real world gets its own volume like this one (§7, "manual exposure per area").
- Judge at the gameplay camera and on the Android preview; change the numbers in the scripts and run them again.

## 8. Cheap detail techniques
These make the world richer without breaking the budgets.

- **Trim sheets.** Kit pieces and houses share 2048² trim sheets (`docs/budgets.md` §3): bevels, moldings, inlay
  strips and rune bands. One material covers many pieces, which also keeps draw calls down.
- **Decals.** Grime, cracks, moss, puddles and wet streaks break up repetition. They use deferred decals on PC and
  mesh decals (projected quads) where mobile needs them. They are counted in the draw call budget.
- **Baked AO and curvature.** Baked in Blender or Substance per asset, and packed into the texture set. Curvature
  drives edge wear (lighter chipped edges, darker cavities).
- **Normal-map micro detail.** Chisel marks, pitting and fabric weave live in the normal map, not in geometry. A tiling
  detail normal is optional on PC High.
- **Vertex-color variation.** Tint, dirt and wetness per instance or per vertex, so one kit piece doesn't repeat
  identically. It costs nothing on mobile.
- **Hero props.** Points of interest (the creature center counter, a shrine, a dungeon gate) get more triangles and
  their own texture. Fillers stay cheap. The eye goes where the detail is.
- **Emissive accents.** Cyan inlays, runes and crystals double as lighting (§7) and as guidance toward paths and
  interactables.

## 9. Texel density and LODs
These are starting numbers. Measure them in the real game and adjust, the same way as `docs/budgets.md`.

**Texel density**

| Asset | PC | Mobile |
|---|---|---|
| Environment (kit, props, terrain) | 256 px/m | 128 px/m (top mip dropped by the device profile / LOD bias) |
| Characters (trainers, creatures) | about 512 px/m, inside the texture sizes in `docs/budgets.md` §3 | half, as budgeted (512² / 1024²) |
| Hero props | up to 512 px/m | 256 px/m |

The screen shows about 128–160 px per meter at 1080p with the gameplay camera, so 256 px/m for the environment keeps it
sharp up to 1440p. Characters get more because the profile preview and cutscenes show them up close. Trim sheets set
their own density; keep it consistent across one kit.

**LODs** follow `docs/budgets.md` §3: LOD1 ≈ 50%, LOD2 ≈ 25%, LOD3 ≈ 10%. On mobile, LOD0 can be skipped by platform
config. Because the camera is fixed and high:
- The first LOD switch comes early. A creature at the edge of the screen rarely needs LOD0.
- Keep the silhouette in every LOD: remove interior loops first, and never the head shape or ears.
- Small props have no cast shadow (`docs/budgets.md` §3). Their LOD1 can be the last one.

## 10. Future option: a Lumen PC Epic preset (not now)
An optional PC Epic preset with Lumen GI and reflections could be added during final polish (M11). It is **not** part of
the plan now:
- It doubles lighting work: every area would need tuning and checking in two lighting models.
- It would reverse part of ADR-001, so it needs a new ADR that supersedes it for that one preset.
- Every asset must still look right without it. The baseline above stays the reference look.

## 11. Lighting test: four variations (PROVISIONAL, 2026-10-07: the user chooses)
Made on the local map `L_ArtTest_Stylized` by `Tools/unreal/art_test_lighting.py` (nothing is saved in the map; the
variations are numbers in the script). Each one is the same five pieces, all inside ADR-001: one directional sun, a
sky light (captured once, never real-time), exponential height fog, a **fixed exposure** (manual) and a small grade
(white balance, saturation, contrast, bloom). No Lumen, no Nanite, no Virtual Shadow Maps.

| Variation | Sun (pitch, color) | Sky light | Fog | Exposure / grade | How it reads at the gameplay camera |
|---|---|---|---|---|---|
| `manha` (morning) | 36 degrees, warm white, x0.95 | x1.3, cool | light, warm | +0.6 EV, 6000 K | soft and warm; long shadows that sometimes cover the trainer |
| `meio_dia` (midday) | 62 degrees, white, x1.0 | x1.0, blue | thin, blue | +0, 6500 K | **the clearest**: short shadows, colors as painted, the ground reads everywhere |
| `fim_de_tarde` (late afternoon) | 28 degrees, orange, x0.9 | x1.2, violet | denser, orange | +0.9 EV, 5600 K | the most mood; the grass goes olive and long shadows cross the play area |
| `nublado` (overcast) | 55 degrees, weak, x0.3 | x1.5, grey | densest, grey | +0.4 EV, 7000 K, less saturation | flat and even: the easiest to read, the least lively |

Screenshots (scenery and the trainer only, 1280x720, PC Low and Epic, forest / fire / ice):
`docs/media/screenshots/2026-10-07/iluminacao/<variation>_<biome>_<preset>.png`.

**Cost.** GPU time from the engine's CSV profiler (the number `stat GPU` shows), forest view, in the editor viewport:

| Variation | Low (ms) | Epic (ms) |
|---|---|---|
| manha | 0.93 | 1.54 |
| meio_dia | 1.67 | 1.46 |
| fim_de_tarde | 1.32 | 1.41 |
| nublado | 1.67 | 1.53 |

Read it honestly: three runs gave values between 0.9 and 1.8 ms with no order that repeats (Low above Epic in two
rows), so **the difference between the variations is inside the noise**. That is expected: all four use the same
passes (one shadowed directional light, one sky light, one fog, one tone map); only numbers change. The PC was in use
during the measure and the editor viewport is not the game: the budget check of the chosen one belongs to the
acceptance battery's capture (`budgets.md`), not to this table.

**Proposal.**
- **Default for the maps: `meio_dia`.** A top-down game needs the ground and the marks on it (rings, the area of a
  move) readable first; midday has the shortest shadows and keeps the palette of §6.
- **`fim_de_tarde` and `manha` as the mood of specific places** (a route at dusk, a town in the morning), set per map,
  not as a clock.
- **`nublado` for caves' entrances, swamps and rain** later.
- **No day and night cycle now:** a moving sun means moving shadows on every platform and four grades to keep
  readable; it can come as a slow per-zone blend after the Vertical Slice.
- To keep one in the local map: `PT_LIGHT_APPLY=meio_dia` with the same script (it saves the map; it stays local).

## 12. The mood of each place (2026-10-08; ADR-025 §10 replaces the choice of §11)
The user's answer to §11 was not one of the four variations: **each kind of place has its own mood, always the same,
and there is no day and night cycle.** Lighting is not realistic. What was wrong in the stylized test (shadows too
dark, an empty and too clean world, repeated textures, ugly water) is in ADR-025; this section is what is built.

- **A mood is data** (`UPTBiomeMood`, `/Game/TamerOnline/World/Moods`): the sun's color, strength and direction, the sky
  fill, the height fog, and the grading (exposure, saturation, contrast, tint). `Tools/unreal/world_moods.py` writes
  them; change a number there and run it again.
- **A mood volume** (`APTMoodVolume`) is a box of the map with a mood and a priority; one volume may cover the whole
  map. `UPTMoodSubsystem` (clients only, cosmetic, no tick) finds the map's sun, sky light, height fog and unbound
  post-process volume and blends them, over the mood's `BlendSeconds`, to the mood of the box **the local player's
  body** is in. Outside every box the map keeps its own lighting.
- **The fill in the shade** is the sky light with a flat gray cubemap (a plain ambient light the mood tints). A
  captured sky gave almost nothing: that was the "shadows too dark" of the test.

| Mood | Where | What it looks like (PROVISIONAL numbers, to be judged on screen) |
|---|---|---|
| Forest | fields and woods; the whole L_Dev | daytime, strong contrast, more saturation, open shadows, a light green haze |
| Snow | ice and snow; the Ice strip of L_Dev | overcast and cold but never dark: a weak sun, a big cool fill, pale fog, less color |
| Ghost | the dark island of Ghost types; the Rock strip of L_Dev | a low violet light, thick dark fog, little color, more contrast |
| Desert | deserts | a high hot sun, warm fill, dust |
| Ruins | the deserted island of ruins, Psychic types | a low pink-violet light |
| Volcano | volcanic ground; the Fire strip of L_Dev | red light from low, smoke |

Not done, and why:
- **Density** (props, flowers, marked paths, felled trees, ruins), **water** worth looking at, **snow in the air and
  footprints**: these are content. They need the packs imported under the new direction and the first real map (M7).
- The local stylized test map (`L_ArtTest_Stylized`) was not reworked: it is the map the user rejected.
- Per-preset checks on the phone preview (the fog and the grading on mobile forward).

## 13. Composition: what makes a place read as a place (2026-10-10, the user's feedback on the art tests)
The second test (a map packed with props) was judged: **lighting good, the rest wrong, and not for lack of density.**
The rules the user gave, which every map follows from now on (`Tools/unreal/art_composed_map.py` is the example):
- **The ground is never a flat colour.** Grass is grass (a texture and tufts); dirt is a dirt texture; where trees
  stand near a path, leaves and branches lie on it.
- **Things sit together.** Several trees in a grove, then open ground; a pile of rocks; a patch of flowers. Never an
  even spread.
- **Contrast inside a group.** Among green trees, one less green or yellow; one rock pile against the trees, another
  alone.
- **Not too full.** The player walks between the trees and creatures stand there: clearings and paths stay open, and
  a canopy must not hide the play space.
- **Plants move** (wind), a few, in some places.
- The mood per place (section 12) stays as it is.
Known limits of the test map: the ground is a tiled plane, not a painted landscape (M7); the tufts are single actors
(a real map uses instanced foliage); budgets were not measured on it.
