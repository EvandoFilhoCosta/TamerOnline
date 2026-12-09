# First NPC trainer roster proposal

> **Proposal only. Nothing in this document has been applied.** This is a candidate first roster for owner review; it does not replace the configured `Rival` or development-only `Test` entries unless explicitly approved.

## 1. Rules used

- The roster is deliberately dense at the start: eight of the twenty trainers are below level 15. The village, route, lake, and forest are the real places in the first map; every later location remains `future area` until another map exists.
- Teams use only IDs present in `Tools/unreal/data/species.csv`. A species is not assigned below its current `min_trainer_level`; repeated species are intentional where the small catalog supports a trainer theme.
- `RewardXp(L) = round_to_nearest_10(0.30 x XpToNext(L))`, with `XpToNext(L)` linearly interpolated between the current `trainer_xp.csv` columns. For example, at level 12: `XpToNext = 900 + (12 - 10) / (25 - 10) x (4,000 - 900) = 1,313.33`, so `RewardXp = 390`.
- Five trainers (one in four) give an existing item. Item rewards are one-time with the trainer win and are intentionally modest because XP is the primary reward.
- Names and dialogue are provisional. The settings lines and String Table lines below are ready to paste only after the roster is approved.

## 2. Proposed roster

| Id | Display name (EN / pt-BR) | Kind | Place | Lv. | Team, in order | Reward | Before fight (EN / pt-BR) | After fight (EN / pt-BR) |
|---|---|---|---|---:|---|---|---|---|
| VillageHelperLia | Lia / Lia | village helper | village | 1 | 13 Criatura 013 | 30 XP | “One quick match before you leave?” / “Uma luta rápida antes de você partir?” | “That was a good first step.” / “Esse foi um bom primeiro passo.” |
| RouteScoutBen | Ben / Ben | route scout | route | 2 | 16 Criatura 016 | 60 XP; Potion (1) x1 | “I scout this road every morning.” / “Eu exploro esta rota toda manhã.” | “You read the road better than I did.” / “Você leu a rota melhor do que eu.” |
| BugCatcherMilo | Milo / Milo | bug catcher | route | 3 | 13 Criatura 013, 13 Criatura 013 | 80 XP | “My Criatura 013 never miss a trail.” / “Meus Criatura 013 nunca perdem uma trilha.” | “We need to practice our turns.” / “Precisamos treinar nossos turnos.” |
| PicnickerJune | June / June | picnicker | route | 4 | 69 Criatura 069, 16 Criatura 016 | 110 XP | “Lunch can wait for one battle.” / “O almoço pode esperar por uma luta.” | “Now I really earned that break.” / “Agora eu mereci mesmo essa pausa.” |
| YoungsterTheo | Theo / Theo | youngster | route | 6 | 4 Criatura 004, 16 Criatura 016 | 160 XP | “I made it this far without turning back!” / “Cheguei até aqui sem voltar para trás!” | “Next time I will make it farther.” / “Da próxima vez vou chegar mais longe.” |
| FisherNina | Nina / Nina | fisher | lake | 8 | 129 Criatura 129, 129 Criatura 129, 7 Criatura 007 | 220 XP; capture-orb (10) x2 | “Patience wins battles and catches.” / “Paciência vence lutas e faz capturas.” | “You knew exactly when to strike.” / “Você soube exatamente quando atacar.” |
| ForestKeeperIris | Iris / Íris | forest keeper | forest | 10 | 14 Criatura 014, 15 Criatura 015 | 270 XP | “The forest tests anyone who enters.” / “A floresta testa todos que entram.” | “The forest accepts your strength.” / “A floresta reconhece sua força.” |
| ElectricianPax | Pax / Pax | electrician | village | 12 | 25 Criatura 025, 81 Criatura 081 | 390 XP | “Let us see whether your timing has a spark.” / “Vamos ver se o seu ritmo tem faísca.” | “Clean circuit, clean victory.” / “Circuito limpo, vitória limpa.” |
| HikerBran | Bran / Bran | hiker | forest | 15 | 74 Criatura 074, 74 Criatura 074, 56 Criatura 056 | 580 XP; GreatOrb (11) x1 | “A steep trail makes a sturdy trainer.” / “Uma trilha íngreme fortalece o treinador.” | “You climbed straight through my defense.” / “Você atravessou direto a minha defesa.” |
| BirdKeeperAva | Ava / Ava | bird keeper | future area | 18 | 17 Criatura 017, 16 Criatura 016, 16 Criatura 016 | 770 XP | “Keep your eyes on the whole flock.” / “Fique de olho no bando inteiro.” | “You never lost sight of the leader.” / “Você nunca perdeu o líder de vista.” |
| GardenerSol | Sol / Sol | gardener | future area | 22 | 70 Criatura 070, 2 Criatura 002, 69 Criatura 069 | 1,010 XP | “Strong roots make bold challengers.” / “Raízes fortes formam desafiantes corajosos.” | “Your team weathered every vine.” / “Sua equipe resistiu a cada cipó.” |
| MediumSelene | Selene / Selene | medium | future area | 28 | 92 Criatura 092, 63 Criatura 063, 35 Criatura 035 | 1,490 XP | “I sensed your arrival before I saw you.” / “Senti sua chegada antes de ver você.” | “The outcome is quiet now.” / “O desfecho está em silêncio agora.” |
| RangerRowan | Rowan / Rowan | ranger | future area | 35 | 71 Criatura 071, 26 Criatura 026, 15 Criatura 015 | 2,160 XP | “Every habitat demands a different answer.” / “Cada habitat exige uma resposta diferente.” | “You adapted without hesitation.” / “Você se adaptou sem hesitar.” |
| AceTrainerKai | Kai / Kai | ace trainer | future area | 45 | 6 Criatura 006, 9 Criatura 009, 3 Criatura 003 | 3,120 XP; SuperPotion (2) x2 | “Three proven partners, one serious test.” / “Três parceiros experientes, um teste sério.” | “You found the opening in every matchup.” / “Você encontrou a brecha em cada confronto.” |
| SailorMarin | Marin / Marin | sailor | future area | 55 | 130 Criatura 130, 9 Criatura 009, 147 Criatura 147 | 4,680 XP | “Hold steady when the tide turns.” / “Mantenha-se firme quando a maré virar.” | “You stayed upright through the storm.” / “Você ficou de pé durante a tempestade.” |
| EngineerVolt | Volt / Volt | engineer | future area | 65 | 26 Criatura 026, 81 Criatura 081, 81 Criatura 081, 6 Criatura 006 | 6,840 XP | “This team runs at full capacity.” / “Esta equipe opera com capacidade total.” | “Your system handled the overload.” / “Seu sistema suportou a sobrecarga.” |
| CollectorEden | Eden / Eden | collector | future area | 75 | 133 Criatura 133, 124 Criatura 124, 111 Criatura 111, 95 Criatura 095 | 9,000 XP; UltraOrb (12) x1 | “Rarity means nothing without discipline.” / “Raridade não vale nada sem disciplina.” | “Your discipline was the rarest thing here.” / “Sua disciplina foi a coisa mais rara aqui.” |
| DragonTamerRhea | Rhea / Rhea | dragon tamer | future area | 85 | 147 Criatura 147, 147 Criatura 147, 147 Criatura 147, 130 Criatura 130, 6 Criatura 006 | 12,750 XP | “Power begins long before its final form.” / “O poder começa muito antes da forma final.” | “You respected their potential and prevailed.” / “Você respeitou o potencial deles e venceu.” |
| ChampionOrion | Orion / Orion | champion | future area | 95 | 3 Criatura 003, 6 Criatura 006, 9 Criatura 009, 26 Criatura 026, 130 Criatura 130, 95 Criatura 095 | 16,500 XP | “Show me the team that carried you here.” / “Mostre a equipe que trouxe você até aqui.” | “That team belongs among champions.” / “Essa equipe merece estar entre campeões.” |
| GrandmasterNova | Nova / Nova | grandmaster | future area | 100 | 6 Criatura 006, 3 Criatura 003, 9 Criatura 009, 130 Criatura 130, 124 Criatura 124, 147 Criatura 147 | 18,290 XP | “No title is at stake; only mastery.” / “Nenhum título está em jogo; apenas maestria.” | “Mastery is a path, and yours continues.” / “Maestria é um caminho, e o seu continua.” |

