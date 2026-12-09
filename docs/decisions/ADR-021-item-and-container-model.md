# ADR-021: One item and container model (location on the item, one array, pure rules)

- **Status:** Accepted
- **Date:** 2026-10-03
- **Milestone / chapter:** M3, Vol. 3 ch. 7–8; foundations F2, F3, F4

## Context
- F3: every item is in exactly one place (bag, backpack, depot, mail, later stall, guild chest, house, trade escrow),
  and moving it is always the same server-validated operation. That is where duplication bugs are born or prevented.
- The bag holds backpacks of 7 or 20 slots, one level only. Unique items have an id, like creatures.
- Persistence comes in M5; the model must be ready for it without pretending to persist now.

## Decision
- **The location is a field of the item** (`FPTItemInstance::Location`: kind, parent id, slot), and all of a
  character's items are **one replicated array** on `UPTInventoryComponent` (PlayerState, fast array, owner only).
  There are no per-container arrays, so an item can't be listed in two containers and a move is one write.
- **A backpack's container id is the backpack item's `InstanceId`.** No separate container registry: the contents
  point at the item. A backpack only works while it lies in the bag, never goes into a backpack (no nesting, no
  cycles), and stays in the bag while it has items.
- **Every instance has a GUID** (stacks too), stable across moves; a split creates a new one. M5 keys on it.
- **The rules are pure functions** (`PTInventory::*`) over the array plus a definition lookup; an operation happens
  whole or returns an `EPTItemResult` and changes nothing. `CheckInvariants` states what must always hold. The
  component runs them on the server and marks what changed by comparing before and after.
- **Definitions are rows of one catalog asset** generated from `items.csv` (ids stable forever), found by id through
  `UPTItemSubsystem`. The book names a `UPTItemData` asset per item; one asset is enough while definitions hold no hard
  references, and callers only know the subsystem, so it can be split later.
- **Money is not an item** (F2): an `int64` wallet (its own component).

## Consequences
- Finding the items of one container scans the array (a few hundred entries at most per character): fine.
- A move that changes several items (a merge) replicates as item changes plus, when an item disappears, an array
  change; the owner sees it within one update.
- No swap of two different items in one request: the destination slot must be free or a stack of the same item.
- A filled backpack can't be stored in the depot. Provisional: revisit if players ask for it (its contents would have
  to follow it).

## Alternatives considered
- **One array per container:** a move is a remove and an add in two arrays, the classic duplication window.
- **Containers as actors or objects with their own replication:** heavier, and the depot of an offline player has no
  actor. Data with a location works the same for every container kind, including the ones still to come.
- **One data asset per item:** hundreds of tiny assets to load and scan for no benefit yet.
