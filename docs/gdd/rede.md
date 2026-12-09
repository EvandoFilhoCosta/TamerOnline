# Networking (rede)

Vol. 1 ch. 10: networking from day 1. Decisions are in **ADR-003** (RPC validation and rate limit) and ADR-002
(movement and click-to-move networking).

## The rule
**The server is the only truth.** The client asks, the server validates and decides, and replicated state updates
everyone. Nothing is built as "single player, fix later". Everything is tested with a dedicated server and 3 clients at
150 ms.

## 1. Test setup in PIE (per user, not in the repo)
These are editor preferences, saved per user, so every developer sets them once.

1. **Editor Preferences → Level Editor → Play → Multiplayer Options:**
   - *Number of Players* = **3**
   - *Net Mode* = **Play As Client** (a dedicated server starts in the background)
   - *Run Under One Process* = on
2. Same page, **Network Emulation:**
   - *Enable Network Emulation* = on
   - *Emulation Target* = **Everyone**
   - *Network Emulation Profile* = **Custom**
   - *Incoming traffic*: Minimum/Maximum Latency **38 / 38** ms, Packet Loss **1** %
   - *Outgoing traffic*: Minimum/Maximum Latency **38 / 38** ms, Packet Loss **1** %

   With the target on everyone, the server and the client each add 38 ms in each direction, about 150 ms of round trip
   (check with `stat net` → Ping). Loss is 1% each way, about 2% in total. For a worse day, raise the maximums (e.g.
   38 / 60) to add jitter.
3. Useful console commands in PIE:
   - `p.NetShowCorrections 1` draws every server position correction. It must stay quiet while walking.
   - `stat net` shows ping, bandwidth and packet loss.
   - `pt.Input.ForceTouch 1` / `pt.Input.ClickToMove 0|1` are the input test switches (ADR-002).
4. Server log lines appear in the Output Log under the `Server` prefix.

## 2. Tick and update rates
| What | Value | Where |
|---|---|---|
| Dedicated server tick | 30 Hz | `DefaultEngine.ini [/Script/OnlineSubsystemUtils.IpNetDriver] NetServerMaxTickRate=30` |
| Players (`APTTrainerCharacter`) | `NetUpdateFrequency` 30 | constructor, `SetNetUpdateFrequency(30.f)` |
| Creatures (`APTCreatureCharacter`) | `NetUpdateFrequency` 10 | constructor, `SetNetUpdateFrequency(10.f)` |
| Player records (`APTPlayerState`) | `NetUpdateFrequency` 30 | constructor; the trainer's ASC and attributes live here (ADR-004) |

- **Ability systems (ADR-004):** the trainer's ASC is on the PlayerState in **Mixed** mode (active effects to the owner;
  tags and cues to everyone). Wild creatures use **Minimal**; a partner uses Mixed with its trainer's controller as
  owner (M2 S5).
