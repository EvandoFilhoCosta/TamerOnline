# Tamer Online (project TamerOnline) — context for Claude Code

## Naming (read first)
- For the player the game is called **"Tamer Online"** (the open-source name; the project had other working titles
  before it was opened). The Unreal project is called **TamerOnline**.
- In code, config, modules, targets and paths, always use **TamerOnline**: `TamerOnline.uproject`, primary module `TamerOnline`,
  targets `TamerOnline` / `TamerOnlineEditor`, repo root `C:\games\TamerOnline`.
- C++ class prefix: `PT` (e.g. `APTGameMode`, `UPTVirtualJoystick`). Log categories: `LogPT<Module>`.

## The project
Top-down MMORPG with creatures, in the style of Diablo 4 + Tibia. UE 5.8, C++, dedicated server.
PC only (ADR-035, 2026-10-20; a phone port, if ever, cuts effects and vegetation then). Goal: a portfolio-quality Vertical Slice (see `docs/roadmap.md`).
The full plan was a private PDF series (not in this repository); `docs/roadmap.md`, `docs/escopo.md` and `docs/gdd/` summarize it.

## Non-negotiable rules (Vol. 1, ch. 5)
1. **The server is the only truth.** The client asks, the server validates and decides, replicated state updates
   everyone. Every player action is a Server RPC with validation (distance, state, cooldown, ownership)
   and a rate limit. Nothing is built as "single player, fix later".
2. **Players and creatures are `ACharacter`.** Movement only through `CharacterMovementComponent`
   (`AddMovementInput`, custom movement modes for surf/fly/climb). Never `SetActorLocation` for movement.
3. **C++ does, Blueprint configures.** All logic in C++. Blueprints are config shells only (mesh, sound, VFX,
   layout). Widgets: visuals in UMG, behavior in a C++ base class.
4. **Data, not code, and the code doesn't know which franchise inspired it.** Species, moves, items, drops, NPCs,
   quests and dialogue are Data Assets / Data Tables. In C++ everything is generic (`Creature`, `Species`,
   `Move`). **No franchise or species name ever appears in code**, only in data and player-facing text.
   No hard-coded design numbers.
5. **Systems and components, never a god class.** GAS for attributes/abilities; components for inventory,
   party, interaction; subsystems for services (backend, localization, spawn).
6. **Visuals are a shell.** Mesh, material, VFX and sound are swapped by data through soft references
   (`TSoftObjectPtr` / `TSoftClassPtr`) loaded on demand. Skins, outfits, shiny, forms: all data.
7. **Budget before content.** No Nanite, no Lumen, no Virtual Shadow Maps. No asset enters the project
   outside the budget of the PC presets (PC only from 2026-10-20, ADR-035: a phone port would cut effects and
   vegetation later; nothing is kept small for it now). Check `docs/budgets.md` and the art direction `docs/gdd/arte.md` before any content task.
8. **Measure before optimizing, and always measure.** Every milestone ends with an Unreal Insights capture
   and the numbers written down.

Concrete C++ conventions:
- Tick off by default: `PrimaryActorTick.bCanEverTick = false`. Use timers and events.
  Exception: engine classes whose base behaviour runs from tick keep it on. `APlayerController` processes
  Enhanced Input and retries `ClientRestart` in `PlayerTick` (a test guards this); `AGameMode` (not `AGameModeBase`)
  polls match start in `Tick`. Check the engine base class's `Tick`/`TickActor` before turning tick off.
- Replicated arrays: `FFastArraySerializer`. Private data (bag, depot): `COND_OwnerOnly`.
- Player actions are `Server, Reliable` RPCs on `APTPlayerController` (ADR-003, `docs/gdd/rede.md`): a `Net.Action.*` tag
  in `PTNetTags`, a rule in `DefaultGame.ini [/Script/PTCore.PTNetSettings]`, `RpcGuard->CheckRateLimit(Tag)` first,
  `RpcGuard->Reject(Tag, Reason)` for failed checks. Never `WithValidation`. Rate-limited hits never lead to a kick.
- Staff/debug commands: `UFUNCTION(Exec)` on the controller → Server RPC as above → `CheckDebugPermission` (the one
  check, `PTStaff::HasPermission`) → `PTStaff::LogCommand`. Roles are set by the server only (`docs/gdd/rede.md` §6).
- Net update frequency: players 30, creatures 10 (`SetNetUpdateFrequency` in the constructor). Server tick 30 Hz.
- Net relevancy is measured from the viewer's body, not the camera (ADR-010): a replicated, distance-culled actor
  derives from `APTCharacterBase` or overrides `IsNetRelevantFor` with `PTNetRelevancy::GetViewerLocation`.
- GAS (ADR-004): the trainer's ASC is on `APTPlayerState` (Mixed); creatures own theirs (Minimal, Mixed for partners).
  Every project GameplayEffect derives from `UPTGameplayEffect` and picks a `Layer` (F6 order, ADR-005); never set a
  modifier's evaluation channel by hand. Native tags live in `PTGameplayTags.h` (`PTTags::`).
  Attribute sets per body (ADR-011): a trainer has vital, defense and movement only (no MP, no offense); creatures add
  mana and offense. Health, MaxHealth and MoveSpeed replicate to everyone, every other attribute `COND_OwnerOnly`.
- Creature data (ADR-012, `docs/gdd/criaturas.md`): species, moves and archetypes are generated from
  `Tools/unreal/data/*.csv` by `m2s2_creature_data.py` (edit the CSV, never the asset); names live in
  `Content/Localization/StringTables/PTCreatures.csv`. Ids are stable forever (species = dex number). Code finds data
  by id through `UPTCreatureDataSubsystem` and loads it asynchronously (no `LoadSynchronous` on gameplay paths). A creature
  that belongs to someone is an `FPTCreatureInstance` record (F5); the actor is only its manifestation.