## 3. Proposed settings lines

```ini
+Trainers=(Id="VillageHelperLia",NameKey="Name.Trainer_VillageHelperLia",Level=1,Team=(13),bLeadsWithRivalCreature=False,RewardXp=30,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="RouteScoutBen",NameKey="Name.Trainer_RouteScoutBen",Level=2,Team=(16),bLeadsWithRivalCreature=False,RewardXp=60,RewardItemId=1,RewardItemCount=1)
+Trainers=(Id="BugCatcherMilo",NameKey="Name.Trainer_BugCatcherMilo",Level=3,Team=(13,13),bLeadsWithRivalCreature=False,RewardXp=80,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="PicnickerJune",NameKey="Name.Trainer_PicnickerJune",Level=4,Team=(69,16),bLeadsWithRivalCreature=False,RewardXp=110,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="YoungsterTheo",NameKey="Name.Trainer_YoungsterTheo",Level=6,Team=(4,16),bLeadsWithRivalCreature=False,RewardXp=160,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="FisherNina",NameKey="Name.Trainer_FisherNina",Level=8,Team=(129,129,7),bLeadsWithRivalCreature=False,RewardXp=220,RewardItemId=10,RewardItemCount=2)
+Trainers=(Id="ForestKeeperIris",NameKey="Name.Trainer_ForestKeeperIris",Level=10,Team=(14,15),bLeadsWithRivalCreature=False,RewardXp=270,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="ElectricianPax",NameKey="Name.Trainer_ElectricianPax",Level=12,Team=(25,81),bLeadsWithRivalCreature=False,RewardXp=390,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="HikerBran",NameKey="Name.Trainer_HikerBran",Level=15,Team=(74,74,56),bLeadsWithRivalCreature=False,RewardXp=580,RewardItemId=11,RewardItemCount=1)
+Trainers=(Id="BirdKeeperAva",NameKey="Name.Trainer_BirdKeeperAva",Level=18,Team=(17,16,16),bLeadsWithRivalCreature=False,RewardXp=770,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="GardenerSol",NameKey="Name.Trainer_GardenerSol",Level=22,Team=(70,2,69),bLeadsWithRivalCreature=False,RewardXp=1010,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="MediumSelene",NameKey="Name.Trainer_MediumSelene",Level=28,Team=(92,63,35),bLeadsWithRivalCreature=False,RewardXp=1490,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="RangerRowan",NameKey="Name.Trainer_RangerRowan",Level=35,Team=(71,26,15),bLeadsWithRivalCreature=False,RewardXp=2160,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="AceTrainerKai",NameKey="Name.Trainer_AceTrainerKai",Level=45,Team=(6,9,3),bLeadsWithRivalCreature=False,RewardXp=3120,RewardItemId=2,RewardItemCount=2)
+Trainers=(Id="SailorMarin",NameKey="Name.Trainer_SailorMarin",Level=55,Team=(130,9,147),bLeadsWithRivalCreature=False,RewardXp=4680,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="EngineerVolt",NameKey="Name.Trainer_EngineerVolt",Level=65,Team=(26,81,81,6),bLeadsWithRivalCreature=False,RewardXp=6840,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="CollectorEden",NameKey="Name.Trainer_CollectorEden",Level=75,Team=(133,124,111,95),bLeadsWithRivalCreature=False,RewardXp=9000,RewardItemId=12,RewardItemCount=1)
+Trainers=(Id="DragonTamerRhea",NameKey="Name.Trainer_DragonTamerRhea",Level=85,Team=(147,147,147,130,6),bLeadsWithRivalCreature=False,RewardXp=12750,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="ChampionOrion",NameKey="Name.Trainer_ChampionOrion",Level=95,Team=(3,6,9,26,130,95),bLeadsWithRivalCreature=False,RewardXp=16500,RewardItemId=0,RewardItemCount=0)
+Trainers=(Id="GrandmasterNova",NameKey="Name.Trainer_GrandmasterNova",Level=100,Team=(6,3,9,130,124,147),bLeadsWithRivalCreature=False,RewardXp=18290,RewardItemId=0,RewardItemCount=0)
```