- **Attributes (ADR-011):** Health, MaxHealth and MoveSpeed replicate to everyone (health bars, proxies' walk speed);
  every other attribute is `COND_OwnerOnly`: a trainer's to its player, a partner's to its trainer, a wild creature's
  to nobody. A trainer has no MP or offense attributes at all.

- **Trainer appearance (F13, ADR-007):** the look replicates from `UPTAppearanceComponent` on the trainer, so only
  players it is relevant to receive it. It is never sent from the always-relevant PlayerState, which keeps the record
  server-side only. Only small ids go on the wire (plain uint8/uint16 properties, generic replication):

  | | Bytes |
  |---|---|
  | Original `FPTAppearance` (body, skin, 6 worn outfits, 4 dyes) + overrides | 18 + 4 = 22 of values |
  | Authorized extension: 5 parts, hair/eye palette indices, 3 sliders | +10; total **32 value bytes** |
  | Original property handles, before parts (14 leaves + terminator, ~1 byte each) | ≈ 15 |
  | Original trainer becoming relevant, before parts | ≈ 37, ≤ 45 with the subobject header |
  | One dye change | ≈ 2–3 (plus shared packet headers) |
  | Original 50 trainers entering view, before parts | ≈ 2.2 KB once; 0 in steady state |

  The historical overhead/entering-view estimates above precede the part extension; they are not fresh measurements.
  `PT.Gameplay.Appearance.WireSize` rejects non-id types, preserves the original 22-byte/24-budget check and
  requires exactly 10 extension bytes and 32 total value bytes (ADR-007 addendum). Packet overhead and the
  global bandwidth budget still need independent measurement; do not count 32 as a measured packet length.

- The update frequencies are defaults and can be changed in the Blueprint shells (Replication → Net Update Frequency).
- `NetServerMaxTickRate` only applies to a real dedicated server. In PIE the server world ticks with the editor.
- Use the 5.x API: `SetNetUpdateFrequency` / `SetMinNetUpdateFrequency`. Direct access to `NetUpdateFrequency` is
  deprecated.

## 3. Dormancy and relevancy
Dormancy stops the server from even considering an actor for replication until it is woken up.
- **Props that never change** (walls, the fadeable cubes, decoration) **don't replicate at all** (`bReplicates = false`).
  They are loaded from the map on every machine and cost nothing on the network. This is the default for level geometry.
- **Replicated actors that rarely change** (doors, chests, resource nodes, spawners, signs with state) start dormant and
  wake up only when they change:

```cpp
AMyChest::AMyChest()
{
	bReplicates = true;
	NetDormancy = DORM_Initial;          // placed in the map: dormant until something happens
}

void AMyChest::ServerOpen()              // server only
{
	FlushNetDormancy();                  // send this change to everyone, then go back to sleep
	bOpen = true;                        // replicated property
}
```

  Use `DORM_DormantAll` for spawned actors that go to sleep after they are set up. Call `FlushNetDormancy()` before every
  change, or the change is never sent.
- **Players and creatures are never dormant.** They move all the time. Relevancy (distance) and the update frequency
  control their cost.

### Relevancy is measured from the body, not the camera (ADR-010)
The engine measures distance relevancy from each client's view point (`FNetViewer` → `APlayerController::GetPlayerViewPoint`),
which is the **camera**. Our top-down camera sits **13–19 m** from the trainer (`APTTrainerCharacter` arm length), so a
cull distance would be measured from a point in the sky, and a short one (a cave, a house) would never be reached.

- `APTCharacterBase::IsNetRelevantFor` (trainers and creatures) hands the engine check `PTNetRelevancy::GetViewerLocation`
  instead of the camera: the viewer controller's **pawn**, else its view target, else the camera (no body yet).
  The rest of the engine rule stays (owner, instigator, based-on, hidden).
- **Only relevancy changes.** `GetPlayerViewPoint` is not overridden: on the server it also feeds World Partition
  streaming sources and `GetActorEyesViewPoint`, and on the client the audio listener. Net **priority** still uses the
  camera position and direction (it only orders updates, it never culls).
- **Cull distances are radii around the trainer's body**, not the camera.
- **A new replicated, distance-culled actor class** (not always relevant, not owner-only) uses the same rule: derive
  from `APTCharacterBase` or override `IsNetRelevantFor` the same way. `PT.Gameplay.Net.Relevancy` fails otherwise.
- **Iris** (not enabled; revisit at M10) never calls `IsNetRelevantFor`: its views come from `GetPlayerViewPoint` in
  `UNetDriver::UpdateReplicationViews`. Turning Iris on needs a new hook for this rule.

## 4. Patterns (one short example each)

### Server RPC + validation (the recipe, ADR-003)
Player actions are Server RPCs on `APTPlayerController`. Each has a `Net.Action.*` tag (`PTNetTags`) and a rule in
`DefaultGame.ini [/Script/PTCore.PTNetSettings]`.

```cpp
UFUNCTION(Server, Reliable)
void ServerRequestEmote(uint8 EmoteIndex, EPTEmoteBody Body);  // Body since M2 S8: the trainer or its active creature

void APTPlayerController::ServerRequestEmote_Implementation(uint8 EmoteIndex, EPTEmoteBody Body)
{
	const FGameplayTag Action = PTNetTags::Net_Action_Emote;
	if (!RpcGuard->CheckRateLimit(Action))           // 1. rate limit (per player, per action)
	{
		return;                                     //    counted as RateLimited; never a kick on its own
	}
	UPTEmoteComponent* Emote = ...;                 // 2. ownership and state: use our own pawn, never a client pointer
	if (!Emote)
	{
		return;                                     //    honest race (no pawn right now): drop quietly
	}
	if (Emote->ServerStartEmote(EmoteIndex) == EPTEmoteStartResult::InvalidEmote)
	{
		RpcGuard->Reject(Action, TEXT("emote index does not exist"));  // 3. counted as Invalid
	}
}
```
- Never use `WithValidation`: `_Validate` returning false disconnects the player.
- Never trust an actor, location or amount from the client without checking it against the server's own state (distance,
  line of sight, ownership, cooldown).

