# Capture and the fainted body (M4)

Source: Vol. 2 ch. 10 (faint and loot) and ch. 11 (capture). Decision record: ADR-023. Numbers are PROVISIONAL.

## 1. The fainted body
- A wild creature that reaches 0 HP gets `State.Dead` and **its own actor becomes the body**: it lies there, blocks
  nobody (the capsule ignores pawns; the cursor still finds it), and is removed after `FaintDespawnDelay` (60 s; the
  book: 45 to 90). The spawn zone replaces the creature on its own clock, body or not.
- **Owner:** the player who owns the defeat (`UPTKillCreditSubsystem`, F10). For `BodyOwnerSeconds` (25 s; the book: 20
  to 30) only the owner may loot and capture; after that anyone. A body nobody owns (world damage only) is open to all
  at once and has no loot.
- The body's state replicates to everyone (`BodyOwner`, `BodyOpenTime` in server world seconds, `bBodyHasLoot`,
  `bBeingCaptured`): the prompt on a client agrees with what the server will answer. The loot's contents never replicate.
- Two things can be done to a body: **Loot** and **Capture**.

## 2. Loot on the body
- The drops are rolled at the faint (logged, F15) and **wait on the body** (`UPTLootSubsystem`). The body is an
  interactable (`Interaction.Loot`, prompt "Loot") only while loot waits on it and only for who may use it.
