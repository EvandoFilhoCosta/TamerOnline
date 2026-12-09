# Economy proposal: item-funded hunting

> **Decision document only. Nothing in this file has been applied.** It proposes data changes for the owner to
> approve. Creatures would drop items only; money would come from selling those items, quests, and trainers.

## 1. Basis and calculation rules

The current data comes from `items.csv`, `drops.csv`, `trainer_xp.csv`, and the three relevant settings sections in
`DefaultGame.ini`. The servidor de referência workbook, as summarized in `balanceamento-referencia.md`, is the ruler rather
than a template: this proposal remains deliberately less generous through lower drop availability, expensive balls,
and one-time quest/trainer rewards. The current game has no direct conversion scale to the reference server's
displayed dollars, so no missing exchange rate is assumed.

All economy tables were generated from the CSV rows with these formulas:

- Money from a row: `E[money] = chance × (min + max) / 2`.
- Sale value from an item row: `E[sale] = chance × (min + max) / 2 × item.value × SellFactor`.
- `SellFactor = 0.5`. The shop actually pays `floor(total order value × 0.5)`; the tables show the long-run value when
  items are sold in batches, before the loss of at most 0.5 per sale order.
- Current hourly income: `60 kills/hour × (E[money] + ΣE[sale])`.
- Proposed hourly income: `60 kills/hour × ΣE[sale]`, using the proposed shop values in section 3.
- Only `ALWAYS` rows count. `LEADER` and `MINIBOSS` income cannot be averaged without their encounter frequencies,
  which are not present in the read data.

The design target is **90–110% of today's total normal-kill income for every species**, at an explicit assumption of
**60 kills per hour**. This preserves the earning rate while forcing the player to visit an NPC shop. Rare stones
remain valuable, so species that already drop one have much higher totals than ordinary Route 1 creatures.

## 2. Current income and proposed replacement rows

`Current items/kill` includes every `ALWAYS` item row at today's values. `Current/hour` includes that amount plus the
money row. `Replacement` is the exact item row proposed in place of that species' `item_id=0` row, written as
`item × chance, min-max`. `Proposed` includes existing item rows at proposed shop values plus that replacement.

