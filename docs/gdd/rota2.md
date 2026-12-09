# Route 2 — PROVISIONAL

Route 2 connects Verdélia to the forest in L_World01. It is harder than Route 1:
familiar base forms share encounters with their next evolution or a starter's
first evolution. Every included species has a local model in
`Saved/Reports/local-creature-audit.md`.

| Table suffix (`World01_Route2_`) | Common species (weight 2) | Evolved species (weight 1) | Max alive |
|---|---|---|---|
| Criatura 017 | Criatura 016 (16) | Criatura 017 (17) | 3 |
| Criatura 002 | Criatura 069 (69) | Criatura 002 (2) | 3 |
| Criatura 005 | Criatura 013 (13) | Criatura 005 (5) | 2 |
| Criatura 008 | Criatura 016 (16) | Criatura 008 (8) | 2 |

Each table rolls about 66.7% base forms and 33.3% evolved forms. All entries have
`min_alive=0` so guaranteed minimums do not override those weights, and a 5% leader
chance. Each table has a 0.5% shiny chance and place key `Place.World01.Route2`.
These are probabilities per spawn, not guaranteed proportions of living creatures.
Only the first evolution step is used; final starter forms are reserved for later
difficulty. Criatura 014 (14), Criatura 026 (26) and Criatura 070 (70) are excluded because the
audit reports no local model.

The `Route2` mood is slightly cooler and greener than Route 1's `Forest`: cooler
sun and sky fill, a greener tint and slightly denser green fog, with open shadows
and unchanged exposure. Aurora, Route 1 and Verdélia currently share `Forest`.
Lighting remains constant, with no day/night cycle. Numbers need visual review.

Route 2 is data only: it does not yet exist in L_World01. The owner must first
supply the Blender map section with a walkable connection from Verdélia to the
forest, clear encounter spaces and area bounds. Then the map script places spawn
zones referencing these tables and a Route2 mood volume with priority above the
shared Forest volume. Zone bounds, navigation and the visual transition need
in-map review. No L_Dev volumes are added.

The weighted mixed tables follow this Route 2 brief and provisionally differ from
the single-species fixed points in `mundo.md` §20; reconcile placement with that
guidance when integrating the map. `spawn_tables.py` already reads the new rows
and generates deduplicated index places; assets and generated index configuration
are produced later through the existing pipeline.