### RepNotify (state that everyone sees, with a reaction)
```cpp
UPROPERTY(ReplicatedUsing = OnRep_EmoteState)
FPTEmoteState EmoteState;                     // server writes it; Sequence++ makes the same emote fire again

void UPTEmoteComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const
{
	Super::GetLifetimeReplicatedProps(Out);
	DOREPLIFETIME(UPTEmoteComponent, EmoteState);
}

void UPTEmoteComponent::OnRep_EmoteState() { ApplyEmoteState(); }   // clients: play or stop the montage
```
The server doesn't get OnRep calls: call the same apply function yourself after changing the value.

### COND_OwnerOnly (private data: bag, depot, wallet)
```cpp
UPROPERTY(Replicated)
int64 Money = 0;                              // money is int64 in a wallet, never an item

void UPTWalletComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const
{
	Super::GetLifetimeReplicatedProps(Out);
	DOREPLIFETIME_CONDITION(UPTWalletComponent, Money, COND_OwnerOnly);   // only the owning client receives it
}
```
Private data lives on something the player owns (PlayerState, controller, or a component on them). Other clients never
receive it, so they can't read it from memory either.

### FFastArraySerializer (replicated lists: bag slots, party, buffs)
```cpp
USTRUCT()
struct FPTBagEntry : public FFastArraySerializerItem
{
	GENERATED_BODY()
	UPROPERTY() FPrimaryAssetId ItemId;
	UPROPERTY() int32 Count = 0;
	void PostReplicatedAdd(const struct FPTBagList& List);     // optional per-item client callbacks
	void PostReplicatedChange(const struct FPTBagList& List);
};

USTRUCT()
struct FPTBagList : public FFastArraySerializer
{
	GENERATED_BODY()
	UPROPERTY() TArray<FPTBagEntry> Items;
	bool NetDeltaSerialize(FNetDeltaSerializeInfo& Parms)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FPTBagEntry, FPTBagList>(Items, Parms, *this);
	}
};
template<> struct TStructOpsTypeTraits<FPTBagList> : public TStructOpsTypeTraitsBase2<FPTBagList>
{
	enum { WithNetDeltaSerializer = true };
};

// Server, after changing an entry:  Bag.MarkItemDirty(Bag.Items[i]);   after removing one:  Bag.MarkArrayDirty();
```
Only the changed items are sent, not the whole array. Use this for every replicated list (CLAUDE.md).

### Client RPC (a private message to one player)
```cpp
UFUNCTION(Client, Reliable)
void ClientShowSystemMessage(const FText& Message);   // on the controller: only that player's client runs it

// Server: PlayerController->ClientShowSystemMessage(NSLOCTEXT("PT", "BagFull", "Your bag is full."));
```
Use it for one-off events that only the player needs to see: an error, a whisper, "reward sent by mail". Anything that
is state (what is in the bag) is replicated data, not a Client RPC.

### Cosmetics go through GameplayCues (Stage 3)
Hits, heals, buffs and status effects play their VFX and sounds through **GameplayCues** fired by GameplayEffects and
abilities (Vol. 1 ch. 11). GAS replicates them, batches them and applies relevancy, and the dedicated server never loads
the effects. Don't add a multicast RPC for an effect. The emote is a RepNotify only because it exists before GAS; it
is an animation state that everyone must see, not a combat effect.

