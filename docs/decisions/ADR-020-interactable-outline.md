# ADR-020: A yellow outline on usable things (real outline on PC Medium+, rim elsewhere)

- **Status:** Accepted
- **Date:** 2026-10-03
- **Milestone / chapter:** M2, the user's night block 5 (updates ADR-014)

## Context
- ADR-014 (S4c) lit usable things (sign, chest, NPC) with a cheap cyan Fresnel rim through Custom Primitive Data: no
  extra pass, fine on a phone, but soft and easy to miss on PC.
- The user (2026-10-03): a **yellow outline**, visible when the object is in range or under the mouse. On PC (Medium
  and up) a real outline (custom depth/stencil + post-process); on mobile and Low the light rim.
- The art direction (`arte.md` §6) reserved cyan for interactables; the user's choice wins: yellow marks usable things.
- Vol. 2 ch. 2 rejects a post-process outline for the selected target on mobile (an extra pass); a PC-only path keeps
  that rule for phones.

## Decision
- **Two modes, one switch:** `PTInteraction::UseOutline` = desktop, SM5 (not the mobile preview), an outline material
  set, and `sg.PostProcessQuality >= OutlineMinQuality` (1 = Medium).
  - **Outline:** the highlighted meshes render Custom Depth with stencil `OutlineStencilValue` (`r.CustomDepth=3`);
    `M_PT_Outline` (post-process, after tonemapping, built by `Tools/unreal/m2b5_outline.py`) paints a 2 px yellow
    edge where a pixel has no stencil but a neighbor does. The local trainer's camera gets it as a blendable once
    (`UPTFocusComponent::EnsureOutlinePostProcess`, async load).
  - **Rim:** CPD Highlight on `M_PT_Prop`, now yellow (`HIGHLIGHT_COLOR` in `m2s4_creature_assets.py`).
  - `UPTInteractableComponent::ApplyHighlight(bHighlighted, bOutline)` sets one or the other, never both.
- **What is lit:** every usable thing within its interaction range, plus the one under the cursor and the focused one
  (`UPTFocusComponent::UpdateHighlight`). Creatures keep their own warm rim on hover (ADR-013).
- **Script gate for materials:** `UPTEditorLevelLibrary::GetMaterialCompileErrors` waits for the shaders and returns
  the errors; a commandlet needs `-AllowCommandletRendering` (with the default null RHI there is no material resource,
  and the statistics read zero).

## Consequences
- PC Medium+ pays one full-screen post-process pass and a custom depth pass that draws only the lit props.
- The quality is read when the local body first highlights something; a change of the post-process quality applies to
  the next body (a respawn). Refreshing it live waits for the options menu.
- Guard: `PT.Gameplay.Interaction.Highlight` (both modes).

## Alternatives considered
- **Outline everywhere:** an extra full-screen pass on phones (Vol. 2 ch. 2 says no).
- **Inverted-hull outline:** `arte.md` §1 rules out outline shells; it also doubles the mesh draws.
- **A dynamic material per object:** ADR-007 and ADR-014 keep shared materials and CPD.