## 4. PTWorld String Table lines

English source values:

```csv
Name.Trainer_VillageHelperLia,"Lia"
Name.Trainer_RouteScoutBen,"Ben"
Name.Trainer_BugCatcherMilo,"Milo"
Name.Trainer_PicnickerJune,"June"
Name.Trainer_YoungsterTheo,"Theo"
Name.Trainer_FisherNina,"Nina"
Name.Trainer_ForestKeeperIris,"Iris"
Name.Trainer_ElectricianPax,"Pax"
Name.Trainer_HikerBran,"Bran"
Name.Trainer_BirdKeeperAva,"Ava"
Name.Trainer_GardenerSol,"Sol"
Name.Trainer_MediumSelene,"Selene"
Name.Trainer_RangerRowan,"Rowan"
Name.Trainer_AceTrainerKai,"Kai"
Name.Trainer_SailorMarin,"Marin"
Name.Trainer_EngineerVolt,"Volt"
Name.Trainer_CollectorEden,"Eden"
Name.Trainer_DragonTamerRhea,"Rhea"
Name.Trainer_ChampionOrion,"Orion"
Name.Trainer_GrandmasterNova,"Nova"
```

pt-BR localization CSV lines:

```csv
Name.Trainer_VillageHelperLia,"Lia"
Name.Trainer_RouteScoutBen,"Ben"
Name.Trainer_BugCatcherMilo,"Milo"
Name.Trainer_PicnickerJune,"June"
Name.Trainer_YoungsterTheo,"Theo"
Name.Trainer_FisherNina,"Nina"
Name.Trainer_ForestKeeperIris,"Íris"
Name.Trainer_ElectricianPax,"Pax"
Name.Trainer_HikerBran,"Bran"
Name.Trainer_BirdKeeperAva,"Ava"
Name.Trainer_GardenerSol,"Sol"
Name.Trainer_MediumSelene,"Selene"
Name.Trainer_RangerRowan,"Rowan"
Name.Trainer_AceTrainerKai,"Kai"
Name.Trainer_SailorMarin,"Marin"
Name.Trainer_EngineerVolt,"Volt"
Name.Trainer_CollectorEden,"Eden"
Name.Trainer_DragonTamerRhea,"Rhea"
Name.Trainer_ChampionOrion,"Orion"
Name.Trainer_GrandmasterNova,"Nova"
```

## 5. Open questions for the owner

1. **Should these twenty be additive to `Rival`, or should `Rival` occupy one roster slot?** Suggested answer: keep them additive; `Rival` has dynamic starter-counter behavior and a pre-existing name/dialogue identity that does not fit a fixed team row.
2. **Should level 12 Electrician Pax really return to the village?** Suggested answer: yes; the village needs one optional rematch-free challenge that signals how much the player has grown before leaving the first map.
3. **Should first-map trainers stop at level 15?** Suggested answer: yes; keep Hiker Bran as the forest capstone and move level 18 onward to future areas.
4. **Are duplicate species within a team acceptable?** Suggested answer: yes for strongly themed trainers while the species catalog is small; diversify those teams when more species exist.
5. **Should one-time trainer item rewards use shop items rather than materials?** Suggested answer: yes for this first roster; consumables and balls have clear immediate value, while materials should remain tied to hunting and selling.
6. **Should the level 100 trainer give an item?** Suggested answer: no; reserve a unique cosmetic, title, or quest reward for that milestone instead of pretending an existing consumable is special enough.
