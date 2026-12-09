# ADR-023: Capture happens on the fainted body, and loot waits on it

- **Status:** accepted (implemented 2026-10-06; **accepted by the user on 2026-10-07** as built: the ball goes to the body; if it fails, the ball breaks and the body stays)
- **Milestone:** M4

## Context
The user's order for the capture block described a ball thrown at a weakened creature that, on a failure, "breaks free
and turns hostile", and also said: read the capture chapter first and follow the book. Vol. 2 ch. 11 is explicit:
capture only happens on a **fainted body**, and a failed ball simply breaks while the body stays. Ch. 10 puts loot on
the same body, with an owner and an owner's time. The two descriptions can't both be built.

## Decision
- Follow the book: a ball can only be thrown at a fainted wild body; a failure consumes the ball and leaves the body.
  Nothing "breaks free".
- The faint leaves the creature's own actor as the body (60 s). The owner of the defeat (F10) has it to itself for
  25 s, for loot and for capture; then it is open to everyone.
- Loot is rolled at the faint and waits on the body for the Loot interaction (take all). Direct loot to the owner
  stays as a setting (`bLootOnBody=False`).
- The server decides the capture at once (one logged roll); the sequence the clients see is a cue.
- The chance is the book's product. Health and status modifiers exist as data but are neutral, because a fainted body
  has no HP left to compare.
- The creature depot starts as a second instance of the team's record list.

## Consequences
- No "weaken but don't kill" tension: the fight is always fought to the end, then the ball decides.
- The body's state (owner, open time, has loot, being captured) replicates to everyone; contents never do.
- Battery step 4.1 now loots the body; a new step 4.4 captures. The battery's server shortens the body's life to 20 s.
- If the user prefers the weakened-creature variant, the checks live in one place (`PTCapture::Check` and
  `UPTCaptureSubsystem::TryCapture`) and the health modifier is already in the formula.
