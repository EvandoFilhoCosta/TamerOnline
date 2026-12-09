# ADR-015: The partner's lifecycle and its brain

- **Status:** Accepted
- **Date:** 2026-10-02
- **Milestone / chapter:** M2 · S5 (Vol. 2 ch. 6)

## Context
- The partner is the heart of the game: the trainer releases it, it follows, fights (S6) and comes back.
- A creature that belongs to someone is a record (F5, ADR-012); the actor is only its manifestation.
- The book asks for:
  - HP written back on recall;
  - a fainted partner that goes back by itself and stays in its ball until healed;
  - a follow without jitter (hysteresis, sparse repaths, a rescue teleport), run by a StateTree on the server.
- StateTree has almost no Python API, and our assets are built by versioned scripts.

## Decision
- **One server path for the lifecycle:** `PTPartner::Release` and `PTPartner::Recall`. The controller's RPC, the faint
  timer and logout all use them.
  - Release takes the lead conscious record, checks it (`CheckRelease`), loads the species and the body class
    asynchronously, and spawns the body deferred with `SetPartnerOf` and `InitFromRecord`.
  - Recall writes Health and Mana into the record, then destroys the body.
- **The actor knows it is a partner,** and every client knows it too: `bIsPartner` replicates once. The owner is the
  trainer's controller, which gives the partner its side for hostility and Mixed ASC replication.
- **The trainer-level layer** is the same curve on the creature's attributes (a second native GE class,
  `UPTGE_Layer_PartnerTrainerLevel`), so a partner's power follows its trainer (Vol. 2 ch. 12.2).
- **The brain: a StateTree built in C++.** `UPTPartnerStateTreeBuilder` (PTEditor) creates `ST_PT_Partner` with the
  engine's own factory (AI component schema), adds Root → Follow with the C++ task, compiles and saves it. A script runs
  it, so the tree is reproducible like any other asset.
  - **Plan B:** `UPTPartnerFollowComponent` runs the same `PTPartnerFollow::Step` on a timer, if the tree is off
    (`bPartnerUsesStateTree`) or doesn't load.
  - The battery checks which brain runs.
- The follow logic is one pure, tested function (`PTPartnerFollow::Decide`). The StateTree task and plan B only call
  `Step`.

## Alternatives considered
| Alternative | Why not |
|---|---|
| A StateTree authored by hand in the editor | Not reproducible by script; the user tests later, the pipeline must rebuild it unattended. |
| Follow logic only in a C++ component (no StateTree) | The book's brain grows into Follow, Fight and Return (S6, S7); a StateTree is the place for that. Kept as plan B. |
| `MoveToActor` (the engine repaths as the goal moves) | It repaths constantly: the jitter the book warns about. |
| The record on the actor as the source of truth while out | Two truths. The record stays the truth; the actor writes back on recall and faint. |

## Consequences
- **Positive:**
  - S6 adds a Fight state to the same tree;
  - S7 reuses the task style for the wild brain;
  - the lifecycle is one function pair for every caller.
- **Negative / costs:**
  - The tree is generated, so editing it by hand in the editor is overwritten by the script (by design, like the
    creature data).
  - A server-wide rescue-teleport counter exists for diagnostics.
- **Follow-ups:**
  - S6: Fight and the Attack/Stay/Return commands (book 6.3).
  - Throw, recall and materialize visuals as GameplayCues when the VFX library exists.
  - Swaps with cooldown and the creature wheel (S8, M4).
