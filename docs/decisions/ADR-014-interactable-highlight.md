# ADR-014: Highlighting what the player is about to use

- **Status:** Accepted
- **Date:** 2026-10-02
- **Milestone / chapter:** M2 · S4c (Vol. 1 ch. 13 interaction; Vol. 2 ch. 2 "no post-process outline")

## Context
With creatures, signs, chests and NPCs close together, the player has to see **what the Interact button will use**
before pressing it, on every device:
- mouse: what is hovered;
- gamepad and touch: what the focus picked in front of the trainer (ADR-008).

Constraints:
- **The weakest platform sets the budget** (rule 7, ADR-001): no extra render pass for a cosmetic.
- **`arte.md` §1 bans outlines and inverted-hull shells.** Interactables use the cool cyan accent (§6).
- **One focus service** (ADR-008): the highlight must follow it, not run a second detection.
- **The selected creature already has its own marker** (the ring, ADR-013).

## Decision
- **The focus decides; the object shows it.** `UPTFocusComponent::UpdateHighlight` (local, on its 0.2 s timer) picks the
  hovered `Interact` candidate, else the focused one. It calls `IPTFocusCandidate::SetFocusHighlight(true)` on it and
  `(false)` on the previous one.
- **CPD, not a material instance or a pass:** `UPTInteractableComponent::SetFocusHighlight` writes Custom Primitive Data
  `Highlight` (index `PTInteraction::HighlightCpdIndex` = 0) on every primitive of its owner.
- **The material does the look:** `M_PT_Prop` (props and interactables) adds `Fresnel(3) × HighlightColor (cyan) ×
  HighlightIntensity × Highlight` to the emissive. That is a rim of light on the object's own pixels: no extra pass, no
  new draw call, the same shared material instance. It also keeps working after a mesh merge, the same reasons as the
  dye (ADR-007).
- **Local and cosmetic:** nothing replicates. Every player sees what *they* would use.
- **The test NPC** (`APTNpcActor`, `BP_PT_Npc`, `Interaction.Talk`) says one phrase (`PTWorld Npc.Default`). The sign and
  the chest are dressed in `M_PT_Prop` instances, so all three show the highlight.

## Alternatives considered
| Alternative | Why not |
|---|---|
| Post-process outline (custom depth + stencil) | An extra pass and custom depth on mobile; outlines are banned by `arte.md`. |
| Inverted-hull shell | Doubles the triangles of every interactable; also banned by `arte.md`. |
| A dynamic material instance per object | One MID per interactable and per player view; breaks instance sharing and future merges (ADR-007's reasoning). |
| Overlay material (`OverlayMaterial`) | A second draw of the mesh: the extra cost we are avoiding. |
| A floating icon or prompt only | Already exists (the prompt widget). It names the action, but doesn't show which of two close objects. |

## Consequences
- **Positive:**
  - nearly free on every platform;
  - the same rule for mouse, gamepad and touch;
  - any future prop that uses `M_PT_Prop` gets it.
- **Negative / costs:**
  - only meshes whose material reads CPD 0 as `Highlight` light up. A future interactable with its own material needs the
    same three nodes, or `M_PT_Prop`.
  - CPD index 0 means different things on different master materials: `M_PT_Creature` uses it as Vitality. That's fine
    because no mesh uses both materials, but it is written down in both places.
- **Follow-ups:**
  - Check the Fresnel rim on the Android preview when the mobile chapter comes (M10).
  - The real NPCs (Vol. 3) reuse `Interaction.Talk`.

## Update (2026-10-03)
Superseded in part by ADR-020: the rim is yellow now, and on PC with Medium+ post-process quality a real outline
(custom depth/stencil + post-process) replaces it. Everything usable within range is lit, not only the focused one.