- Combat (ADR-006, `docs/gdd/combate.md`): damage only through `UPTGE_Damage` specs; who-can-hurt-whom only through
  `UPTHostility` (`CanDamage`; target choice through `CanTarget`: a trainer with a creature out is never a target or
  hit); state queries only through `UPTCombatLibrary` (`IsInCombat`, `IsDead`); attack consequences only in
  `PTCombat::ResolveAttack`; systems react to `UPTGameplayEventSubsystem` events instead of being called directly.
  Only specs tagged `Damage.Attack` (creature moves) roll accuracy vs evasion; environmental damage (traps, ticks,
  debug) always hits and is built with `PTCombat::MakeWorldDamageSpec`.
  Combat numbers live in `UPTCombatSettings`.
- Trainer role (`combate.md` §7–8, `emotes.md`): **the trainer never attacks, only creatures do.** Skills 1–6 command
  the active creature's moves. A trainer is targetable only with no active creature out. Emotes play in place and serve
  trainers and creatures alike.
- Appearance (ADR-007, `docs/gdd/aparencia.md`): only small ids from `DA_PT_AppearanceCatalog` replicate (never
  names or paths; id 0 = none; ids never reused). Every change goes through `APTPlayerState::TryApplyAppearance`
  (validation, then ownership for Player requests). Dye colors are Custom Primitive Data on shared `M_PT_Outfit`
  instances, never dynamic material instances. Dye masks: RGBA = Head/Body/Legs/Feet, saved as TGA (never PNG).
- Body parts (2026-10-12, ADR-007, `docs/pipeline/corpo-base.md`): head, hair, eyes, brows and underwear are rows of
  `Tools/unreal/data/body_parts.csv` (`m9_body_parts.py` → `DA_PT_BodyParts`; ids stable forever, 0 = the body's own),
  checked by `PTBodyParts::Validate` inside `TryApplyAppearance`. Custom Primitive Data: 0–15 dye, 16–19 skin, 20–22
  hair or part tint (`TintIndex`), 24–26 eyes (`EyeTintIndex`). A body switch goes through `PTAppearance::WithBody`
  with the part catalog (parts that don't fit leave, the new body's defaults come).
- The local character (2026-10-12, ADR-031, `docs/pipeline/modular-character.md`): the bought modular pack is local
  only (`/Game/_LocalModularCharacter`, never committed, never cooked). Where its catalogs exist they ARE the game's
  catalogs (`UPTAppearanceSettings::IsLocalCatalogActive`), except in unattended runs (tests and the battery keep the
  gray trainer; `-PTModularCatalog` forces it on, `-PTGrayTrainer` off). Committed code and data never name a pack
  asset; a pack "RGB map" is a region mask, never a base colour.
- Character creation (2026-10-12, ui.md 1.4): what the screen offers and the look a choice makes are only
  `PTCharacterCreation::` (the catalog's `CreationBodies` and `StarterPresets`); the look goes to
  `UPTOnlineSubsystem::CreateCharacterWithAppearance`. A screen that shows the trainer uses a scene capture of the
  game's own character through `M_PT_UI_Capture`.
- NPC looks (2026-10-12, `docs/gdd/dialogo.md`): how an NPC looks is an entry of the catalog's `NpcLooks` keyed by its
  `DialogueId` (or `LookKey`), built by `PTCharacterCreation::MakeNpcAppearance` and drawn through
  `UPTAppearanceComponent::SetLocalAppearance` on every machine (nothing replicates). No entry, or a look the catalog
  in use can't make, leaves the Blueprint's shapes. What an NPC does never depends on its look.
- HUD and the mouse (2026-10-12): a click on the move bar is `UseSkillSlot` / `UseQuickItem` (the same as the keys);
  the bar is collapsed while a conversation is open (`GetDialogue`); a notice for the player never sits behind it.
- Quick items (2026-10-12, `docs/gdd/itens.md` §15): the three quick slots after the ball are the character's choice
  (`PTQuickItems`; `APTPlayerState::GetQuickItem`, owner only), changed only through `Net.Action.SetQuickItem` (a usable
  item) and saved as the counters `Quick.1` to `Quick.3`; 0 keeps the default of `UPTHudSettings::QuickItemIds`.
  What a slot uses is `APTPlayerController::GetQuickItemId`, never the settings directly.
- NPC life (2026-10-12): a figure turning to a visitor or glancing around is local and cosmetic
  (`APTNpcActor::WantedYaw`, timers); it never changes where the NPC is or what it does.
- Faint and hit feedback (2026-10-12): a trainer's faint costs only `FaintXpLossFraction` of the experience inside the
  level (`PTProgression::XpAfterFaint`), told by `ClientTrainerFainted`. The hit cue's two magnitudes are the damage
  and the type effectiveness; what a floating number says is `PTCombat::GetHitKind`.
- Balance (2026-10-12, `docs/gdd/balanceamento.md`): the reference server's numbers are a ruler, not a copy; a number
  changes as data (CSV, `.ini`) after the user saw the proposal.
- Codex (2026-10-12, ADR-031, `docs/colaboracao.md` §3b): closed tasks may go to the `codex:codex-rescue` agent with a
  written brief; it never commits and never edits the README or the state docs; review its output (and look at the
  picture) before building. Never give it C++ while something else needs to compile.
- Placeholder animations (emotes, death, hit reacts) are in-place copies: root motion off, root locked. Montages that
  must play in place are checked with `PTAnimation::WarnIfRootMotion`.
- Input on every device (ADR-002, `Tools/unreal/m1_create_input_assets.py`):
  - A new input action is mapped for all three devices **in the same stage it is created**:
    - a row in `IMC_KBM`;
    - a row in `IMC_Gamepad`;
    - for touch, an on-screen control that injects it: a button spec in `Tools/unreal/m1c13_touch_controls.py`
      (`UPTTouchControlsWidget` builds it) or a dedicated control. `IMC_Touch` stays empty on purpose; it only gets
      rows for touch-only gestures.
  - A device that doesn't apply gets a `NOT_APPLICABLE` entry with a reason in the script (it lands in
    `UPTInputConfig::DeviceExceptions`). `PT.UI.Input.DeviceCoverage` fails on any gap. The table: `docs/gdd/controles.md`.
  - Nothing is ever selected by itself (2026-10-10): on gamepad and touch an attack command with nothing selected
    picks the focused creature (`SelectFocusedIfNone`); walking near a creature never marks it.
  - Targeting and interaction work **without a mouse cursor**: on gamepad and touch they focus the nearest valid
    target. The cursor is a PC extra, never the only way.
- Focus and interaction (ADR-008, `docs/gdd/interacao.md`): "what the player means" is `UPTFocusComponent` on the
  controller (channels `Interact`, `Target`), never a second targeting system. Anything usable is a
  `UPTInteractableComponent` whose owner implements `IPTInteractionHandler`; requests go through
  `Net.Action.Interact` (`APTPlayerController::ServerInteract`). Chest behavior is data on the interactable; per-character
  records live server-side with stable ids (M5).
  - Button icons per platform, the remapping UI and rumble wait for the options menu chapter.
- All player-facing text is localizable `FText` (String Tables). Never `FString` in UI. Languages (`docs/gdd/idioma.md`):
  the source is English; **a new key also gets its line in `Content/Localization/StringTables/pt-BR/<Table>.csv`**
  (`PT.UI.Text.Languages` fails without it); pt-BR is the default, tests and the battery run in English. Fonts are the
  canvas's, through `PTUIStyle::Font` / `SetFontSize`. A test never compares a number's text without allowing the comma.
- Items (ADR-021, `docs/gdd/itens.md`): definitions are generated from `Tools/unreal/data/items.csv` by
  `m3_item_data.py` (edit the CSV; ids stable forever; names in `PTItems.csv`), found by id through `UPTItemSubsystem`.
  A character's items are one owner-only array on `UPTInventoryComponent`; an item's `Location` is its only place.
  Every change goes through the pure rules in `PTInventory::` on the server (all or nothing); never edit the array by hand.
- Move shapes (`combate.md` §13): a shaped move's area is `PTMoveShapes::Make` (frozen at the cast), its victims only
  `PTMoveShapes::CollectVictims` (`CanTarget` + `CanDamage`), its mark `GameplayCue.Move.Telegraph`. New move numbers
  are columns of `moves.csv`. `M_PT_Creature` Custom Primitive Data: 0 Vitality, 1 Highlight, 2 HitFlash, 3 Fade.
- Capabilities (F12, `docs/gdd/capacidades.md`): a field capability is a `Capability.*` tag on the species
  (`species.csv` `capabilities`) and in a zone's rules (`APTZoneRulesVolume`). Anything that needs one (a movement
  mode, an obstacle) asks `PTCapabilities::FindCreatureWith` + `UPTZoneSubsystem::GetRulesAt` + `PTCapabilities::Check`
  on the server first; never a species id, never a per-system flag.
