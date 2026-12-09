# ADR-022: A stylized world (PROVISIONAL, proposed)

- **Status:** In review again. The user tested it on 2026-10-08 and **did not approve the result** (ADR-025 §10): the direction
  (stylized, neither cartoon nor realistic) stands, the test map does not. Next: a mood per biome (done, `arte.md` §12) and a denser world
- **Date:** 2026-10-05
- **Milestone / chapter:** M7 preparation; `docs/gdd/arte.md`, `docs/gdd/mundo.md`

## Context
- `arte.md` (2026-09-30) describes a semi-realistic hard-surface world (marble, stone, steel). On 2026-10-03 the user
  first chose realistic Quixel/Fab materials for the world; on 2026-10-05 the user decided the opposite: **the world
  is stylized, to match the creatures.**
- The creatures are stylized vinyl; on a photographic ground they look pasted on.
- The user bought or collected stylized environment packs and asked for a test with them.

## Decision (proposed)
- The world's art direction becomes **stylized** (`docs/gdd/arte-estilizado.md`, a draft). The budgets, ADR-001, the
  kit grid and the world pipeline stay as they are.
- A local test map, `L_ArtTest_Stylized`, remakes the three test biomes and a lake with pack assets. The packs and the
  map stay **local and git-ignored** until the style and each pack's license are approved
  (`docs/pipeline/external-art.md`).
- A pack is used only when its origin and license are confirmed; one pack with an unverified origin was left out.
- Third-party assets enter the repository only through the intake process (origin, author, license, date checked,
  planned use, cost against the budget, approval), per asset.

## Consequences
- `arte.md` §5–§8 (materials, detail techniques) will be rewritten if this is accepted; §2 (camera readability), §9
  (texel density, LODs) and the palette's accent rules stay.
- Marketplace packs need a reduction pass before they can be used in the game (Nanite off, lighter LOD0, smaller
  textures); "bought" does not mean "inside the budget".
- The decision of 2026-10-03 (realistic Quixel/Fab materials) is superseded if this is accepted.

## Alternatives considered
- **Keep the semi-realistic direction of `arte.md`:** the user moved away from it after seeing the creatures in game.
- **Commit the packs now:** not before the style is approved and each license is confirmed.