## 5. Adding a new player action (checklist)
1. Add a `Net.Action.<Name>` tag in `PTNetTags` (PTCore).
2. Add a rule to `ActionRules` in `DefaultGame.ini [/Script/PTCore.PTNetSettings]`.
3. Write `UFUNCTION(Server, Reliable)` on `APTPlayerController`. Start with `CheckRateLimit`, and send every failed
   check to `Reject`. Drop honest races quietly.
4. The result reaches clients as replicated state (RepNotify / fast array), a GameplayCue, or a Client RPC for private
   messages.
5. Test in PIE with the setup above: 3 clients, 150 ms, `p.NetShowCorrections 1`. Mash the key and check the throttled
   `RPC rejected` lines in the server log.

## 6. Staff debug commands (F17)
- Console command → `UFUNCTION(Exec)` on `APTPlayerController` → a Server RPC with its own `Net.Action.Debug.*` tag and
  rule. The server checks `CheckRateLimit`, then `CheckDebugPermission` (`PTStaff::HasPermission`, the only check).
  Without the permission the call is rejected as **Invalid**, because an honest client has no debug UI without the role.
- Every executed staff command writes one `Staff command:` line (player, role, command, arguments) in `LogPTGameplay`.
- The role is set by the server at login (`APTGameMode::PostLogin`), replicated `COND_OwnerOnly`, and never read from
  the client. Until the backend owns roles (M5), it comes from `DevStaffRole` or `-PTDevStaffRole=`. Both are ignored in
  Shipping. For PIE, create `Config/UserGame.ini` (git-ignored, per developer) with exactly these two lines
  (see the block below).
- **No indentation in `.ini` files.** UE only reads a section header when `[` is the first character of the line
  (`ConfigCacheIni.cpp`); an indented header is not a section, and every key under it is silently dropped. Copying
  the block from an indented Markdown list is the usual way to get this wrong: debug commands are then rejected
  with "no staff permission".

```ini
[/Script/PTCore.PTStaffSettings]
DevStaffRole=GOD
```
- Commands: `PTSetTrainerLevel <n>`, `PTDamageSelf <Power> <Type> [1]`, `PTHeal`,
  `PTBuff <Evasion|MoveSpeed> <Mult> <Seconds>` (details in `combate.md` §6). Each has its own `Net.Action.Debug.*` tag
  and rule; arguments outside `UPTCombatSettings`' debug limits are rejected as Invalid.
- Appearance commands (`aparencia.md`):
  - `PTDye <Head|Body|Legs|Feet|Skin> <PaletteIndex>`;
  - `PTWear <OutfitId>` / `PTUnwear <OutfitId>`;
  - `PTSetBody <BodyId>`;
  - `PTLook <Transform|Zone> <LookId|0>`.

  Tags `Net.Action.Debug.Dye`, `.Outfit`, `.Body` and `.Look`. They go through `APTPlayerState::TryApplyAppearance` as
  Staff (validated, ownership skipped); an unknown id or an index outside a palette is Invalid.
- Creature command (`criaturas.md` §7): `PTGiveCreature <SpeciesId> [Tier 0-3]`, tag `Net.Action.Debug.GiveCreature`. An
  unknown species, a tier outside 0-3 or a full team is Invalid. `PTListTeam` is local (it lists your own team).
- Wild creature commands (M2 S4, ADR-013):
  - `PTSpawnCreature <SpeciesId> [Count] [Leader]` (`Net.Action.Debug.SpawnCreature`): wild creatures in front of the
    trainer, Count 1..`DebugMaxSpawnCount`. They don't respawn. `Leader` = 1 spawns Leaders (ADR-019; normal wild ones
    are passive). An unknown species or a bad count is Invalid.
  - `PTDamageTarget <Power> [Type]` (`Net.Action.Debug.DamageTarget`): world damage (always hits) on your selected
    target. Without a living selected target it is Invalid.
- Player action `Net.Action.SelectBody` (the pick screen): once per session until login (M5); a second pick is Invalid.
- Partner commands (M2 S5): `PTDamagePartner <Power> [Type]` (`Net.Action.Debug.DamagePartner`, world damage on your own
  partner; without a living partner it is Invalid) and `PTHealTeam` (`Net.Action.Debug.HealTeam`).