- The creature depot (`docs/gdd/equipe.md` §5): a second `UPTCreatureTeamComponent` on the PlayerState
  (`GetCreatureDepot`). Records move between the team and the depot only through `Net.Action.MoveCreature` and
  `PTCreatureDepot::Check` (at a depot point; the team keeps 1 to 6), whole: add to one list, then remove from the other.
- Shiny and the creature index (`docs/gdd/bestiario.md`): shiny is rolled at the spawn through `UPTRandomSubsystem`
  (`UPTSpawnTable::ShinyChance`), replicates once with the body and is a material parameter (CPD 4), never another
  asset. The index is `UPTDexComponent` on the PlayerState (owner only; in code it is the "dex"): seen comes from the
  Damaged event, caught from the team and the creature depot. Nothing writes it directly.
- Moves (ADR-024, `docs/gdd/golpes.md`): the six moves in play (`UPTMoveUpgradeSettings::EquippedMoveSlots`, ADR-029; a record holds `PTCreature::NumMoveSlots` entries; never write either number) and their upgrades change only through
  `Net.Action.EquipMove` / `UpgradeMove` / `RefundMove` and the pure rules in `PTMoveUpgrades::`; a move's numbers in
  play come from `APTCreatureCharacter::GetMoveStats` (never `UPTMoveData` fields directly in the ability). The upgrade
  table is `[/Script/PTGameplay.PTMoveUpgradeSettings]` in `DefaultGame.ini`.
- Evolution (`docs/gdd/evolucao.md`): only through `Net.Action.Evolve` and `PTEvolution::TryEvolve`; evolving is
  `PTEvolution::Apply` on the **same** `FPTCreatureInstance` (a new `SpeciesId`, never a new record), stored with
  `UPTCreatureTeamComponent::ReplaceRecord`. Which item and which trainer level are columns of `species.csv`.
- One chance and the aim (ADR-027, ADR-028; `captura.md` §8, §9): the throw gives up the body's loot and a failed
  capture removes the body; with the mouse the ball key aims and the click picks the body (`ResolveAimClick`).
- Capture and the fainted body (ADR-023, `docs/gdd/captura.md`): a ball is only thrown at a **fainted wild body**
  (`APTCreatureCharacter::IsBody`), through `Net.Action.Capture` and `UPTCaptureSubsystem::TryCapture`; the chance is
  `PTCapture::Chance` with every number in data (`catch_rate`, `ball_multiplier`, `UPTCreatureSettings`). Loot waits on
  the body (`UPTLootSubsystem::TakeLoot`); who may use a body is `IsBodyOpenTo` (the owner of the defeat first).
- Loot and the move bar (2026-10-07, `docs/gdd/captura.md` §2, `golpes.md`): a body's loot is never replicated; Interact
  only offers the list to that player and `Net.Action.TakeLoot` takes whole lines **by item id**. Slot 1 of the move
  bar is the basic attack and can't be changed by the player (`bFirstSlotFixed`; staff commands ignore it).
- List panels (the bag, the moves panel): mouse and touch click the lines; on the gamepad an open panel takes the pad
  through `APTPlayerController::PushUiList` (right stick picks, Interact uses). Provisional until CommonUI focus.
- GameplayCue parameters: `AbilityLevel` and `GameplayEffectLevel` travel in **5 bits** (above 31 arrives as 0). Carry
  real numbers in the two magnitudes (pack them, as `PTMoveShapes::PackSizeAndRange` does).