- **Interact** (E / D-pad Down / the touch prompt) opens **the loot window** (`ui.md` 2.5, since 2026-10-07): the
  server tells that player, and only it, what waits there (`UPTLootSubsystem::OfferLoot`); nothing is given yet.
  - The window (`UPTLootWindowWidget`, a view of the controller's `FPTLootOffer`) lists the lines (one per item kind,
    the money last), each with a mark, and "Take all" / "Take the marked ones" / "Close".
  - `Net.Action.TakeLoot` (`ServerTakeLoot(Body, ItemIds, bMoney, bAll)`): whole lines are taken or left
    (`PTLoot::Split`). The request names item ids, not positions, so a list that went stale (someone else took a line
    after the owner's time) can't take the wrong thing: an id that is gone is skipped.
  - Items go to the bag (or the mail if they don't fit), money to the wallet, and only the looter is told
    ("Loot: ..."). What is left keeps waiting on the body; the server sends the new list (an empty one closes the
    window). What nobody takes goes with the body.
  - Input (no new input action, `controles.md`): mouse and touch click or tap a line to mark it and use the buttons;
    **Interact again** takes the marked lines, or everything when none is marked (so two presses loot it all, on every
    device); on the gamepad the right stick up / down picks the line and left / right marks it. The window closes by
    itself when the body is gone, emptied or out of reach.
  - `bLootWindow=False` in `[/Script/PTGameplay.PTItemSettings]` brings back "Interact takes everything at once".
    Taking everything with no window (**auto-loot**) is a VIP entitlement (F16): not built, off.
- Fallback: `bLootOnBody=False` in `[/Script/PTGameplay.PTItemSettings]` gives everything straight to the owner of the
  defeat, as before 2026-10-06.
- Not yet: the window's final look (it is a list built in code), auto-loot (F16), the golden glow on the owner's body,
  party sharing (M8).

## 3. Capture
- **A ball is thrown at a fainted body, never at a standing creature** (the book, ch. 11.1).
- **Input** (`IA_ThrowBall`: **Q**, **Left Trigger**, the touch **"Ball"** button): the ball goes to the focused body
  (ADR-008), else to the nearest body in `CaptureRange` (1200 cm) the player may use. The ball used is the first ball
  of the bag and its backpacks, in the order the bag shows them.
- **The action:** `Net.Action.Capture` (`APTPlayerController::ServerCapture(Body, BallInstanceId)`), rate limited, checked
  by `UPTCaptureSubsystem::TryCapture`:

| Check | If it fails |
|---|---|
| `CaptureCooldown` (1 s) since this player's last throw | "Not yet." |
| The body still exists | "No fainted creature in reach." |
| It is a wild creature that fainted; the item is a ball with the player (bag or backpack) | **Invalid** (rejected: an honest client never asks) |
| The ball thrown is of the kind the player chose (`IA_CycleBall`; `PTCapture::PickBallKind`: the chosen kind while one is left, else the first owned) | (the client's choice; the server gets the ball's instance) |
| No other capture is running on this body | "A ball is already on it." (seen only in a true race: a client that already sees the first ball on the body finds no body to throw at and says "No fainted creature in reach." by itself; battery step 4.12) |
| The player owns the defeat, or the owner's time has passed | "Someone else defeated it: wait a moment." |
| Within `CaptureRange` (+ the server tolerance) | "Too far for the ball." |
| The team or the creature depot has room | "No room..." (nothing is thrown) |

- Every honest "no" consumes nothing. When everything passes **the ball is consumed and the server decides at once**.
- **The chance** (`PTCapture::Chance`, pure):
  `clamp(species catch rate x ball multiplier x shiny multiplier x trainer bonus x health x status, 0.01, 0.95)`.
  - species catch rate: `species.csv` column `catch_rate` (Criatura 004 0.45, Criatura 005 0.25, Criatura 006 0.10);
  - ball multiplier: `items.csv` column `ball_multiplier` (Capture Orb 1, Great Orb 1.5, Ultra Orb 2);
  - shiny 0.25, trainer bonus 1 (`UPTCreatureSettings`);
  - health and status: **neutral (1) today**. The book's formula doesn't have them, and a fainted body always has 0 HP;
    they exist as data (`CaptureLowHealthMultiplier`, `CaptureStatusMultiplier`) for whoever wants them on.
- One roll through `UPTRandomSubsystem` (reason `Capture.Chance`, logged with the odds and the number drawn).
- **The sequence** is only for the eye (`GameplayCue.Capture.Throw` on the trainer, drawn by `APTBallFx`): the ball flies
  in an arc, the body's glow shrinks into it and the body is hidden, the ball shakes (3 times for a capture, 1 or 2
  before it breaks), then closes or breaks. The server ends the capture when the sequence's time has passed.
- **Success:** a new `FPTCreatureInstance` (`PTCapture::MakeRecord`): a new InstanceId, the **potential of each of the
  6 stats rolled** (reason `Capture.Potential`, weights Regular 60 / Good 28 / Great 10 / Perfect 2, logged), the
  species' starting moves, full bars, Origin Capture, the ball's item id, the time, binding Free; shiny stays shiny.
  It joins the team; **the seventh goes to the creature depot** and the player is told. The body is removed and the
  `Captured` event is published (`UPTGameplayEventSubsystem`).
- **Failure:** the ball broke. The body stays for as long as it lasts and can be tried again.
- A body's removal waits for a capture that is running on it.

## 4. The creature depot (minimum)
- `APTPlayerState::GetCreatureDepot()`: the same record list as the team (`UPTCreatureTeamComponent`, owner only) with
  another size (`CreatureDepotSize` 120). Today it only receives the seventh creature caught. Storing and withdrawing
  at a depot point come with the depot's own stage.

## 5. Debug
- `PTForceCapture <0|1|2>` (staff): your throws roll as usual, always succeed, or always fail. The roll still happens
  and is logged; the log says the result was forced.
- `PT.Capture.ForceResult` (server console variable, non-Shipping): the same for everyone.
- `PTGiveItem 10|11|12 <n>`: balls.

## 6. Not yet
- Bestiário (seen / caught) and the potential shown as stars: the variants and Bestiário stage.
- Themed balls with a condition (x3), the Premier Ball, Niagara for the ball.
- Persistence (M5): the record is saved at once when the backend exists.

Guards: `PT.Gameplay.Capture.Chance`, `.Check`, `.Record`, `.Data`; battery steps 4.1 (loot on the body) and 4.4.

## 7. Species that can't be caught (2026-10-06)
- `UPTSpeciesData::CanBeCaught()`: `capturable` 1, `boss_only` 0 and a `catch_rate` above 0. Otherwise the request is
  an honest "... can't be caught." and no ball is thrown (`EPTCaptureResult::NotCapturable`).

## 8. One chance (decided 2026-10-16, ADR-027; built 2026-10-18)
- A fainted wild body offers **loot or capture**. Throwing the ball means giving up the loot: the drops are dropped when
  the ball is thrown, win or lose.
- **Success:** the creature joins the team (or the depot). **Failure:** the creature is lost; the body is removed. No
  second ball on the same body.
- The roll, its odds and the log stay as in §3. **No warning before the throw** (the user, 2026-10-16): one press
  throws the ball; the prompt on the body may name both options, nothing more.
- Replaces: "Failure: the ball broke. The body stays ... and can be tried again" (§3) and the `bLootOnBody` path that lets
  both happen. To change in code: `UPTCaptureSubsystem::TryCapture` (drop the loot, remove the body on failure),
  `UPTLootSubsystem`, the loot and capture prompts, battery step 4.4 and `PT.Gameplay.Capture.*`.

## 9. The aim (2026-10-18, ADR-028)
- **Mouse:** the ball key (`IA_ThrowBall`, Q) does not throw: it takes up the aim. The cursor is the ball everywhere
  and the HUD's ball slot reads "Click a fainted creature". A click on a fainted body within `CaptureRange` throws at
  it (`Net.Action.Capture`, the same request as before); on one too far the player is told; a click anywhere else, or
  the key again, puts the ball away and does nothing else.
- **Gamepad and touch:** as before, the ball goes to the focused body (there is no cursor).
- `UPTCreatureSettings::bBallAimWithMouse` turns it off (the battery's bots).
- Pure rules: `APTPlayerController::ShouldAimBall`, `ResolveAimClick` (`PT.Gameplay.SpawnTable.LeaderRoll`).
- **Decided (the user, 2026-10-19):** looting a body first and capturing it afterwards stays allowed. "Loot or capture"
  means only that the ball gives up what still waits on the body.