- Player action `Net.Action.UseMove(Slot)` (M2 S6, ADR-016): Skills 1-6, the partner uses a move on the selected target.
  Rate limit 6 at once, then 3 per second. A refusal (no partner, no move, no or fainted target, hostility, MP, cooldown)
  is Invalid.
- Player action `Net.Action.TogglePartner` (M2 S5, ADR-015): release the lead conscious record or recall the partner.
  Rate limit 2 at once, then 1 per second. A refusal (no conscious creature, level too low, dead trainer) is Invalid.
- Player action `Net.Action.PartnerStay` (2026-10-09, `equipe.md` §6b): the partner that is out stays or follows
  again (a toggle on the server). No partner out is an honest request: a notice, never Invalid. Rate limit 3 at once,
  then 1 per second.
- Player action `Net.Action.SwapPartner(Slot)` (the party bar, `equipe.md` §2): release team slot Slot, recalling the
  partner first. A bad slot, a fainted record or the one already out is Invalid. The swap cooldown
  (`PartnerSwapCooldown`, none after a faint) is a game rule: a request during it is ignored and logged, never counted.
  Rate limit 3 at once, then 1 per second. The owner gets the active record's id (`APTPlayerState::ActiveInstanceId`,
  owner only) for the bar.
- Player action `Net.Action.SelectTarget` (ADR-013): the selected target. Rate limit 6 at once, then 4 per second. A
  dead, out-of-range or non-targetable choice is Invalid; null clears. Replicated to the owner only (it lives on the
  controller).
- Combat feedback reaches clients as replicated attributes (the bars), GameplayCues (floating numbers, "Miss") and the
  replicated `State.Dead` tag (death pose). No multicast RPC (ADR-006).

## Capture (M4; 2026-10-06)
- `Net.Action.Capture` (`ServerCapture(Body, BallInstanceId)`; Burst 3, 1/s): the checks are in `captura.md` §3. A
  living creature, a partner or an item that is no ball is Invalid; every other "no" is honest and consumes nothing.
- `Net.Action.Debug.ForceCapture` (staff): `PTForceCapture`.
- The fainted body's Loot goes through the existing `Net.Action.Interact`.

## Move shapes (M4; 2026-10-06)
- No new player action: `Net.Action.UseMove` now accepts a move that needs no target (a Self move, an Area around the
  creature) with nothing selected. The area, its victims and the hits are the server's; the mark on the ground is a cue.
- `Net.Action.Debug.EquipMove` (staff): `PTEquipMove`.

## Evolution (M4; 2026-10-06)
- `Net.Action.DialogueAction` (`ServerDialogueAction(Npc, Action)`; Burst 4, 2/s): an answer of a conversation asks something of the
  NPC spoken to; the trainer must stand by it and the NPC must do that (dialogo.md section 2).
- `Net.Action.Portal` (Burst 3, 1/s): a portal is used through `Net.Action.Interact`; what its own rule refuses
  (`PTPortal::Check`) is counted here (mundo.md section 17).
- `Net.Action.ShopBuy` / `Net.Action.ShopSell` (`ServerShopBuy(ItemId, Count)`, `ServerShopSell(ItemId, Count)`; Burst 4, 2/s each): the
  `PTStarter::Check` (equipe.md section 8). "Already has one" is an honest notice; everything else is Invalid.
- `Net.Action.Evolve` (`ServerEvolve(ItemInstanceId, CreatureInstanceId)`; Burst 3, 1/s): the checks are in
  `evolucao.md` §2. An item or a creature the caller doesn't have is Invalid; every other "no" is honest.

## Moves: equip, upgrade, refund (M4; 2026-10-06)
- `Net.Action.EquipMove` (Burst 6, 3/s), `Net.Action.UpgradeMove` (Burst 6, 3/s), `Net.Action.RefundMove` (Burst 3,
  1/s): the checks are in `golpes.md`. A creature that isn't the caller's, a move it doesn't know or a path that
  doesn't fit the level is Invalid; every other "no" is honest.