- Cursors and rings (2026-10-11, `docs/gdd/controles.md`): which cursor shows is only `UPTFocusComponent::PickCursor`
  (each pack cursor sits on an engine cursor slot in `DefaultEngine.ini`); the focus ring is a local actor of
  `UPTTargetSelectionComponent` (the player's own creature has no ring). The kind of ball thrown is the client's choice (`IA_CycleBall`, `PTCapture::PickBallKind`).
- Online (M5, `docs/gdd/contas.md`): the client talks to the backend only through `UPTOnlineSubsystem` (`PTOnline`);
  its address and publishable key are `[/Script/PTOnline.PTOnlineSettings]`; with none the game runs in memory, as the
  editor and the battery do. A widget built in code is added in `[/Script/PTGameplay.PTHudSettings] ExtraWidgets`, not
  in a Blueprint. Every block ends with something the user can see or play (rule from 2026-10-12).
- Maps: `L_Dev` is the test floor and the battery's; `L_Starter` (`Tools/unreal/m7_starter_map.py`) is the first place
  (village, route, lake, forest), made only of project materials. A map script builds its navigation with
  `PTEditorLevelLibrary.build_navigation_now` and checks the points that must be reachable.
- Backend (M5, ADR-026): the development project is `<id-do-projeto>`; every change is a migration file in
  `Backend/supabase/migrations/` applied through the MCP, then the security advisor, then
  `Backend/supabase/tests/*.sql` (each ends in an exception, so nothing is kept).
- Dungeons and direct control (2026-10-12, `docs/gdd/masmorras.md`): inside a dungeon the player IS its creature.
  The mode is only `APTPlayerController::SetDirectControl` (the trainer is `Ridden`: hidden, attached, a passenger;
  the player's controller possesses the creature, so its movement is predicted like a player's body, 2026-10-21;
  the creature's AI controller keeps commands and the auto attack and possesses it again on the way out); the Stay
  input is the dodge (`Net.Action.Dodge`). A dungeon is a line of `[/Script/PTGameplay.PTDungeonSettings]` run by
  `UPTDungeonSubsystem` (answer `Dungeon` of its keeper NPC); its creatures are encounter creatures like a trainer's.
- Two cameras and steering anywhere (2026-10-26, ADR-037): the top-down camera is the default, `IA_ToggleCamera`
  switches to the third-person one (local only, `APTTrainerCharacter::SetThirdPersonCamera`). Outside a dungeon the
  player becomes its creature only through `Net.Action.DirectControl` (`ServerSetDirectControl` → `SetDirectControl`).
  A creature's drawn size is its model scale x `UPTCreatureSettings::BodyVisualScale` (a look only). The world is being
  rebuilt from the new packs; the first test place is `L_Pirate` (`Tools/unreal/pirate_map.py`, local only), lit as
  L_World01 by the `Island` mood (the pack's own lights are set to it; the original map is in `Saved/Backups`).
  Its two copied islands and the Criatura 129 of its water are `Tools/unreal/pirate_islands.py` (run before `pirate_map.py`;
  a copy is made once and updated in place, a script cannot delete a map); the sea is one `APTWaterVolume` (hip deep, then Surf).
  The South copy is the starting island: its town is `Tools/unreal/pirate_town.py` (L_World01's buildings, called by
  `pirate_map.py`); its creatures are the `Pirate_*` spawn tables; its plants' look is `Tools/unreal/pirate_look.py`.
- Riding drawn (2026-10-27): what carries a trainer is drawn only by `UPTRideLookComponent` from the replicated ride state
  (`UPTMountComponent`, `UPTSurfComponent::GetSurfSpecies`); the creature is a local `APTRideLook`, the pose
  `A_PT_RideSit_<Skeleton>` (`Tools/unreal/trainer_ride_pose.py`). Ambient birds are `APTAmbientFlyers`. Every species
  with a local model has an archetype of its own (clips are per archetype and skeleton).
- Economy (2026-10-13, ADR-032, `docs/gdd/economia-proposta.md`): a creature never drops money (no `item_id` 0 row in
  `drops.csv`); money comes from selling to shops, quests, trainers and later the Market. A battery step that needs a
  body with known loot sets its own sheet (`UPTItemSubsystem::SetDropOverride`), never the game's drop numbers.
- Dungeon entrances (2026-10-13, ADR-032): an entrance offers the dungeon's `Tiers` (`ClientOfferDungeon`) and the
  choice is `Net.Action.EnterDungeon`; the trainer is teleported in and back. The index's register is
  `Net.Action.DexRegister` (once per species, `UPTDexSettings::RegisterXp`).
- Social (2026-10-13, `docs/gdd/social.md`): chat and parties are the game server's (`UPTSocialSubsystem`, the pure
  `FPTPartyBook`, numbers in `UPTSocialSettings`), only through `Net.Action.Chat` / `PartyInvite` / `PartyAnswer` /
  `PartyLeave` / `PartyKick`; what an honest player can ask is answered with `ClientSocialNotice`, never a `Reject`.
  What a player wrote is shown with `FText::AsCultureInvariant`. Friends and stored history are the backend's.
  The experience of a defeat is split by `PTSocial::ShareXp` among `UPTSocialSubsystem::GetXpSharers` (the party
  members near it). A migration the database tool refuses waits in `Backend/supabase/drafts/` (never reshaped to pass).
- Answers of 2026-10-13, second batch (ADR-033): a trainer's creature never hits a trainer; the index's register pays by
  evolution stage (`UPTDexSettings::GetRegisterXp`; `Stages` is generated by `spawn_tables.py`); the chat is closed to a
  bubble by default; a list a gamepad must use (who is near) is offered as lines with a button, never only a name box.
  Cubes, growth steps and energy (ADR-033 sections 3 and 4) are design, not code.
- Dungeon energy (2026-10-13, ADR-033 section 4): only through `PTEnergy` and `APTPlayerState::GetEnergy` / `SpendEnergy`
  (nothing ticks; saved as the counters `Energy` and `EnergyAtMinute`); a tier's `EnergyCost` is charged at the win.
  The item depot window lists items only; the editor's Play (three windows) is how the owner tests: a look that
  depends on an asset being in memory must be checked there, not only in a standalone game.
- Growth (2026-10-13, ADR-033 section 3, `docs/gdd/progressao.md` §7): a creature's `GrowthStep` changes only through
  `Net.Action.GrowCreature` and the pure `PTGrowth::` (numbers in `UPTGrowthSettings`); a cube is the item
  `PTGrowth::CubeItemId(element, tier)` (ids 2000 + element x 10 + tier, stable forever). An array of a settings
  class is written in the `.ini` as one `+Key=` line per entry, never as a tuple.
- Codex briefs (2026-10-13): the brief is a file (`Saved/codex-brief-<name>.md`) and the launch only names it; a
  brief on the command line breaks on its first apostrophe and nothing runs.
- Dungeon entrances and pictures (2026-10-13): several dungeons may share a keeper (`FPTDungeonDef::Entrance`; the
  server checks `GetEntrance()` against the keeper). An item's picture is only `PTCreatureArt::GetItemIcon` (local
  asset written by `local_creature_sprites.py` from the owner's folders and `item_icons.csv`); a widget asks again a
  moment later when it comes back null the first time. Friends are the account's: only through `UPTOnlineSubsystem`.
- Creation and screens (2026-10-13): a new character's look is only what `PTCharacterCreation::Slots` and `Colours`
  offer (`IsCreationLook`, asked at creation and at the first load); the catalog's starter presets are the list of
  starter pieces, not looks. Options are `UPTOptionsSubsystem` (applied at Scalability priority). The depot point
  opens the bag (items); the creature depot's screen opens from the creature screen. The bag's rows are the model
  (the gamepad and the battery use them); its grid only draws them.
- Unit test runs (2026-10-13): a crash ends the run with no failed test listed. Compare `Test Started` with
  `Result={Success}` in the log, never only look for failures.
- After the owner's play (2026-10-13, ADR-034): B opens the small bag (the game stays playable), the menu opens the
  full-screen one; a screen that covers the game calls `APTPlayerController::SetFullScreenUi` (the world takes no
  click and no walking). The item depot is a pane beside the small bag. A species with no model never appears in
  the world (spawn tables, dungeons, trainer teams): check `Saved/Reports/local-creature-audit.md`
  (`Tools/unreal/audit_local_creatures.py`). No new species before the ones with a model are refined. No capture
  inside a dungeon. No build until the owner asks. A stored character has its body chosen (`MarkBodyChosen`).
  An NPC stance retargeted from another pack is looked at from close before it is used.
- Panels (2026-10-13): a panel tells the controller when it opens and closes (`NotifyPanelOpened(this, "Side" or
  "Full")`, `NotifyPanelClosed`) and closes itself on `OnPanelShouldClose`; it has the shared close X
  (`PTUIStyle`); a picture set from a texture always gets its size. Shiny (2026-10-13): a species whose local model
  has shiny materials wears them; the gold tint (CPD 4) is only for a species with none. What Codex may do alone:
  `docs/codex-tarefas.md`; a brief worth keeping lives in `Tools/codex/briefs/`.
- Attack effects and full screens (2026-10-13): a move's effect is a row of `UPTMoveVfxSettings` by animation family
  (`APTMoveVfxActor`: local, capped, one material `M_PT_MoveVfx` written by `move_vfx_assets.py`), spawned from the
  cast cue; it never changes a hit. From 2026-10-14 the effects may be Niagara systems (made by a script from
  the engine templates, colour and size as user parameters) and creature animations are ours to make (by
  script, from the model's bones). A battery step closes any screen it opens. A HUD widget is hidden behind a full
  screen by the controller (`RegisterHudWidget`), never by itself.
- Spawn data (2026-10-12): who appears where and how often shiny is `Tools/unreal/data/spawn_tables.csv` and
  `spawn_entries.csv`, written by `Tools/unreal/spawn_tables.py` (which also generates the index's places in
  `[/Script/PTGameplay.PTDexSettings]`); a map script only places the zones.
- Effect moves (2026-10-12, `combate.md` §12): a buff, a shield, a debuff are columns of `moves.csv` applied through
  `UPTGE_MoveBuff` / `UPTGE_MoveDebuff`; a status move is a move of power 1 with a high `status_chance`; whether a
  status stops a move is only `PTStatus::CheckMove`. A move taught to a species is taught to its evolutions too.
- Trainers on the map (2026-10-12, `docs/gdd/treinadores.md`): an NPC trainer is a line of
  `[/Script/PTGameplay.PTTrainerSettings]` (ids stable forever; the win is the record `trainer.<Id>`). A fight only
  starts through the conversation answer `Battle` and `UPTTrainerBattleSubsystem::TryStart`; its creatures are
  `EPTCreatureVariant::TrainerTeam` bodies (`SetTrainerTeamCreature`), and what such a body is (no loot, no capture,
  who may hit it) is only asked through `PTCreatureVariants::IsTrainerTeam` and `UPTHostility`.
- Conversations (2026-10-14, `docs/gdd/dialogo.md`): data from `Tools/unreal/data/dialogues.csv` (`m6_dialogue_data.py`,
  texts in `PTDialogue.csv`); a conversation only shows text, and an answer that changes the game is
  `Net.Action.DialogueAction` checked by `APTNpcActor::ServerRunAction`. An NPC with a `DialogueId` never acts on
  Interact alone. A building is walked into (ADR-028, `mundo.md` §18): an `APTAutoDoor` (only seen, never blocks) and an `APTRoofActor`
  in the map; an `APTPortal` (`PTPortal::Check`) only leads to another area (a quest, the VIP zone, the trade center).
- Saves (2026-10-14, `docs/gdd/contas.md` §13): `PTCharacterSnapshot::CurrentFormat`; a change of meaning bumps it and
  adds a step in `FromLoadJson` and a never-edited old answer in `PT.Gameplay.Persistence.OldSaves`. Once-per-character
  world facts are `APTPlayerState` records ("chest.<Map>.<Actor>"). Test processes are stopped by their own id only.
- UI screens (2026-10-14): `docs/UI/telas/*.dc.html` and `docs/UI/INDEX.md`; read the screen's file before building it.
- NPC shops (2026-10-13, `docs/gdd/itens.md` §14): what a shop sells is `[/Script/PTGameplay.PTShopSettings]`; a price
  is the item's `value`, never a number in code. Orders only through `Net.Action.ShopBuy` / `ShopSell` and
  `PTShop::CheckBuy` / `CheckSell`; money moves only through the wallet, goods only through `GrantItem` / `RemoveItem`.
  After editing `drops.csv` run `m4_drop_data.py` (the creature import does not read it).
- Quests (2026-10-17, `docs/gdd/missoes.md`): a quest or achievement is a line of `[/Script/PTGameplay.PTQuestSettings]`
  (ids stable forever; texts `Quest.<Id>.Title` / `.Goal` in PTDialogue). Code never advances a quest by name: it says
  what happened through `UPTQuestComponent::Notify` (or `NotifyTalk`). Rewards only through `AddTrainerXp`, the wallet
  and `GrantItem`. A number a character keeps by name is `FPTCharacterSnapshot::Counters` (inside the save's `flags`).
- HUD look (2026-10-21, `docs/gdd/ui.md` §8): a ring, a wedge, a ball or a round picture in the UI is a dynamic
  instance of `M_PT_UI_Radial` / `_Sphere` / `_Circle` (`PTUIStyle::MakeMaterial`; `Tools/unreal/ui_materials.py`, run
  with `-AllowCommandletRendering`, never `-nullrhi`); a line icon is `PTUIStyle::LineIcon`
  (`Tools/ui/make_line_icons.py`). A quick item is used through `APTPlayerController::UseQuickItem`; the keys after
  the moves in play use quick items 3 and 4 (`QuickSlotOfSkill`).
- Creature pictures (2026-10-20, ADR-029): a species' icon and portrait only through `PTCreatureArt::Get` (local
  sprites, else `UPTSpeciesData::Sprites`, else the type's icon). Creature sprites and models are never committed or
  published. The canvas gives pixels; a Slate font size is points (px x 0.75). The local character pack is off unless
  `pt.LocalTrainerPack 1`. Licences of the user's packs are not asked about again (only the origin is recorded).
- Local trainer models (2026-10-19, `docs/pipeline/external-art.md`): a bought character pack is local only
  (`Content/Action_Male_and_Female`, git-ignored). `UPTLocalTrainerVisuals` shows it for a catalog body when the local
  asset exists (`Tools/unreal/local_trainer_visuals.py`); committed data never references the pack. The battery's bots
  keep the gray bodies; `-Shots` shows the pack.
- Notices (2026-10-17, `docs/gdd/ui.md` §8): a side notice only through `APTPlayerController::PushToast`; a ribbon for
  everyone only through `ClientAnnounce` (staff: `PTAnnounce`). A place's name is PTWorld `Zone.<Map>` / `Zone.<Map>.Town`.
  A system button of the HUD's corner is a line of `[/Script/PTGameplay.PTHudSettings] SystemButtons`. Screenshots at
  other sizes: `Run-Acceptance.ps1 -PerfOnly -Shots -ShotSize 2560x1080`.
- Experience (2026-10-15, `docs/gdd/progressao.md`): the trainer has the level and the experience (`AddTrainerXp`,
  `PTProgression::`); a creature has no level, only its own `Xp` that pays move upgrade points. The curve is
  `trainer_xp.csv` (`m8_xp_data.py`). The battery's server runs with `bKillXp` off.
- The first creature (2026-10-13, `docs/gdd/equipe.md` §8): only through `Net.Action.ChooseStarter` and
  `PTStarter::Check` / `Give`; the offered species are `UPTCreatureSettings::StarterSpecies`. A stored character never
  gets the dev starter (`PTStarter::ShouldGiveDevStarter`, `DevStarterMaps`). A town is a `bSanctuary` zone; a way out
  that needs a creature is an `APTGateVolume`. A choice the player makes on screen is an `FPTDialogue`
  (`APTPlayerController::OpenDialogue`), never a widget with rules of its own. Names of people and places are
  provisional: PTWorld String Table, key `Name.<Code>`.
- Persistence (M5): the game reaches the character store only through `IPTPersistence` (`Framework/PTPersistence.h`);
  PTOnline implements it (`UPTServerBackendSubsystem`). What is stored is `FPTCharacterSnapshot` (`Capture` / `Apply`):
  a new thing a character keeps is added there, with its line in `PT.Gameplay.Persistence.Snapshot`. Once-per-character
  facts are `APTPlayerState` character flags. A URL in an `.ini` is always quoted. Online test:
  `Tools\test\Run-OnlineSave.ps1`; a development server and game: `Tools\dev\Start-DevServer.bat`, `Tools\dev\Play.bat`.
- Partner orders (2026-10-09, `docs/gdd/equipe.md` §6b): Stay / Come back is one toggle, `Net.Action.PartnerStay`;
  the state lives on the partner's AI controller (`IsStaying`) and only `PTPartnerFollow::Step` reads it. A commanded
  move still goes while staying.
- Partner answers (2026-10-08, `docs/gdd/equipe.md`): a request an honest player can make (a creature above the
  trainer's level, a fainted slot, the swap cooldown) is never a `Reject`: the server tells the player
  (`ClientPartnerNotice`, `EPTPartnerNotice`). The Attack (slot 1, the species' first move) repeats by itself on the
  engaged target (`APTPartnerAIController::ShouldAutoAttack`, `bAutoBasicAttack`).
- Variants (`docs/gdd/criaturas.md` §11b): what a variant is (multipliers, name, capture, drops, temperament) is only
  asked through `PTCreatureVariants`. Mini-boss and Shadow captain come from kill counts in `UPTSpawnTable`.
- Big numbers (ADR-025 §11, `combate.md` §10a): health pools and both damage scales (`DamageScale`,
  `WorldDamageScale`) move together. A test never hard-codes a pool: it derives it from the scale.
- Mood (ADR-025 §10, `docs/gdd/arte.md` §12): a place's lighting, fog and grading are a `UPTBiomeMood` asset written
  by `Tools/unreal/world_moods.py`, placed with `APTMoodVolume`; no day and night cycle, no per-map hand lighting.
- The gamepad layout is the user's (ADR-025 §3 and §18: A, Y, X, B are moves 1 to 4; `docs/gdd/controles.md` §0); a chorded mapping shares its key on
  purpose. HUD built in code takes its sizes, colours and rounded shapes from `PTUIStyle` (the canvas's "modelo A");
  a type's colour is `UPTCombatSettings::TypeColors`.
- Money is `int64` in a wallet, never an item. Randomness that matters is rolled on the server and logged:
  through `UPTRandomSubsystem` (F15: drops, capture, potential), never a bare `FMath::Rand`. Who owns a defeated body
  is `UPTKillCreditSubsystem::GetOwner` (F10); rewards reach a character only through `UPTInventoryComponent::GrantItem`.
- Choice chests, the mirror, trades (2026-10-14): a choice chest is a line of `[/Script/PTGameplay.PTChestSettings]`
  (group + order) on an `APTChestActor` with `ChoiceGroup`; taken only through `Net.Action.ChooseChest` (records
  `choice.<Group>`). A look changes after creation only at an `APTMirrorActor` (`Net.Action.MirrorLook`, same body, then
  `TryApplyAppearance`). Items move between two players only through `UPTTradeSubsystem` and the pure `PTTrade::Execute`
  (both sides computed on copies, then `UPTInventoryComponent::ReplaceItems`); headwear and glasses hide no body region.
- Maps and wheels (2026-10-14): a map's picture is `Tools/unreal/map_capture.py` (its `+Maps=` line in
  `[/Script/PTUI.PTMapSettings]`); run it again when the map changes. Wheels use `FPTWheelLook`; the quick items' wheel is
  the gamepad's (`IA_ItemWheel`, D-pad Right).
- The 17 day-one foundations (Vol. 0, ch. 2; summarized in `docs/roadmap.md`) shape the data models.
  Before adding a system, check which foundations it depends on.

## Module layout
| Module | Purpose | Status |
|---|---|---|
| `TamerOnline` | Thin primary game module (`IMPLEMENT_PRIMARY_GAME_MODULE` only, no gameplay code) | exists |
| `PTCore` | Shared types, log categories, interfaces, foundations, `UPTRenderingSettings` | exists (Runtime) |
| `PTGameplay` | Framework classes, characters, GAS, components | exists (Runtime) |
| `PTUI` | Widget C++ base classes (CommonUI) | exists (Runtime; ClientOnly revisited at M10) |
| `PTOnline` | Backend (Supabase), accounts, persistence | exists (Runtime) |
| `PTEditor` | Editor-only tools, validators, importers | exists (Editor, Editor target only) |
| `PTTest` | Acceptance battery: Gauntlet controllers for the scenario bots (dev/test only, never in Shipping) | exists (Runtime, non-Shipping) |

- Module deps are **private** by default; move one to `PublicDependencyModuleNames` only when a public header needs it.
- Each module logs `<Module> module started` on its own category (`LogPTCore`, `LogPTGameplay`, ...).
- `TamerOnlineServer` target (2026-10-21) builds only with an engine compiled from source (M10); the Launcher engine has no server binaries. Friends: `docs/pipeline/server-linux.md`.

Plugins: GameplayAbilities, CommonUI, StateTree, GameplayStateTree, EnhancedInput, Niagara, Gauntlet (non-Shipping).
Editor-only (`TargetAllowList: Editor`): ModelContextProtocol, EditorToolset, Terminal, ModelingToolsEditorMode, DataValidation.

## Rendering config rules (ADR-001)
- No Lumen, Nanite, VSM, ray tracing, Substrate or lightmaps. Mobile is forward + MSAA.
- **Cvar priority:** Scalability < GameSetting < ProjectSetting < DeviceProfile. The options menu sets at Scalability priority.
- Never set *Anti-Aliasing Method* in Project Settings. It is set per preset by PTCore from
  `DefaultGame.ini [/Script/PTCore.PTRenderingSettings]`, because `Scalability.ini` can only set `ECVF_Scalability` cvars.
- PC per-preset values go in `DefaultScalability.ini`. **PC device profiles never set `sg.*` or a
  scalability-owned cvar**, because that would lock the options menu.
- In `DefaultScalability.ini`, set every key at every level (0–3 and Cine).
- In `.ini` arrays, `+Key=` is a unique add; use `.Key=` when duplicates are needed.
- Never indent `.ini` lines: an indented `[Section]` header isn't read, and every key under it is silently dropped.
- Saving Project Settings → Rendering rewrites `DefaultEngine.ini` and drops our comments: check the diff.
- Before writing a cvar anywhere, check its name **and flags** in the engine source.

## Build and test
Engine: `C:\Program Files\Epic Games\UE_5.8\` (Launcher build).

Build the editor target (editor must be closed if headers changed):
```
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" TamerOnlineEditor Win64 Development -Project="C:\games\TamerOnline\TamerOnline.uproject" -WaitMutex
```
Run automation tests (our tests are named `PT.<Module>.<...>`):
```
"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "C:\games\TamerOnline\TamerOnline.uproject" -ExecCmds="Automation RunTests StartsWith:PT." -unattended -nullrhi -testexit="Automation Test Queue Empty"
```
- Use `StartsWith:PT.`: a bare `PT` or `PT.` is a case-insensitive substring match and also runs hundreds of
  engine tests (e.g. "corru**pt.**"), some of which fail on their own.
- Changed a header? Close the editor and do a full command-line build. Don't use Live Coding for header changes.
- **Acceptance battery** (ADR-009, `docs/pipeline/acceptance-battery.md`): build + unit tests + the multiplayer scenario
  twice + the performance capture (rule 8: CSV, Insights traces, a table vs `budgets.md`), editor closed:
  `powershell -ExecutionPolicy Bypass -File Tools\test\Run-Acceptance.ps1`. Run it before a milestone checkpoint and
  after networking or movement changes. Keep background games closed (it warns on low RAM); the capture opens a game
  window for ~4 min.
- Fix every error **and warning** in our code before calling a task done.
- Manual test standard: PIE, Net Mode "Play As Client" (dedicated server), 2–3 players, network emulation
  (~150 ms latency) for anything networked. Every stage's manual checks are run with **keyboard+mouse and with a
  gamepad**, plus touch (the mobile preview) when the stage adds or changes an input.

## Tools
- **Unreal MCP** (`.mcp.json` → `http://127.0.0.1:8000/mcp`, plugin ModelContextProtocol). It edits live assets:
  make sure the working tree is committed before long MCP sessions. Never run with
  `--dangerously-skip-permissions`. Never expose the port beyond localhost.
- **Blender MCP** is for interactive work (inspect, rename, quick LODs). Repeatable pipeline steps are
  versioned scripts in `Tools/blender/` run headless:
  `blender --background file.blend --python Tools/blender/<script>.py`.
- Editor Python scripts go in `Tools/unreal/`; backend migrations and Edge Functions in `Backend/supabase/`.
- **Supabase MCP** (M5, only when the user asks): write the model in `docs/gdd/contas.md` first; every SQL statement
  also becomes a versioned migration in `Backend/supabase/migrations/`; the development project only; RLS on every
  table; never a service-role key in the repository.

## Workflow (Vol. 1, §7.6)
- **Every session reads `docs/colaboracao.md`** (the user's collaboration guide: language, how to explain, habits,
  design decisions, legal notes) together with this file. Manual checks go to `docs/testes-pendentes.md`; only the user
  marks them done. A check whose expected result is a number, a notice's text, a server state or a log line gets an
  automated test instead (unit test or battery step; two bots when it needs two players) and a line in
  `docs/testes-automaticos.md`; it is **never listed for the user** (rule from 2026-10-10). Only what needs eyes,
  ears or a real device goes to the short table of `docs/testes-pendentes.md`.
1. Start: working tree committed (`git status` clean). Read this file and the relevant chapter/docs.
2. Plan first (plan mode). Wait for approval. Split big plans into steps and stop after each for testing.
3. Implement: C++ → command-line build → automated tests where they make sense.
4. Assets: created/configured through the MCP, or listed as manual editor steps.
5. Hand over a list of manual checks (the chapter's "done when" criteria), covering keyboard+mouse and gamepad.
6. After approval: commit with a clear message (milestone prefix, e.g. `M1: ...`), update `docs/devlog.md`,
   and add an ADR in `docs/decisions/` (copy `ADR-000-template.md`) when a decision was made.
   Update this file if a convention changed.
   **Every commit that changes the project's state also updates `README.md`** (rule from 2026-10-02): its chapter table
   per series volume (✅ done / 🔄 in progress / ⏳ missing / ➡️ deferred, and where), "Pendências que não podem ser
   esquecidas" (every deferred item and where it goes) and "O que vem a seguir". `docs/status-geral.md` is the source.
   New scenery screenshots (`docs/media/screenshots/<date>/`) update the README's "Imagens do projeto" in the same
   commit. A screenshot that shows a placeholder creature is never committed (`docs/pipeline/external-art.md`).
7. Push right after every approved commit, to `origin` (GitHub `EvandoFilhoCosta/TamerOnline`), in this order:
   `git lfs push --all origin main`, then `git push origin main`, then `git push origin <tag>` for any new tag.
   - Transport: everything goes over **HTTPS** (`remote.origin.url` = `https://github.com/EvandoFilhoCosta/TamerOnline.git`).
     This covers branches, tags and LFS, whose endpoint comes from the remote (no `lfs.url`). Git Credential Manager
     (`credential.helper manager`) authenticates.
   - No password, token or key in any git config or remote URL; no `lfs.url` in `--global`.
   - After a push, `git ls-remote origin` must show local `main` (and the tag).
   - Push commits only, never uncommitted work.
   - Never force-push.
   - If a push fails, stop and report it; don't retry with other flags or work around it.
- One feature per session.
- **The README is the user's remote control** (rule from 2026-10-07; they read and edit it on GitHub while away):
  - "❓ Dúvidas para você responder": one line per open question (question, short context, your suggested answer,
    what it blocks). Never stop to ask: write the question there, go on with the suggestion and mark it provisional.
    At the start of a session, read it: an answered question moves to the decisions or to an ADR and leaves the list.
  - "🧭 Prompts prontos": the travel prompt and the recommended prompt, both starting with "Execute agora" and carrying
    the auto-approval, the decision rule and the token economy. Rewrite both at the end of every session.
  - "📌 Pendências que não podem ser esquecidas": at the start of a session, fit in the ones that match the day's work.
- UI (`docs/gdd/ui.md`): only what the user reviewed on their design canvas is built (groups 1 to 5 so far). When the
  UI shows a creature, the trainer or the map it uses the game's own thing (a render, the character, a map capture),
  never a drawing. The art pack lives in `docs/UI/` and is imported by a versioned script when its stage comes.

## Never commit secrets
No `.env`, API keys, Supabase service-role keys, signing keys or passwords, ever. `.env*` is git-ignored;
keep secrets in environment variables or local-only files. If a secret gets committed, rotate it (don't just delete it).

## Repo map
```
CLAUDE.md             this file
TamerOnline.uproject
Source/               C++ modules
Content/              Unreal assets (Git LFS)
Config/               .ini (quality, network, device profiles)
Art/                  .blend and source textures (Git LFS)
Tools/blender/        Blender Python scripts (export, validation, LOD)
Tools/unreal/         Editor Python scripts (import, icons, audit)
Backend/supabase/     SQL migrations and Edge Functions
docs/budgets.md       performance / art / network budgets (Vol. 1 ch. 6)
docs/roadmap.md       milestones M0–M11, E1–E2, and the 17 foundations (Vol. 0 ch. 2, 8)
docs/devlog.md        development log, one entry per session
docs/decisions/       ADRs (ADR-000-template.md)
docs/gdd/             per-system design specs
docs/pipeline/        art/content pipeline recipes
docs/UI/              the UI pack: 60 HTML screens, icons, buttons (made for this project)
```
Git LFS tracks `*.uasset *.umap *.blend *.psd *.wav` (none are in the open repository; images, FBX and videos are plain git).