| Species | Current money/kill | Current items/kill | Current/hour | Replacement | Proposed/kill | Proposed/hour | Versus current |
|---|---:|---:|---:|---|---:|---:|---:|
| Criatura 004 | 8.50 | 7.56 | 963.75 | FlameScale (50) × 1.00, 1-1 | 16.31 | 978.75 | 101.6% |
| Criatura 005 | 16.00 | 60.50 | 4,590.00 | FlameScale (50) × 1.00, 2-2 | 77.00 | 4,620.00 | 100.7% |
| Criatura 006 | 35.00 | 124.38 | 9,562.50 | FlameScale (50) × 1.00, 4-5 | 161.13 | 9,667.50 | 101.1% |
| Criatura 001 | 8.50 | 7.56 | 963.75 | LeafFiber (51) × 1.00, 1-1 | 16.31 | 978.75 | 101.6% |
| Criatura 002 | 16.00 | 57.56 | 4,413.75 | LeafFiber (51) × 1.00, 2-2 | 73.81 | 4,428.75 | 100.3% |
| Criatura 003 | 35.00 | 65.06 | 6,003.75 | LeafFiber (51) × 1.00, 4-5 | 101.31 | 6,078.75 | 101.2% |
| Criatura 007 | 8.50 | 7.56 | 963.75 | AquaShell (52) × 1.00, 1-1 | 16.31 | 978.75 | 101.6% |
| Criatura 008 | 16.00 | 57.56 | 4,413.75 | AquaShell (52) × 1.00, 2-2 | 73.81 | 4,428.75 | 100.3% |
| Criatura 009 | 35.00 | 65.06 | 6,003.75 | AquaShell (52) × 1.00, 4-5 | 101.31 | 6,078.75 | 101.2% |
| Criatura 013 | 5.50 | 2.50 | 480.00 | **NEW BugThread (1000)** × 0.70, 1-1 | 7.95 | 477.00 | 99.4% |
| Criatura 016 | 6.00 | 6.55 | 753.00 | SoftFeather (53) × 1.00, 1-1 | 13.80 | 828.00 | 110.0% |
| Criatura 017 | 15.00 | 6.55 | 1,293.00 | SoftFeather (53) × 1.00, 2-3 | 22.80 | 1,368.00 | 105.8% |
| Criatura 025 | 13.00 | 10.94 | 1,436.25 | StaticFur (54) × 1.00, 1-1 | 24.69 | 1,481.25 | 103.1% |
| Criatura 069 | 7.00 | 7.56 | 873.75 | LeafFiber (51) × 0.80, 1-1 | 14.81 | 888.75 | 101.7% |
| Criatura 129 | 5.50 | 7.56 | 783.75 | AquaShell (52) × 0.60, 1-1 | 13.31 | 798.75 | 101.9% |
| Criatura 014 | 8.50 | 6.44 | 896.25 | LeafFiber (51) × 1.00, 1-1 | 15.19 | 911.25 | 101.7% |
| Criatura 015 | 18.00 | 7.56 | 1,533.75 | LeafFiber (51) × 0.80, 2-4 | 26.81 | 1,608.75 | 104.9% |
| Criatura 018 | 21.50 | 7.00 | 1,710.00 | SoftFeather (53) × 1.00, 3-4 | 29.25 | 1,755.00 | 102.6% |
| Criatura 026 | 22.50 | 11.88 | 2,062.50 | StaticFur (54) × 0.90, 1-3 | 35.63 | 2,137.50 | 103.6% |
| Criatura 070 | 15.00 | 7.56 | 1,353.75 | LeafFiber (51) × 1.00, 2-2 | 23.81 | 1,428.75 | 105.5% |
| Criatura 071 | 27.50 | 20.31 | 2,868.75 | LeafFiber (51) × 1.00, 3-4 | 49.06 | 2,943.75 | 102.6% |
| Criatura 130 | 35.00 | 20.31 | 3,318.75 | AquaShell (52) × 1.00, 4-5 | 56.56 | 3,393.75 | 102.3% |
| Criatura 035 | 13.00 | 2.50 | 930.00 | **NEW FairyDust (1001)** × 1.00, 1-1 | 16.75 | 1,005.00 | 108.1% |
| Criatura 056 | 13.00 | 2.50 | 930.00 | **NEW ToughFur (1002)** × 1.00, 1-1 | 16.75 | 1,005.00 | 108.1% |
| Criatura 063 | 13.00 | 2.50 | 930.00 | **NEW PsiShard (1003)** × 1.00, 1-1 | 16.75 | 1,005.00 | 108.1% |
| Criatura 074 | 13.00 | 2.50 | 930.00 | **NEW RockFragment (1004)** × 1.00, 1-1 | 16.75 | 1,005.00 | 108.1% |
| Criatura 081 | 16.00 | 9.06 | 1,503.75 | StaticFur (54) × 0.80, 1-2 | 25.31 | 1,518.75 | 101.0% |
| Criatura 092 | 16.00 | 2.50 | 1,110.00 | **NEW Ectoplasm (1005)** × 1.00, 1-1 | 19.75 | 1,185.00 | 106.8% |
| Criatura 095 | 22.50 | 2.50 | 1,500.00 | **NEW StonePlate (1006)** × 1.00, 1-1 | 26.75 | 1,605.00 | 107.0% |
| Criatura 109 | 16.00 | 2.50 | 1,110.00 | **NEW ToxicResidue (1007)** × 1.00, 1-1 | 19.75 | 1,185.00 | 106.8% |
| Criatura 111 | 26.50 | 10.00 | 2,190.00 | **NEW HornFragment (1008)** × 1.00, 1-1 | 39.50 | 2,370.00 | 108.2% |
| Criatura 124 | 29.00 | 10.00 | 2,340.00 | **NEW FrostHair (1009)** × 1.00, 1-1 | 41.50 | 2,490.00 | 106.4% |
| Criatura 133 | 16.00 | 2.50 | 1,110.00 | **NEW SoftFur (1010)** × 1.00, 1-1 | 19.75 | 1,185.00 | 106.8% |
| Criatura 147 | 30.00 | 10.00 | 2,400.00 | **NEW DragonScale (1011)** × 1.00, 1-1 | 42.50 | 2,550.00 | 106.3% |