- `Net.Action.Debug.GiveMovePoints` (staff): `PTGiveMovePoints`.

## The loot window (M4; 2026-10-07)
- `Net.Action.TakeLoot` (`ServerTakeLoot(Body, ItemIds, bMoney, bAll)`; Burst 4, 2/s), `captura.md` §2. More than 32
  item ids, or a body out of reach (Range + ServerRangeTolerance), is Invalid. A body that is gone, emptied or being
  caught meanwhile is an honest race: the caller's window is closed, nothing is counted.
- The list goes to the looter alone (`ClientLootOffered`); what waits on a body is never replicated.

## Shiny and the creature index (M4; 2026-10-06)
- No new player action. `bShiny` replicates once with the creature (InitialOnly). The index (`UPTDexComponent`) is
  owner only. `Net.Action.Debug.ForceShiny` (staff): `PTForceShiny`.

## The creature depot (M4; 2026-10-06)
- `Net.Action.MoveCreature` (`ServerMoveCreature(CreatureInstanceId, bToDepot)`; Burst 8, 4/s): the checks are in
  `equipe.md` §5. A creature that isn't in the list the request names is Invalid; every other "no" is honest.

## Capabilities (F12; 2026-10-06)
- No player action yet. `Net.Action.Debug.CheckCapability` (staff): `PTCheckCapability <Name>`; a name that is no
  capability is Invalid.

## GM commands of M4, in one table (2026-10-06)
Every one is `UFUNCTION(Exec)` on `APTPlayerController` -> a `Server, Reliable` RPC with its own `Net.Action.Debug.*`
tag and rate rule -> `CheckDebugPermission` (`PTStaff::HasPermission`, the only check) -> one `Staff command:` line in
the log (`PTStaff::LogCommand`). A player without the role is rejected as Invalid: battery step 1.8 sends each of them
from a bot without the role and counts exactly one rejection per command (`StaffGateCommands` in `DefaultGame.ini`).

| What a GM does | Command | Tag |
|---|---|---|
| Spawn a wild creature (count, Leader) | `PTSpawnCreature <SpeciesId> [Count] [Leader 0/1]` | `Net.Action.Debug.SpawnCreature` |
| ...shiny | `PTForceShiny <0/1>` before `PTSpawnCreature` | `Net.Action.Debug.ForceShiny` |
| Give a creature (potential, shiny) | `PTGiveCreature <SpeciesId> [Tier 0-3] [Shiny 0/1]` | `Net.Action.Debug.GiveCreature` |
| Set the trainer level | `PTSetTrainerLevel <n>` | `Net.Action.Debug.SetTrainerLevel` |
| Heal the trainer / the whole team | `PTHeal` / `PTHealTeam` | `Net.Action.Debug.Heal` / `.HealTeam` |
| Force the capture's result | `PTForceCapture <0 roll / 1 succeed / 2 fail>` | `Net.Action.Debug.ForceCapture` |
| Hurt a target or the partner | `PTDamageTarget <Power> [Type]`, `PTDamagePartner <Power> [Type]`, `PTDamageSelf <Power> <Type>` | `.DamageTarget`, `.DamagePartner`, `.Damage` |
| Put a status on a target | `PTStatusTarget <Burn/Poison/Paralysis>` | `Net.Action.Debug.Status` |
| Give items, money, a mail; empty the containers | `PTGiveItem <ItemId> [Count]`, `PTGiveMoney <n>`, `PTSendMail <ItemId> [Count] [Money]`, `PTClearItems` | `.GiveItem`, `.GiveMoney`, `.SendMail`, `.ClearItems` |
| Give move upgrade points | `PTGiveMovePoints <TeamSlot> <Points>` | `Net.Action.Debug.GiveMovePoints` |
| Ask about a field capability here | `PTCheckCapability <Name>` | `Net.Action.Debug.CheckCapability` |

Not staff (they send the player's own validated actions, until the HUD has buttons for them): `PTUpgradeMove`,
`PTRefundMove`, `PTSetMove`, `PTStoreCreature`, `PTWithdrawCreature`, `PTListTeam`.
