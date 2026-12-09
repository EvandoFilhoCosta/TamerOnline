# ADR-010: Net relevancy is measured from the trainer's body

- **Status:** Accepted
- **Date:** 2026-10-01
- **Milestone / chapter:** M1 · Vol. 1 ch. 10 (networking), found by the acceptance battery (ADR-009)

## Context
The acceptance battery's relevance step (1.1) gives bot 3 a 12 m cull distance, walks it away and back, and expects the
other bots to see it again. It never came back, in both runs, although bot 3 got home.

The 5.8 source shows why: the legacy net driver builds one `FNetViewer` per connection and takes its `ViewLocation` from
`APlayerController::GetPlayerViewPoint` (`NetDriver.cpp`, `FNetViewer::FNetViewer`), which on the server is the client's
camera (the camera cache from `ServerUpdateCamera`). `AActor/APawn::IsNetRelevantFor` then compare that point with the
cull distance. Our top-down camera arm is 13–19 m (`APTTrainerCharacter`, default 16 m), so every cull distance is
measured from a point in the sky: anything under ~16 m is never relevant, and larger ones are skewed by the zoom.

Design intent (Tibia-like): what a player receives depends on where the **trainer** is, not on the zoom.

## Decision
Distance relevancy is measured from the viewer's body.
- `PTNetRelevancy::GetViewerLocation(RealViewer, ViewTarget, ViewPoint)` (PTCore): the viewer controller's pawn, else
  the connection's view target (if it is not the controller itself), else the engine's view point.
- `APTCharacterBase::IsNetRelevantFor` (trainers and creatures, today the only replicated distance-culled actors) calls
  `Super::IsNetRelevantFor` with that location. The engine's rule is otherwise unchanged.
- `PT.Gameplay.Net.Relevancy` tests the helper, the trainer case with a camera-like view point, and fails if any native
  replicated, distance-culled actor class of ours does not derive from `APTCharacterBase`.
- The battery keeps `RelevanceCullDistance=1200`: it now tests the rule.

## Alternatives considered
| Alternative | Why not |
|---|---|
| Raise the test's cull distance above the camera distance | Hides the problem; real cull distances would still be measured from the camera and change with the zoom. |
| Override `APTPlayerController::GetPlayerViewPoint` on the server | One hook for legacy and Iris, but it also feeds World Partition streaming sources, `GetActorEyesViewPoint` (traces) and, on clients, the audio listener. Not relevancy-only. |
| A custom `UNetDriver` / Replication Graph | The legacy driver has no virtual between building `FNetViewer` and using it; a custom driver or graph is far more code for one rule. Revisit with the server work (M10). |
| `bUseClientSideCameraUpdates = false` | The server would compute the camera itself; still the camera. |

## Consequences
- **Positive:** cull distances mean "metres around the trainer"; zoom no longer changes what a client receives; the
  battery's relevance step tests real behaviour.
- **Negative / costs:** each new replicated, distance-culled actor class needs the override (the unit test catches a
  missing one). Net priority still uses the camera position and direction (ordering only).
- **Follow-ups:** Iris does not call `IsNetRelevantFor` (views come from `GetPlayerViewPoint` in
  `UNetDriver::UpdateReplicationViews`); if Iris or a Replication Graph is adopted (M10), move this rule into that path.