The proposed new IDs reserve **1000–1011**; the current item catalog does not use that range. Their proposed values
come from `value = 2 × desired unit sale price` so that selling one never loses value to rounding:

| IDs | New items in order | Proposed values |
|---|---|---|
| 1000-1004 | BugThread, FairyDust, ToughFur, PsiShard, RockFragment | 12, 26, 26, 26, 26 |
| 1005-1008 | Ectoplasm, StonePlate, ToxicResidue, HornFragment | 32, 46, 32, 54 |
| 1009-1011 | FrostHair, SoftFur, DragonScale | 58, 32, 60 |

## 3. Items sold by today's shop

`Mart_Starter` is the only configured shop and sells exactly the six rows below. Proposed prices are deliberately
still above the reference's 5/20/120 ball ladder while fixing the current early-game bottleneck. No unlisted item
value changes in this proposal. Route 1 is Criatura 016 plus Criatura 013; its proposed equal-mix income is
`(13.80 + 7.95) / 2 = 10.875` per kill. Therefore `kills to pay = proposed price / 10.875`.

| Item (ID) | Current price | Proposed price | Equal-mix Route 1 kills to pay |
|---|---:|---:|---:|
| Potion (1) | 50 | 75 | 6.90 |
| SuperPotion (2) | 200 | 250 | 22.99 |
| Ether (3) | 80 | 100 | 9.20 |
| capture-orb (10) | 100 | 50 | 4.60 |
| GreatOrb (11) | 300 | 150 | 13.79 |
| UltraOrb (12) | 800 | 400 | 36.78 |

At 60 equal-mix Route 1 kills/hour, hunting yields `60 × 10.875 = 652.50` money/hour after selling. This buys 13.05
capture-orbs or 1.63 UltraOrbs per hour before quest rewards. Potion prices rise because their healing is reliable;
ball prices fall because capture is the main consumption loop.

## 4. Quest rewards

The exact completion level is not stored and cannot be known: quests have no level gate, and hunting/order varies.
The ranges below are therefore expected play-order bands, not invented exact levels. XP and item rewards stay as they
are because the separate XP proposal is not approved. To preserve ball purchasing power after halving ball prices,
the computed money rule is `proposed money = current money × (50 / 100)`. Zero stays zero.

Reward notation is **XP / money / item**; `—` means no item.

| Quest | Expected trainer level | Current reward | Proposed reward |
|---|---:|---|---|
| MeetProfessor | 1 | 30 / 0 / — | 30 / 0 / — |
| FirstPartner | 1 | 60 / 0 / capture-orb ×5 | 60 / 0 / capture-orb ×5 |
| LeaveTown | 1-2 | 60 / 0 / Potion ×3 | 60 / 0 / Potion ×3 |
| RouteCleanup | 2-4 | 150 / 300 / — | 150 / 150 / — |
| MomsPotion | 1-4 | 80 / 200 / — | 80 / 100 / — |
| FirstCatch | 1-4 | 100 / 0 / capture-orb ×3 | 100 / 0 / capture-orb ×3 |
| AchFirstSteps | 1 | 20 / 0 / — | 20 / 0 / — |
| AchDefeat10 | about 3-5 | 0 / 200 / — | 0 / 100 / — |
| AchDefeat50 | about 5-10 | 0 / 800 / — | 0 / 400 / — |
| AchDefeat200 | 10+; exact level missing | 0 / 2,500 / — | 0 / 1,250 / — |
| AchCatch1 | 1+; order-dependent | 0 / 0 / capture-orb ×2 | 0 / 0 / capture-orb ×2 |
| AchCatch10 | exact level missing | 0 / 0 / GreatOrb ×5 | 0 / 0 / GreatOrb ×5 |
| AchLevel5 | 5 | 0 / 300 / — | 0 / 150 / — |
| AchLevel10 | 10 | 0 / 1,000 / — | 0 / 500 / — |
| AchShopper | 1+; order-dependent | 20 / 0 / — | 20 / 0 / — |
| AchTalker | about 1-3 | 40 / 0 / — | 40 / 0 / — |

