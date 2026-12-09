# ADR-030: Confirmed quick items, map and menu controls

Date: 2026-10-08 (actual session date; earlier project entries use later editorial dates).
Status: Accepted by the user in this session.

## Decision

- Quick items 3 and 4 keep the removed move 7/8 combinations: LT + X and LT + B; keyboard 7 and 8.
- Keyboard M opens Map, Esc opens Menu; B remains Bag.
- Gamepad View tap opens the index, View held for 0.4 seconds opens Map; Start opens Menu. Bag is a menu tile.
- Touch uses the corresponding icon buttons.

## Implementation and verification

These bindings and the temporary choice-box menu already exist in the current implementation:
`Tools/unreal/m1_create_input_assets.py`, `Source/PTGameplay/Private/Framework/PTPlayerController.cpp`,
`Source/PTUI/Private/Combat/PTMoveBarWidget.cpp` and `Source/PTUI/Private/Tests/PTInputCoverageTest.cpp`.
The map screen remains a coming-soon message. This decision does not certify the final canvas screens.
`PT.UI.Input.DeviceCoverage` exists; its rerun in this session was blocked by an already-running editor.
The historical report `Saved/Automation/PTTest/20261008-023534/summary.json` reports 133 unit tests;
the older devlog says 135, so its count must not be treated as proof that the new catalog tests ran.