## 5. Trainer rewards

Use one formula for every trainer: `RewardXp(L) = round_to_nearest_10(0.30 × XpToNext(L))`. `XpToNext(L)` is linearly
interpolated between the columns of today's `trainer_xp.csv`, exactly as the level curve is used elsewhere. This pays
30% of one level once per character and remains correct if the CSV is later revised.

A Route 1 XP kill is the equal mix of Criatura 013 and Criatura 016:
`((700 × 0.05) + (760 × 0.05)) / 2 = 36.5 XP`. Thus `route kills worth = RewardXp / 36.5`.

| Trainer level | Interpolated XP to next | Proposed RewardXp | Route kills worth |
|---:|---:|---:|---:|
| 1 | 100.00 | 30 | 0.8 |
| 5 | 455.56 | 140 | 3.8 |
| 10 | 900.00 | 270 | 7.4 |
| 15 | 1,933.33 | 580 | 15.9 |
| 20 | 2,966.67 | 890 | 24.4 |
| 25 | 4,000.00 | 1,200 | 32.9 |
| 30 | 5,600.00 | 1,680 | 46.0 |
| 35 | 7,200.00 | 2,160 | 59.2 |
| 40 | 8,800.00 | 2,640 | 72.3 |
| 45 | 10,400.00 | 3,120 | 85.5 |
| 50 | 12,000.00 | 3,600 | 98.6 |
| 55 | 15,600.00 | 4,680 | 128.2 |
| 60 | 19,200.00 | 5,760 | 157.8 |
| 65 | 22,800.00 | 6,840 | 187.4 |
| 70 | 26,400.00 | 7,920 | 217.0 |
| 75 | 30,000.00 | 9,000 | 246.6 |
| 80 | 36,250.00 | 10,880 | 298.1 |
| 85 | 42,500.00 | 12,750 | 349.3 |
| 90 | 48,750.00 | 14,630 | 400.8 |
| 95 | 55,000.00 | 16,500 | 452.1 |
| 100 | 60,980.39 | 18,290 | 501.1 |

For configured trainers, the formula changes **Rival** (level 3) from 120 to **80 XP** and adds **capture-orb ×3** as
the memorable first-trainer item. **Test** (level 1) changes from 40 to **30 XP** and should give no item because it
is a development fixture. No other trainer IDs exist in the read settings. Future milestone trainers at levels 25,
50, 75, and 100 should give one thematic material or utility item, never extra money; the exact trainers and teams
are missing, so this proposal does not invent them.

## 6. Open questions for the owner

1. **Approve the 90–110% income band and 60 kills/hour assumption?** Suggested answer: yes for the first playable
   test, then replace 60 with measured Route 1 telemetry.
2. **Approve twelve new materials in reserved IDs 1000–1011?** Suggested answer: yes; reusing unrelated elemental
   materials for ghosts, rocks, and dragons would make the loot catalog harder to understand.
3. **Should Criatura 016's exact 110.0% result be reduced?** Suggested answer: no; Route 1 averages only 105.8% across
   Criatura 016 and Criatura 013, and shop travel adds friction.
4. **Should quest money be halved with ball prices?** Suggested answer: yes; it preserves ball purchasing power while
   making potion use a little harder, matching the chosen direction.
5. **Should Rival give capture-orb ×3 and Test give nothing?** Suggested answer: yes; reward only the real encounter.
6. **Should evolution stones be added to the current Mart or repriced now?** Suggested answer: no; their shop
   availability is missing and should be decided with evolution pacing, not silently introduced by this proposal.
