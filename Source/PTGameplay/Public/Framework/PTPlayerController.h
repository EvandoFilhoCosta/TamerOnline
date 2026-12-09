// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/PTInteractionHandler.h"
#include "Items/PTItemTypes.h"
#include "Creatures/PTCapture.h"
#include "Creatures/PTEvolution.h"
#include "Creatures/PTGrowth.h"
#include "Creatures/PTCreatureDepot.h"
#include "Creatures/PTMoveUpgrades.h"
#include "Input/PTPressGesture.h"
#include "Social/PTSocial.h"
#include "Social/PTTrade.h"
#include "Economy/PTMarket.h"
#include "Social/PTGuild.h"
#include "PTPlayerController.generated.h"

class UAbilitySystemComponent;
class UInputAction;
class UNiagaraComponent;
struct FStreamableHandle;
class UInputMappingContext;
class UPTClickToMoveComponent;
class UPTFocusComponent;
class UPTInteractableComponent;
class UPTInputConfig;
class UPTServerRpcGuardComponent;
class UPTTargetSelectionComponent;
class UUserWidget;
struct FGameplayTag;
struct FInputActionValue;
struct FPTAppearance;
enum class ECommonInputType : uint8;
enum class EPTEmoteBody : uint8;

/** What happens to the emote wheel (emotes.md §2); the widget (PTUI UPTEmoteWheelWidget) listens. */
enum class EPTEmoteWheelEvent : uint8
{
	/** IA_Emote was held: show the wheel. */
	Opened,
	/** IA_Emote was released: play the pointed emote if there is one, else the wheel stays open. */
	Released,
	/** IA_Emote was pressed again while the wheel is open: play the pointed emote if there is one; it closes either way. */
	Confirm,
	/** IA_SwitchTarget while the wheel is open: the other page (trainer / creature). */
	NextPage,
	Closed,
};

DECLARE_MULTICAST_DELEGATE_OneParam(FPTEmoteWheelDelegate, EPTEmoteWheelEvent);

/** Who speaks in the ribbon at the top of the screen (screen 2.7 of the canvas): it picks the colour and the tag. */
enum class EPTAnnounceKind : uint8
{
	Server,
	Event,
	Maintenance,
	Staff,
	/** A player's megaphone of the region (ui.md 2.8): "Name: text", what a player wrote. */
	Player,
	/** The gold megaphone (the whole server). */
	PlayerGold,
	Count,
};

/** What a side notice is about (screen 2.7): it picks the colour of its mark. */
enum class EPTToastKind : uint8
{
	Info,
	Mail,
	Quest,
	Dex,
	Achievement,
};

/** A side notice: two short lines that leave by themselves. */
struct FPTToast
{
	EPTToastKind Kind = EPTToastKind::Info;
	FText Title;
	FText Body;
};
DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnToast, const FPTToast&);
DECLARE_MULTICAST_DELEGATE_TwoParams(FPTOnAnnouncement, EPTAnnounceKind, const FText& /*Message*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnItemResult, EPTItemResult);
DECLARE_MULTICAST_DELEGATE_TwoParams(FPTOnMoveChangeResult, EPTMoveChangeResult, int32 /*MoveId*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FPTOnCreatureMoveResult, EPTCreatureMoveResult, int32 /*SpeciesId*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FPTOnEvolveResult, EPTEvolveResult, int32 /*FromSpeciesId*/, int32 /*ToSpeciesId*/);
DECLARE_MULTICAST_DELEGATE_FourParams(FPTOnGrowthNotice, EPTGrowthNotice, int32 /*SpeciesId*/, int32 /*Step*/, int32 /*Missing*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FPTOnCaptureResult, EPTCaptureResult, int32 /*SpeciesId*/);
enum class EPTPartnerNotice : uint8;
enum class EPTPartnerOrder : uint8;
DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnPartnerNotice, EPTPartnerNotice);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FPTOnLootReceived, const TArray<FPTItemGrant>& /*Items*/, int64 /*Money*/, int32 /*MailedUnits*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnPanelShouldClose, const UObject* /*Panel*/);

/**
 * A list panel that takes the gamepad while it is open (the bag, the moves panel; controles.md): the right stick
 * (IA_SwitchTarget) up / down calls Move(-1 / +1) and left / right calls Side(-1 / +1); IA_Interact calls Activate.
 * Mouse and touch never go through this: they click or tap the lines.
 */
/**
 * The choice box (local; ui.md's dialogue): who speaks, what is said, and the answers the player may give. One at a
 * time; the screen is PTUI's UPTDialogueWidget. Game logic never waits on it: the pick calls back, and whatever
 * matters is then asked of the server.
 */
struct FPTDialogue
{
	FText Speaker;
	FText Body;
	TArray<FText> Options;
	/** The box also asks for a short text (a nickname): read it with GetDialogueText in the pick. */
	bool bAskText = false;
	FText TextHint;
	int32 TextMaxLen = 12;
	/** What the text starts as (the current nickname or name). */
	FString InitialText;
	/** An item whose picture shows before each answer (a shop's goods), by answer; 0 or missing = none. */
	TArray<int32> OptionItemIds;
};

struct FPTUiListHandler
{
	TFunction<void(int32)> Move;
	TFunction<void(int32)> Side;
	TFunction<void()> Activate;
	/** The shoulder buttons (LB -1, RB +1): the previous or next page (the bag's category tabs). */
	TFunction<void(int32)> Page;
};

/**
 * What the loot window shows (ui.md 2.5): what waits on one fainted body, as the server told this player, and what the
 * player marked. Lines are the items in order, then the money (when there is some) as the last line.
 */
struct FPTLootOffer
{
	TWeakObjectPtr<class APTCreatureCharacter> Body;
	TArray<FPTItemGrant> Items;
	int64 Money = 0;
	/** One flag per line. */
	TArray<bool> Marked;
	/** The line the gamepad is on. */
	int32 Highlight = 0;

	int32 NumLines() const { return Items.Num() + (Money > 0 ? 1 : 0); }
	bool IsMoneyLine(int32 Line) const { return Money > 0 && Line == Items.Num(); }
	bool AnyMarked() const { return Marked.Contains(true); }
};

/** Local: the server answered an interaction. Message is the handler's text for it (may be empty). */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FPTOnInteractionResult, UPTInteractableComponent* /*Interactable*/, EPTInteractionOutcome /*Outcome*/, const FText& /*Message*/);

/**
 * The player's input hub, UI hub and the home of the player's Server RPCs.
 * Input is bound here and forwarded to the pawn. Movement, zoom, the pointer (click-to-move / select) and the emote do
 * something for now; the other actions log to LogPTGameplay until their systems exist (ADR-002).
 * Every Server RPC starts with RpcGuard->CheckRateLimit(its Net.Action.* tag) and rejects bad calls through RpcGuard (ADR-003).
 */
UCLASS()
class PTGAMEPLAY_API APTPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	APTPlayerController();

	UPTInputConfig* GetInputConfig() const { return InputConfig; }
	UInputMappingContext* GetKeyboardContext() const { return KeyboardContext; }
	bool RemapKeyboard(int32 MappingIndex, FKey Key, bool bSave = true);
	FKey GetKeyboardKey(const UInputAction* Action) const;
	void RefreshKeyboardMappings();
	UPTClickToMoveComponent* GetClickToMove() const { return ClickToMove; }
	UPTFocusComponent* GetFocus() const { return Focus; }
	UPTTargetSelectionComponent* GetTargetSelection() const { return TargetSelection; }

	/** Local: asks the server to select Target (Net.Action.SelectTarget); null clears. Use UPTTargetSelectionComponent::RequestSelect. */
	void SendSelectTarget(AActor* Target, bool bProvoke = false);

	/** Local: the server's answer to an interaction (the HUD shows the message). */
	FPTOnInteractionResult OnInteractionResult;

	/**
	 * Test hook for the "modified client" check (Vol. 1 ch. 13): asks the server to use the farthest interactable in
	 * the world, skipping every client check. The server must refuse it and log it as Invalid. No-op in Shipping.
	 */
	UFUNCTION(Exec)
	void PTTestInteractFarthest();
	UPTServerRpcGuardComponent* GetRpcGuard() const { return RpcGuard; }

	/** Re-applies pt.Input.ForceTouch on this controller (lock or unlock the touch input type). */
	void ApplyForceTouch();

	// --- Staff debug commands (console). Each asks the server, which checks the staff role (F17). ---
	/** Sets your trainer level (clamped to the progression settings). */
	UFUNCTION(Exec)
	void PTSetTrainerLevel(int32 Level);

	/** Damages you with world damage of this power and type (e.g. Fire): it always hits for Power x type x variance (ADR-006). */
	UFUNCTION(Exec)
	void PTDamageSelf(float Power, const FString& Type, int32 bSpecial = 0);

	/** Refills your health and mana (not while dead). */
	UFUNCTION(Exec)
	void PTHeal();

	/** Multiplies Evasion or MoveSpeed for some seconds (Temporary layer). */
	UFUNCTION(Exec)
	void PTBuff(const FString& Attribute, float Multiplier, float Seconds);

	/** Sets one color: Region is Head, Body, Legs, Feet (dye palette) or Skin (skin palette). */
	UFUNCTION(Exec)
	void PTDye(const FString& Region, int32 PaletteIndex);

	/** Wears an outfit by id, taking off any outfit that shares a slot with it. Skips the ownership check (staff). */
	UFUNCTION(Exec)
	void PTWear(int32 OutfitId);

	/** Takes an outfit off by id. */
	UFUNCTION(Exec)
	void PTUnwear(int32 OutfitId);

	/** Changes the body, keeping the colors and the outfits made for it. */
	UFUNCTION(Exec)
	void PTSetBody(int32 BodyId);
	/** A part of your body from the part catalog: PTSetPart Hair 1 (0 takes it off). Types: Head, Hair, Eyes, Brows, Underwear. */
	UFUNCTION(Exec)
	void PTSetPart(const FString& Type, int32 PartId);
	/** A colour of your body: PTSetPartColor Hair 3, PTSetPartColor Eyes 1 (an index of the palette). */
	UFUNCTION(Exec)
	void PTSetPartColor(const FString& Which, int32 Index);
	/** A body slider, 0 to 255 (128 is neutral): PTSetSlider 0 255 makes you tall. */
	UFUNCTION(Exec)
	void PTSetSlider(int32 Slider, int32 Value);

	/** Sets (LookId) or clears (0) a look on the Transform or Zone layer. */
	UFUNCTION(Exec)
	void PTLook(const FString& Layer, int32 LookId);

	/**
	 * Adds a creature of this species to your team (F5 record, Origin Debug). PotentialTier 0-3 = Regular..Perfect on
	 * every stat; Shiny 1 = a shiny one.
	 */
	UFUNCTION(Exec)
	void PTGiveCreature(int32 SpeciesId, int32 PotentialTier = 0, int32 Shiny = 0);

	/** Local: lists your team's records in the log (only the owner receives them). */
	UFUNCTION(Exec)
	void PTListTeam();

	/** The player's own partner request, as the key: 0 releases or recalls the lead, 1-6 swaps to that team slot (for
	 * pictures with nobody at the keyboard, -PTWorldExec). Not a staff command: the server checks it like the key. */
	UFUNCTION(Exec)
	void PTSendOut(int32 TeamSlot = 0);

	/** The player's own ride request, as the key (Net.Action.Mount): for pictures with nobody at the keyboard. Not a
	 * staff command: the server checks it like the key. */
	UFUNCTION(Exec)
	void PTMount();

	/** The third-person camera (APTTrainerCharacter::SetThirdPersonCamera; IA_ToggleCamera switches it): 1 on, 0 back to
	 * the game camera. Only this machine's view changes (nothing is asked of the server); -PTThirdPerson starts with it.
	 * While it is on, the right (or middle) mouse button held and dragged turns the camera; a right click still interacts. */
	UFUNCTION(Exec)
	void PTThirdPerson(int32 On = 1);

	/** Spawns Count (1..DebugMaxSpawnCount) wild creatures of a species in front of your trainer. They don't respawn.
	 * Normal ones are Passive (they fight only when attacked). Variant: 1 = Leader, 2 = mini-boss, 3 = Shadow captain
	 * (all Aggressive, ADR-019). */
	UFUNCTION(Exec)
	void PTSpawnCreature(int32 SpeciesId, int32 Count = 1, int32 Variant = 0);

	/** World damage (always hits) on your selected target. Type is a Type.* leaf name (Normal, Fire...). */
	UFUNCTION(Exec)
	void PTDamageTarget(float Power, const FString& Type = TEXT("Normal"));

	/** World damage (always hits) on your own partner: tests its faint (M2 S5). */
	UFUNCTION(Exec)
	void PTDamagePartner(float Power, const FString& Type = TEXT("Normal"));

	/** Restores every record of your team (HP and MP), so fainted ones can come out again (M2 S5). */
	UFUNCTION(Exec)
	void PTHealTeam();

	/** Gives you Count of an item id (items.csv); what doesn't fit in the bag is handled by the grant rules (M3). */
	UFUNCTION(Exec)
	void PTGiveItem(int32 ItemId, int32 Count = 1);

	/** Adds Amount to your wallet (M3). */
	UFUNCTION(Exec)
	void PTGiveMoney(int64 Amount);

	/** Sets your wallet to exactly Amount (0 or more; the battery's fixtures). */
	UFUNCTION(Exec)
	void PTSetMoney(int64 Amount);
	/** Adds trainer experience (levels go up as it pays for them). */
	UFUNCTION(Exec)
	void PTGiveXp(int64 Amount);
	/**
	 * A dungeon run of UPTDungeonSettings with its room where you stand: PTDungeon Test. With 1 after the name you leave
	 * the run; with 2 the creatures of the wave that is out faint (world damage), to walk through a run quickly. A third
	 * number is the difficulty, from 1: PTDungeon Test 0 3.
	 */
	UFUNCTION(Exec)
	void PTDungeon(const FString& DungeonId, int32 Mode = 0, int32 Difficulty = 1);
	/** Direct control of your creature on (1) or off (0): the trainer hides in it and your movement steers it (masmorras.md). */
	UFUNCTION(Exec)
	void PTDirectControl(int32 On = 1);
	/**
	 * Starts the fight with a trainer of UPTTrainerSettings where you stand, as its NPC would: PTTrainerFight Test.
	 * With 1 after the name the win is forgotten first, so it can be fought again: PTTrainerFight Test 1.
	 * With 2 the creature the trainer has out against you faints (world damage), to walk through a fight quickly.
	 */
	UFUNCTION(Exec)
	void PTTrainerFight(const FString& TrainerId, int32 Mode = 0);
	/** Tells your quests that something happened, as the game would: PTQuestEvent Defeat 16 3, PTQuestEvent Talk Professor. */
	UFUNCTION(Exec)
	void PTQuestEvent(const FString& Goal, const FString& Target, int32 Amount = 1);
	/** A ribbon on every player's screen. Kind: 0 server, 1 event, 2 maintenance, 3 staff. Quote the message. */
	UFUNCTION(Exec)
	void PTAnnounce(int32 Kind, const FString& Message);

	// --- Notices (screen 2.7 of the canvas; PTUI UPTAlertsWidget draws them) ---
	/** The longest announcement the server passes on (characters). */
	static constexpr int32 MaxAnnouncementLength = 200;
	/** What the server makes of a staff announcement (pure): trimmed, one line, cut at the maximum; empty = refused. */
	static FString CleanAnnouncement(const FString& Message);
	/** Local: a side notice for this player. */
	void PushToast(EPTToastKind Kind, const FText& Title, const FText& Body);
	FPTOnToast OnToast;
	FPTOnAnnouncement OnAnnouncement;
	/** Server: the ribbon (Kind is an EPTAnnounceKind). The text is what a staff member wrote: shown as it is. */
	UFUNCTION(Client, Reliable)
	void ClientAnnounce(uint8 Kind, const FString& Message);
	/** Server: an Ancient boss fell (Step of the twelve): its island appeared for everyone (the ribbon, in the player's language). */
	UFUNCTION(Client, Reliable)
	void ClientAncientFallen(uint8 Step, int32 SpeciesId);
	/** Server: this player helped bring down the Ancient of Step: its title and Xp (the items come through GrantItem). */
	UFUNCTION(Client, Reliable)
	void ClientAncientReward(uint8 Step, int64 Xp);

	// --- Items (M3, ADR-021, docs/gdd/itens.md) ---
	/** IA_Dex, a tap: the creature index panel (PTUI UPTDexWidget) opens or closes. */
	FSimpleMulticastDelegate OnDexToggle;
	/** The Start menu's Quests or Achievements: the quest journal (PTUI UPTQuestJournalWidget) on a filter (0 all, 1 main, 2 side, 3 achievements). */
	TMulticastDelegate<void(int32)> OnQuestJournal;
	FSimpleMulticastDelegate OnSeasonPass;

	UFUNCTION(Server, Reliable)
	void ServerPassClaim(FName SeasonId, int32 Level);

	UFUNCTION(Client, Reliable)
	void ClientPassClaimResult(bool bSuccess);
	/** IA_Dex, a tap with a creature selected or in focus: the quick scan window (ui.md 5.2) for it (PTUI UPTDexScanWidget). */
	FSimpleMulticastDelegate OnDexScan;
	/** The creature the scan window shows: the selected one, else the one the last scan was about (local). */
	class APTCreatureCharacter* GetScanSubject() const;
	/**
	 * IA_Dex held for MapHoldSeconds (ADR-025, the user's answer of 2026-10-09): the map. Nothing listens until the
	 * map exists (M6/M7); the map is also a tile of the Start menu.
	 */
	FSimpleMulticastDelegate OnMapRequested;
	/** IA_Menu (Esc, Start): the menu. The bag is one of its tiles on the gamepad (the user's answer of 2026-10-22). */
	FSimpleMulticastDelegate OnMenuRequested;
	/** Pure panel rule: Side panels replace Side panels; a Full panel and every other panel replace one another. */
	static bool ShouldClosePanel(FName OpenGroup, FName OpeningGroup);
	/** Pure IA_Menu rule: Esc opens Start only when there is no panel to close first. */
	static bool ShouldOpenMenu(bool bHasOpenPanel) { return !bHasOpenPanel; }
	/** Local: registers an opened panel and asks panels excluded by the rule to close. */
	void NotifyPanelOpened(const UObject* Panel, FName Group);
	/** Local: removes a closed panel from the registry. */
	void NotifyPanelClosed(const UObject* Panel);
	/** Local: every panel listens and closes only when Panel is itself. */
	FPTOnPanelShouldClose OnPanelShouldClose;

	/** The layers of the widgets built in code: the HUD's extras, and the boxes that must be in front of them. */
	static constexpr int32 HudLayer = 20;
	static constexpr int32 FrontLayer = 60;
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (ClampMin = "0.1"))
	float MapHoldSeconds = 0.4f;
	/**
	 * Gamepad (ADR-025): the team slot the party bar's cursor is on (INDEX_NONE until the D-pad moves it). IA_TeamPrevious
	 * / IA_TeamNext move it (a fainted creature stays in the sequence); IA_TogglePartner then swaps to that slot.
	 */
	int32 GetPartyCursor() const { return PartyCursor; }
	FSimpleMulticastDelegate OnPartyCursorChanged;

	/** What the partner that is out is doing (owner only; the party bar shows it): follow, stay or attack. */
	EPTPartnerOrder GetPartnerOrder() const { return static_cast<EPTPartnerOrder>(PartnerOrder); }
	/** Server: the partner's brain reports it. */
	void SetPartnerOrder(EPTPartnerOrder Order);
	FSimpleMulticastDelegate OnPartnerOrderChanged;
	/** IA_Moves: the moves panel (PTUI UPTMovesWidget) opens or closes. */
	FSimpleMulticastDelegate OnMovesToggle;
	/** Local: a list panel (Panel) opened and takes the gamepad (the last one opened wins). */
	void PushUiList(const UObject* Panel, FPTUiListHandler Handler);
	/** Local: that list panel closed. */
	void PopUiList(const UObject* Panel);
	/** Local: whether any live list panel currently owns the gamepad. */
	bool HasUiList() const { return GetUiList() != nullptr; }
	/** Local: the player is on the gamepad right now (CommonInput). */
	bool IsUsingGamepad() const;
	/**
	 * Server, the connection ended: a trainer in combat is not taken out of the world at once (pure;
	 * PT.Gameplay.Framework.CombatLogout). Its body stays for UPTCombatSettings::CombatLogoutLingerSeconds.
	 */
	static bool ShouldLingerOnLogout(bool bInCombat, bool bDead, float StaySeconds);
	/** The tag of the body a character left behind in combat (the game mode removes it when that character comes back). */
	static FName MakeLingerTag(const FGuid& CharacterId);
	virtual void PawnLeavingGame() override;
	/** The server sent this player away: the reason is kept for the screen the player lands on (UPTSessionNotice). */
	virtual void ClientWasKicked_Implementation(const FText& KickReason) override;
	/**
	 * The gamepad's contextual face button (pure; PT.Gameplay.Interaction.FaceButton): the button of ContextSlot
	 * interacts instead of commanding its move while something usable is in focus and the trainer is out of combat.
	 */
	static bool ShouldFaceButtonInteract(bool bGamepad, int32 Slot, int32 ContextSlot, bool bHasInteractable, bool bInCombat);
	/** IA_Bag: the bag panel (PTUI UPTBagWidget) opens or closes. */
	FSimpleMulticastDelegate OnBagToggle;
	/** Local: the Start menu asks for the opaque, full-screen presentation of the bag. */
	FSimpleMulticastDelegate OnBagFullToggle;
	/** Owner: the server's answer to a request that could not happen as asked (a full container...), or Ok. */
	FPTOnItemResult OnItemResult;
	/** Local: asks the server to move an item of yours (Net.Action.MoveItem). Count 0 = the whole stack. */
	void RequestMoveItem(const FGuid& InstanceId, const FPTItemLocation& Destination, int32 Count = 0);
	/** Local: asks the server to use an item of the bag on the active creature (Net.Action.UseItem). */
	void RequestUseItem(const FGuid& InstanceId);
	/** Local: asks the server to give a creature of yours a nickname, or none when empty (Net.Action.RenameCreature). */
	void RequestRenameCreature(const FGuid& InstanceId, const FString& Nickname);
	/** Local: asks the server to throw away Count units of an item of yours (Net.Action.DiscardItem). */
	void RequestDiscardItem(const FGuid& InstanceId, int32 Count);
	/**
	 * Local, with the mouse (ADR-033: the potion with a cursor, from the bag only): the next click on the world uses
	 * this item on the creature clicked, if it is the active one; any other click (or Esc) puts it away.
	 */
	void BeginItemAim(const FGuid& InstanceId);
	/** Local (the bag): the ball key throws this kind from now on, if the player carries it. */
	void SelectBallKind(int32 BallItemId);
	/** Local (the bag's "Throw"): this kind, then the ball's aim (or a throw at the focused body without a mouse). */
	void ThrowBallKind(int32 BallItemId);
	void CancelItemAim();
	bool IsAimingItem() const { return AimItem.IsValid(); }
	/**
	 * Local: the item IA_QuickItem would use now, or an invalid id: the first usable item of the bag and its backpacks
	 * that restores what the partner is missing (Health first), else the first usable one (the server answers).
	 */
	FGuid FindQuickItem() const;

	/** How many quick items the HUD draws: the ball, then UPTHudSettings::QuickItemIds, up to four (screen 2.1). */
	static constexpr int32 NumQuickSlots = 4;
	/**
	 * Pure: the quick item a move key uses now that only EquippedSlots moves are in play (the user, 2026-10-21): the first
	 * key after the moves is the third quick item, the next the fourth. INDEX_NONE for a move's own key.
	 */
	static int32 QuickSlotOfSkill(int32 SkillSlot, int32 EquippedSlots);
	/** Local: the item id quick slot QuickIndex (1 to 3) uses now: the character's choice, else the project's default. */
	int32 GetQuickItemId(int32 QuickIndex) const;
	/** Local: asks for the next choice of that quick slot (PTQuickItems::Next over what the character carries). */
	void CycleQuickItem(int32 QuickIndex);
	/** Local: asks the server to put a carried usable item in quick slot 1 to 3 (Net.Action.SetQuickItem). */
	void RequestSetQuickItem(int32 QuickIndex, int32 ItemId);
	/** Local: a click on a slot of the move bar; the same as that slot's key (IA_Skill, slots from 0). */
	void UseSkillSlot(int32 Slot);
	/** Local: uses a quick item of the HUD: 0 throws (or aims) the ball, 1 is IA_QuickItem, the others their item id. */
	void UseQuickItem(int32 QuickIndex);
	/** Local: the first stack of ItemId in the bag or its backpacks (an invalid id when there is none). */
	FGuid FindCarriedItem(int32 ItemId) const;
	/** Local: asks the server for a system mail's contents (Net.Action.ClaimMail). */
	void RequestClaimMail(const FGuid& MailId);

	/** Puts a status effect (Burn, Poison, Paralysis) on your selected target, or on your partner if nothing is selected (M4). */
	UFUNCTION(Exec)
	void PTStatusTarget(const FString& Status);

	/** Empties your bag, depot and mail (M4; a clean start for a test). */
	UFUNCTION(Exec)
	void PTClearItems();

	/**
	 * Owner: the loot of a creature this player owned the defeat of (M4, UPTLootSubsystem): what was granted, the money,
	 * and how many units went to the mail because the bag was full. The HUD says it as it is.
	 */
	FPTOnLootReceived OnLootReceived;
	/** Server: tells this player what it looted. */
	UFUNCTION(Client, Reliable)
	void ClientLootReceived(const TArray<FPTItemGrant>& Items, int64 Money, int32 MailedUnits);

	// --- The loot window (ui.md 2.5; the view is PTUI UPTLootWindowWidget) ---
	/** Owner: the loot window opened, changed (a mark, the highlight, what is left) or closed. */
	FSimpleMulticastDelegate OnLootOfferChanged;
	/** Local: what the loot window shows, or null while it is closed. */
	const FPTLootOffer* GetLootOffer() const { return bLootOfferOpen ? &LootOffer : nullptr; }
	/** Local: marks or unmarks a line of the open window. */
	void ToggleLootMark(int32 Line);
	/** Local: moves the gamepad's line up (-1) or down (+1), wrapping. */
	void MoveLootHighlight(int32 Delta);
	/** Local: asks the server for everything (bAll) or for the marked lines (Net.Action.TakeLoot). */
	void RequestTakeLoot(bool bAll);
	/** Local: closes the window; what waits on the body stays there. */
	void CloseLootOffer();
	/** Local: closes the window when its body is gone, has nothing left or is out of reach. */
	void ValidateLootOffer();
	/** Server: tells this player what waits on Body (its Loot interaction, or what a take left). Empty = nothing left. */
	UFUNCTION(Client, Reliable)
	void ClientLootOffered(class APTCreatureCharacter* Body, const TArray<FPTItemGrant>& Items, int64 Money);

	// --- Partner notices (equipe.md §2) ---
	/** Owner: why a release or a swap didn't happen (level too low, fainted, the swap cooldown). The HUD says it. */
	FPTOnPartnerNotice OnPartnerNotice;
	/** The first line PTListTeam writes (pure): it says whose team it is. */
	static FString DescribeTeamHeader(const FString& PlayerName, int32 Creatures);

	/**
	 * Server: what happened in a trainer fight (EPTTrainerNotice; treinadores.md): it began, was won (with what it
	 * paid), was lost, or was refused for a reason an honest player can meet. Shown as a side notice.
	 */
	UFUNCTION(Client, Reliable)
	void ClientTrainerNotice(uint8 Notice, FName TrainerId, int64 Xp, int32 ItemId, int32 ItemCount);
	/** The notice's two lines (pure, so the test reads them). */
	static void MakeTrainerNotice(uint8 Notice, FName TrainerId, int64 Xp, int32 ItemCount, FText& OutTitle, FText& OutBody);
	/** The last trainer notice this client got, or -1 (the battery reads it). */
	int32 GetLastTrainerNotice() const { return LastTrainerNotice; }

	/**
	 * Server: direct control on or off (masmorras.md). On: the creature that is out (the first able one is released
	 * when none is) is led by the player and the trainer hides in it. Off, or when that creature leaves: the trainer
	 * comes back where it stood. False when it can't be turned on (no creature able to fight, a fainted trainer).
	 */
	bool SetDirectControl(bool bOn);
	/** The trainer remains the character/ASC avatar while the controlled pawn is its creature. */
	class APTTrainerCharacter* GetTrainerBody() const;
	virtual void AutoManageActiveCameraTarget(AActor* SuggestedTarget) override;
	/** Server: direct control was asked for and not turned off (it survives a swap: the next creature out is steered). */
	bool WantsDirectControl() const { return bDirectControlWanted; }
	void KeepDirectControlWish() { bDirectControlWanted = true; }
	/** Server: a creature of this player just came out: if direct control is on, the trainer hides in it. */
	void HandlePartnerReleased();
	/** Local: the Move action's value as if a device gave it (X right, Y forward; the dev walk of -PTWorldWalkTo uses it). */
	/** The Interact key, as if pressed (dev pictures: -PTWorldInteract). */
	void InjectInteract() { HandleInteract(); }
	void InjectMoveInput(const FVector2D& Input);
	/**
	 * Local: while a creature is steered, points it along Direction (world; zero = stop) and answers true; false when
	 * nothing is steered (the caller then moves the trainer itself). Click-to-move walks through here.
	 */
	bool SteerDirection(const FVector& Direction);
	/** Owner and server: the creature this player steers, or null. */
	class APTCreatureCharacter* GetSteeredCreature() const;
	/**
	 * Should the client tell the server its direction now (pure)? When it starts or stops, when it turned by more than
	 * TurnDegrees, and every RepeatSeconds while it lasts (the server stops a creature whose direction grows old).
	 */
	static bool ShouldSendDirectMove(const FVector& LastSent, const FVector& Now, float SecondsSinceSent, float TurnDegrees, float RepeatSeconds);

	/**
	 * Server: what happened in a dungeon run (EPTDungeonNotice; masmorras.md): a wave came (Wave of Waves), the run was
	 * cleared (with what it paid) or lost, or it could not start. Shown as a side notice.
	 */
	UFUNCTION(Client, Reliable)
	void ClientDungeonNotice(uint8 Notice, FName DungeonId, int32 Wave, int32 Waves, int64 Xp, int32 ItemCount);

	/** Server -> owning client: the mark on the room of the next dungeon wave appears there, or goes (cosmetic, local). */
	UFUNCTION(Client, Reliable)
	void ClientDungeonRoom(FVector_NetQuantize Location, bool bShow);

	/** The local mark on the next dungeon room, or null. */
	const UNiagaraComponent* GetDungeonRoomMarker() const { return DungeonRoomMarker; }
	/** The notice's two lines (pure, so the test reads them). */
	static void MakeDungeonNotice(uint8 Notice, FName DungeonId, int32 Wave, int32 Waves, int64 Xp, int32 ItemCount, FText& OutTitle, FText& OutBody);
	/** The last dungeon notice this client got, or -1 (the battery reads it). */
	int32 GetLastDungeonNotice() const { return LastDungeonNotice; }

	/** Server: this player's trainer fainted; it lost XpLost experience and comes back in RespawnSeconds (ui.md 5.8). */
	UFUNCTION(Client, Reliable)
	void ClientTrainerFainted(int64 XpLost, float RespawnSeconds);
	DECLARE_MULTICAST_DELEGATE_TwoParams(FPTOnTrainerFainted, int64 /*XpLost*/, float /*RespawnSeconds*/);
	/** Local: the faint card listens. */
	FPTOnTrainerFainted OnTrainerFainted;

private:
	int32 LastTrainerNotice = INDEX_NONE;
	int32 LastDungeonNotice = INDEX_NONE;

	TWeakObjectPtr<class APTCreatureCharacter> ScanSubject;

	/** The bag item the next world click uses (BeginItemAim), or none. */
	FGuid AimItem;

	/** A held move (charge): the slot being held on this machine, and on the server when the hold began. */
	int32 ChargingSlot = INDEX_NONE;
	int32 ServerChargeSlot = INDEX_NONE;
	double ServerChargeStart = 0.0;
	void HandleSkillReleased(int32 Slot);

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> DungeonRoomMarker;
	TSharedPtr<FStreamableHandle> DungeonRoomMarkerLoad;
	UPROPERTY(ReplicatedUsing = OnRep_TrainerBody)
	TObjectPtr<class APTTrainerCharacter> TrainerBody;
	UFUNCTION()
	void OnRep_TrainerBody();
	UPROPERTY(Transient)
	TObjectPtr<class APTPartnerAIController> DirectControlBrain;
	bool bDirectControlWanted = false;
	/** Local, third person: a right click waiting for its release (a click interacts, a drag only turned the camera). */
	bool bPointerInteractPending = false;
	bool bPointerInteractReplay = false;
	float PointerInteractDrag = 0.f;
	double PointerInteractAt = 0.0;
	/** Local: the last direction told to the server while steering, and when. */
	FVector LastDirectMove = FVector::ZeroVector;
	double LastDirectMoveTime = 0.0;
	void SendDirectMove(const FVector& Direction);

public:

	/** Server: tells this player (Notice is an EPTPartnerNotice). */
	UFUNCTION(Client, Reliable)
	void ClientPartnerNotice(uint8 Notice);

	// --- The choice box (local) ---
	/** Local: shows Dialogue; OnPick gets the index of the answer (the box closes first). Replaces an open one. */
	void OpenDialogue(const FPTDialogue& InDialogue, TFunction<void(int32)> OnPick);
	/** The open box closes by itself once the trainer walked this far from where it opened (pure; 0 turns it off). */
	static bool ShouldCloseDialogue(float DistanceWalked, float MaxDistance);
	void CloseDialogue();
	void PickDialogueOption(int32 Index);
	/** The open dialogue, or null. */
	const FPTDialogue* GetDialogue() const { return bDialogueOpen ? &Dialogue : nullptr; }
	/** The text typed in the box that asked for one (kept until the next box opens). */
	const FString& GetDialogueText() const { return DialogueText; }
	void SetDialogueText(const FString& Text) { DialogueText = Text; }
	FSimpleMulticastDelegate OnDialogueChanged;

	// --- Conversations as data (dialogo.md) ---
	/** Owner: the NPC opened its conversation (APTNpcActor::DialogueId). */
	UFUNCTION(Client, Reliable)
	void ClientStartDialogue(AActor* Npc, FName DialogueId, FName NodeId);
	/**
	 * Net.Action.DialogueAction: an answer asks Action of the NPC spoken to. The server checks that the player stands by
	 * it and that this NPC does that (APTNpcActor::ServerRunAction); anything else is Invalid.
	 */
	UFUNCTION(Server, Reliable)
	void ServerDialogueAction(AActor* Npc, FName Action);
	/** Server: tells this player which first creature the rival took (0 = none yet). */
	void ServerAskRival();
	UFUNCTION(Client, Reliable)
	void ClientRivalLine(int32 RivalSpeciesId);
	/** The species a rival flag names ("rival_7" -> 7), 0 when none of the flags is one (pure). */
	static int32 RivalSpeciesOf(const TSet<FName>& Flags);

	// --- Portals (mundo.md section 17) ---
	/** Server (called by the portal the player used through Interact): PTPortal::Check, then the trainer is placed. */
	bool ServerUsePortal(class APTPortal& Portal);

	// --- The first creature (equipe.md section 8) ---
	/** Server (called by the NPC that offers starters): remembers where, and offers them if this character may choose. */
	void ServerOfferStarter(AActor* Source);
	UFUNCTION(Client, Reliable)
	void ClientOfferStarter();
	/**
	 * Net.Action.ChooseStarter: PTStarter::Check (one of the offered species, never chosen, no creature owned, still at
	 * the one who offered, the trainer's level, the nickname). A character that already has its creature gets an honest
	 * notice; everything else an honest player can't ask is Invalid.
	 */
	UFUNCTION(Server, Reliable)
	void ServerChooseStarter(int32 SpeciesId, const FString& Nickname);
	UFUNCTION(Client, Reliable)
	void ClientStarterResult(int32 SpeciesId, int32 RivalSpeciesId);
	/** Local: the game's language from now on ("pt-BR", "en"); remembered on this machine. PTLanguage en */
	UFUNCTION(Exec)
	void PTLanguage(const FString& Culture);
	/** The same request by hand, with an optional nickname (until the box has a text field): PTChooseStarter 4 Flame. */
	UFUNCTION(Exec)
	void PTChooseStarter(int32 SpeciesId, const FString& Nickname);

	// --- NPC shops (itens.md "Shops") ---
	/** Server (called by the shopkeeper): remembers the counter and the shop, and opens it for this player. */
	void ServerOpenShop(AActor* Counter, FName ShopId);
	UFUNCTION(Client, Reliable)
	void ClientOpenShop(FName ShopId);
	/**
	 * Net.Action.ShopBuy / ShopSell: PTShop::CheckBuy / CheckSell on the shop the server opened for this player. The
	 * money leaves the wallet before the items arrive (what does not fit the bag goes to the mail); a sale removes the
	 * units from the bag and its backpacks before the wallet is paid. Honest refusals are answered; the rest is Invalid.
	 */
	UFUNCTION(Server, Reliable)
	void ServerShopBuy(int32 ItemId, int32 Count);
	UFUNCTION(Server, Reliable)
	void ServerShopSell(int32 ItemId, int32 Count);
	/** Owner: Result is an EPTShopResult; bBought false = a sale; Balance is the wallet after the order. */
	UFUNCTION(Client, Reliable)
	void ClientShopResult(uint8 Result, bool bBought, int32 ItemId, int32 Count, int64 Total, int64 Balance);
	/** The items of one page of a shop and whether there are more (pure; PT.Gameplay.Dialogue.Data). */
	static TArray<int32> ShopPage(const TArray<int32>& Items, int32 Page, int32 PerPage, bool& bOutMore);
	/** Units of an item the character carries (the bag and its backpacks; not the depot, not the mail). */
	static int32 CountCarried(const TArray<struct FPTItemInstance>& Items, int32 ItemId);

	// --- Capture (M4, Vol. 2 ch. 11, docs/gdd/captura.md) ---
	/** Owner: how a throw ended, or why nothing was thrown, and the species (0 = none). The HUD says it. */
	FPTOnCaptureResult OnCaptureResult;

	// --- The ball's aim (mouse only; captura.md 9) ---
	/** What a click means while the ball is aimed. */
	enum class EAimClick : uint8 { Throw, TooFar, Cancel };
	/** Pure: a click on a fainted body in reach throws; on one too far says so; anywhere else puts the ball away. */
	static EAimClick ResolveAimClick(bool bFaintedBody, bool bBallOnIt, float Distance, float Range);
	/** Pure: the ball key aims only with the mouse and only when the option is on; otherwise it throws at once. */
	static bool ShouldAimBall(bool bOption, bool bGamepad, bool bMouseCursor);
	bool IsAimingBall() const { return bAimingBall; }
	/** Local: the aim was taken up or put away. */
	FSimpleMulticastDelegate OnBallAimChanged;
	/** Local: a click while aiming. True: the click was the aim's. */
	bool HandleAimClick(AActor* UnderCursor);
	/**
	 * Local (IA_ThrowBall: Q, Left Trigger, the touch "Ball" button): throws FindBall() at FindCaptureBody()
	 * (Net.Action.Capture). With no body or no ball nothing is sent and OnCaptureResult says why.
	 */
	void RequestCapture();
	/**
	 * Local: the fainted wild body a ball would go to, within CaptureRange: the focused one (ADR-008), else the nearest
	 * one this player may use, else the nearest (the server then answers "not yours yet").
	 */
	class APTCreatureCharacter* FindCaptureBody() const;
	/** Local: a ball of the selected kind (GetSelectedBallKind), the first in the order the bag shows them, or an invalid id. */
	FGuid FindBall() const;

	/** Local: the kinds of ball (item ids, ascending) in the bag and its backpacks. */
	TArray<int32> GetOwnedBallKinds() const;
	/** Local: the kind IA_ThrowBall throws (PTCapture::PickBallKind), or 0 with no ball; and how many of it. */
	int32 GetSelectedBallKind() const;
	int32 CountBallsOfKind(int32 ItemId) const;
	/** Local (IA_CycleBall): the next kind the player carries. */
	void CycleBall();
	FSimpleMulticastDelegate OnSelectedBallChanged;

	/** Local: the account screens were asked for (the command PTLogin). The login widget listens. */
	FSimpleMulticastDelegate OnLoginScreenRequested;
	/**
	 * Local: the account screens (login, characters, creation) are open or closed; the login widget says so. The old
	 * body pick screen never shows under them: it took the keyboard from the creation screen (F13, F14 of 18/10).
	 */
	void SetAccountScreensOpen(bool bOpen);
	bool AreAccountScreensOpen() const { return bAccountScreensOpen; }
	/** Whether the body pick screen belongs on the view. */
	static bool WantsBodySelectScreen(bool bHasPlayerState, bool bBodyChosen, bool bHasClass, bool bAccountScreensOpen);
	/** Opens or closes the account screens: login, world, characters (M5). */
	UFUNCTION(Exec)
	void PTLogin();
	/** Server: tells this player how its throw ended. */
	UFUNCTION(Client, Reliable)
	void ClientCaptureResult(EPTCaptureResult Result, int32 CapturedSpeciesId);

	/**
	 * Puts a move of the species' list in a slot (1-6) of your lead creature, whatever your level (M4, debug; the
	 * player's own way to choose its six moves comes with the move upgrades). A creature that is out is recalled first.
	 */
	UFUNCTION(Exec)
	void PTEquipMove(int32 MoveId, int32 Slot = 1);

	/**
	 * Asks the server whether your team may use a field capability (Ride, Surf, Fly, Cut, RockSmash, Headbutt, Dig,
	 * Teleport, Dive) where you stand: the species' data and the zone's rules (F12, debug). The answer comes to the log.
	 */
	UFUNCTION(Exec)
	void PTCheckCapability(const FString& Capability);

	/** The wild creatures you spawn with PTSpawnCreature are shiny (1) or not (0) (M4, debug). */
	UFUNCTION(Exec)
	void PTForceShiny(int32 On = 1);
	/** Sets the active partner's stored shiny flag and refreshes its body (1 = shiny, 0 = normal). */
	UFUNCTION(Exec)
	void PTShinyPartner(int32 On = 1);

	/** Your throws always succeed (1) or always fail (2); 0 = roll as usual (M4, debug). */
	UFUNCTION(Exec)
	void PTForceCapture(int32 Result = 1);

	// --- Move upgrades and the six equipped moves (M4, docs/gdd/golpes.md) ---
	/** Owner: how an upgrade, a refund or an equip request ended, and the move. The HUD says it. */
	FPTOnMoveChangeResult OnMoveChangeResult;
	/** Local: one more upgrade for a move of a creature of the team (Net.Action.UpgradeMove); Path where the level has a choice. */
	void RequestUpgradeMove(const FGuid& CreatureInstanceId, int32 MoveId, EPTMovePath Path = EPTMovePath::None);
	/** Local: undo all of a move's upgrades for money (Net.Action.RefundMove). */
	void RequestRefundMove(const FGuid& CreatureInstanceId, int32 MoveId);
	/** Local: put a move the creature knows in Slot (0-5); MoveId 0 empties the slot (Net.Action.EquipMove). */
	void RequestEquipMove(const FGuid& CreatureInstanceId, int32 Slot, int32 MoveId);
	/** Server: tells this player how its request ended. */
	UFUNCTION(Client, Reliable)
	void ClientMoveChangeResult(EPTMoveChangeResult Result, int32 MoveId);

	/**
	 * Until the creature panel exists (HUD): the same actions from the console. TeamSlot is the creature's place in
	 * the team (1-6); Path is A or B where the level has a choice.
	 */
	UFUNCTION(Exec)
	void PTUpgradeMove(int32 TeamSlot, int32 MoveId, const FString& Path = TEXT(""));
	UFUNCTION(Exec)
	void PTRefundMove(int32 TeamSlot, int32 MoveId);
	/** Puts MoveId in the creature's MoveSlot (1-6); 0 empties it. */
	UFUNCTION(Exec)
	void PTSetMove(int32 TeamSlot, int32 MoveSlot, int32 MoveId);

	/** The own character's guild in memory (no backend; the battery): PTSetGuild <id> <tag>; PTSetGuild none = out. */
	UFUNCTION(Exec)
	void PTSetGuild(const FString& GuildId, const FString& Tag = TEXT(""));

	/** Gives a creature of your team bonus move upgrade points, as a quest reward will (M4, debug). */
	UFUNCTION(Exec)
	void PTGiveMovePoints(int32 TeamSlot, int32 Points = 1);

	// --- The creature depot (M4, docs/gdd/equipe.md §5) ---
	/** Owner: how a store or withdraw request ended, and the species (0 = unknown). The HUD says it. */
	FPTOnCreatureMoveResult OnCreatureMoveResult;
	/**
	 * Local: asks the server to store a creature of the team in the creature depot (bToDepot) or to withdraw one
	 * (Net.Action.MoveCreature). Only at a depot point; the team always keeps one to six creatures.
	 */
	void RequestMoveCreature(const FGuid& CreatureInstanceId, bool bToDepot);
	/** Server: tells this player how its request ended. */
	UFUNCTION(Client, Reliable)
	void ClientCreatureMoveResult(EPTCreatureMoveResult Result, int32 MovedSpeciesId);
	/** The same from the console: the creature in TeamSlot (1-6) goes to the depot; the one in DepotSlot comes back. */
	UFUNCTION(Exec)
	void PTStoreCreature(int32 TeamSlot);
	UFUNCTION(Exec)
	void PTWithdrawCreature(int32 DepotSlot = 1);

	// --- Evolution (M4, Vol. 2 ch. 12.3, docs/gdd/evolucao.md) ---
	/** Owner: how an evolution request ended, and the species before and after (0 = unknown). The HUD says it. */
	FPTOnEvolveResult OnEvolveResult;
	/**
	 * Local: asks the server to evolve a creature of the team (Net.Action.Evolve) with an item of the bag (the bag's
	 * "evolve" line under a stone); an invalid item id = an evolution by trainer level alone. With no creature named
	 * the server picks: the one that is out if this evolves it, else the first of the team it evolves.
	 */
	void RequestEvolve(const FGuid& ItemInstanceId, const FGuid& CreatureInstanceId = FGuid());
	/** Server: tells this player how its evolution request ended. */
	UFUNCTION(Client, Reliable)
	void ClientEvolveResult(EPTEvolveResult Result, int32 FromSpeciesId, int32 ToSpeciesId);

	// --- Growth (ADR-033 section 3) ---
	/** Owner: the result of a growth request; the moves panel listens. */
	FPTOnGrowthNotice OnGrowthNotice;
	/** Local: asks the server to spend the right cubes on the creature's next growth step. */
	void RequestGrowCreature(const FGuid& InstanceId);
	UFUNCTION(Client, Reliable)
	void ClientGrowthNotice(uint8 Notice, int32 SpeciesId, int32 Step, int32 Missing);

	/** Sends yourself a system mail with Count of an item and Money (M3; tests rewards that arrive by mail). */
	UFUNCTION(Exec)
	void PTSendMail(int32 ItemId, int32 Count = 1, int64 Money = 0);

	/**
	 * Server: opens the item depot for this player at a depot point (an interactable asks for it). It stays open while
	 * the trainer is within UPTItemSettings::DepotAccessDistance of that point; every depot move checks it again.
	 */
	void ServerOpenDepot(AActor* DepotPoint, bool bForCreatures = false);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Owner and server: the depot can be used now. */
	bool IsDepotOpen() const { return bDepotOpen; }
	/** Owner and server: the depot was opened at a creature computer (its screen opens, not the bag; owner, 18/10). */
	bool IsCreatureDepot() const { return bDepotOpen && bCreatureDepot; }
	/** Owner and server: the item depot (the bag's depot pane) is open: a depot point that is not a creature computer. */
	bool IsItemDepotOpen() const { return bDepotOpen && !bCreatureDepot; }
	/** Local: open the moves panel on this creature of the team, out or in its ball (the creature screen; F12 of 18/10). */
	void OpenMovesFor(const FGuid& CreatureInstanceId) { MovesCreatureWanted = CreatureInstanceId; OnMovesToggle.Broadcast(); }
	/** Local: the creature the moves panel was asked to open on (once), or an invalid id. */
	FGuid TakeMovesCreatureWanted() { const FGuid Wanted = MovesCreatureWanted; MovesCreatureWanted.Invalidate(); return Wanted; }
	/** Local: seconds left before the next item use, and the whole wait (the quick slots draw it). */
	float GetItemCooldownLeft() const;
	float GetItemCooldownWhole() const { return ItemCooldownWhole; }
	FSimpleMulticastDelegate OnDepotOpenChanged;

	/** Local: the pick screen's choice. Asks the server (Net.Action.SelectBody). */
	void RequestSelectBody(uint8 BodyId);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void SetPawn(APawn* InPawn) override;
	virtual void OnRep_PlayerState() override;

	/** Diablo-style click-to-move and pointer selection (keyboard and mouse only). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UPTClickToMoveComponent> ClickToMove;

	/** The local player's focus: interaction now, creature targets from M2 (ADR-008). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UPTFocusComponent> Focus;

	/** The selected target (ADR-013): server-owned, replicated to this player only. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
	TObjectPtr<UPTTargetSelectionComponent> TargetSelection;

	/** Server side: rate limit and rejection log for this player's RPCs (ADR-003). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Network")
	TObjectPtr<UPTServerRpcGuardComponent> RpcGuard;

	/** Emote played by a tap of IA_Emote (index into the trainer's EmoteSet); holding opens the emote wheel. */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (ClampMin = "0"))
	int32 QuickEmoteIndex = 0;

	/** IA_Emote held this long (s) opens the emote wheel; released sooner, it is a tap (the quick emote). */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (ClampMin = "0.05"))
	float EmoteWheelHoldSeconds = 0.25f;

	/** Actions and mapping contexts. */
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UPTInputConfig> InputConfig;

	/** On-screen controls. Created on the local controller only; the widget shows itself only in touch mode. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> TouchControlsClass;

	/** The M/F pick screen (PTUI UPTBodySelectWidget). Shown on the local controller until the body is chosen. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> BodySelectClass;

	/** The interaction prompt and result text (PTUI UPTInteractionWidget). Created on the local controller. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> InteractionWidgetClass;

	/** The partner's move bar (PTUI UPTMoveBarWidget, M2 S6). Created on the local controller. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> MoveBarWidgetClass;

	/** The party bar (PTUI UPTPartyBarWidget, equipe.md): the team, click a slot to swap. Created on the local controller. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> PartyBarWidgetClass;

	/** The emote wheel (PTUI UPTEmoteWheelWidget, emotes.md §2). Created on the local controller. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> EmoteWheelWidgetClass;

	/** The creature index panel (PTUI UPTDexWidget, bestiary.md). Created on the local controller. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> DexWidgetClass;

	/** The loot window (PTUI UPTLootWindowWidget, ui.md 2.5). Created on the local controller. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> LootWindowWidgetClass;

	/** The moves panel (PTUI UPTMovesWidget, golpes.md). Created on the local controller. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> MovesWidgetClass;

	/** The bag panel (PTUI UPTBagWidget, itens.md). Created on the local controller. */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSoftClassPtr<UUserWidget> BagWidgetClass;

public:
	// --- The emote wheel (M2 S8, emotes.md §2): the controller owns the state, the widget shows it and picks ---
	FPTEmoteWheelDelegate OnEmoteWheel;
	bool IsEmoteWheelOpen() const { return bEmoteWheelOpen; }
	/** The move input while IA_Emote is held with the wheel open: it points at an emote instead of walking. */
	FVector2D GetEmoteWheelStick() const { return EmoteWheelStick; }
	void CloseEmoteWheel();

	// --- The quick items' wheel (ui.md 4.5, the gamepad only): held D-pad Right; the widget (PTUI UPTItemWheelWidget) shows it ---
	FPTEmoteWheelDelegate OnItemWheel;
	bool IsItemWheelOpen() const { return bItemWheelOpen; }
	/** The move input while the wheel is held open: it points at an item instead of walking. */
	FVector2D GetItemWheelStick() const { return ItemWheelStick; }
	void CloseItemWheel();
	/** Local: the usable items the character carries (bag and backpacks), one id each, in the bag's order. */
	TArray<int32> GetCarriedUsableItemIds() const;
	/** Local: asks the server to play emote Index of the trainer's or the active creature's set (Net.Action.Emote). */
	void RequestEmote(EPTEmoteBody Body, int32 Index);

	/** Local: asks the server to release team slot Slot (0-5), recalling the partner first (the party bar, F1-F6). */
	void RequestSwapPartner(int32 Slot);

private:
	void HandleInputMethodChanged(ECommonInputType NewInputType);
	void ApplyMappingContextFor(ECommonInputType InputType);
	/** Cursor visible only for keyboard and mouse; hidden for gamepad and touch (which also cancel click-to-move). */
	void ApplyCursorFor(ECommonInputType InputType);
	void CreateTouchControls();

	void HandleMove(const FInputActionValue& Value);
	void HandleMoveReleased();
	void HandleZoom(const FInputActionValue& Value);
	/** IA_Emote pressed: starts the hold that opens the wheel; with the wheel open, confirms and closes it. */
	void HandleEmotePressed();
	/** IA_Emote released: a tap plays the quick emote; after a hold, the wheel plays what is pointed at. */
	void HandleEmoteReleased();
	void OpenEmoteWheel();

	/** IA_Interact: uses the hovered (mouse) or focused interactable. */
	void HandleInteract();
	/**
	 * IA_SwitchTarget: the next creature, selected (ADR-013: creatures only). With the loot window open: up / down
	 * moves the line, left / right marks it.
	 */
	void HandleSwitchTarget(const struct FInputActionValue& Value);
	/** A click on a selectable (a creature): select it. */
	void HandleSelectClicked(AActor* Target);
	/** IA_TogglePartner: release the lead creature, or recall the partner (M2 S5). */
	void HandleTogglePartner();
	/** IA_PartnerStay: the partner stays, or comes back (Vol. 2 ch. 6.3). */
	void HandlePartnerStay();
	/** IA_ToggleCamera (the owner, 26/10): the top-down game camera or the third-person one. Local. */
	void HandleToggleCamera();
	/** IA_DirectControl (the owner, 26/10): the trainer hides in the creature out and the player steers it, anywhere. */
	void HandleDirectControl();
	/** The key that is "interact under the cursor" (RMB by default, or what the player remapped it to). */
	FKey GetPointerInteractKey() const;
	/** Third person: the right button turns the camera while held; a short click with no drag is still an interact. */
	void UpdateCameraTurn();
	/** IA_Skill1-6: the partner uses the move in that slot on the selected target (M2 S6). */
	void HandleSkill(int32 Slot);
	/** In range: asks the server. Out of range: walks there first (mouse), then asks. */
	void InteractOrWalk(UPTInteractableComponent* Interactable);
	void HandleActorGoalReached(AActor* Target);
	void CreateInteractionWidget();
	void CreateMoveBarWidget();
	/** Loads a HUD widget class and adds it to the viewport (layer 1); Member keeps it. */
	void CreateHudWidget(const TSoftClassPtr<UUserWidget>& WidgetClass, TObjectPtr<UUserWidget> ThisClass::* Member);
	void HandlePartySlot(int32 Slot);

	/**
	 * Net.Action.Interact (ADR-003, ADR-008). The server rechecks: the target exists, a body and not dead, the target
	 * has a handler and is enabled, distance (Range + ServerRangeTolerance; farther = Invalid), line of sight.
	 */
	UFUNCTION(Server, Reliable)
	void ServerInteract(UPTInteractableComponent* Interactable);

	/** The server's answer to this player. Only the outcome travels; the client picks the text. */
	UFUNCTION(Client, Reliable)
	void ClientInteractionResult(UPTInteractableComponent* Interactable, EPTInteractionOutcome Outcome);

	/** Validated and rate limited (Net.Action.Emote). The server decides; the body's Emote component replicates it.
	 *  Body = the trainer, or its active creature (no creature out: dropped quietly). */
	UFUNCTION(Server, Reliable)
	void ServerRequestEmote(uint8 EmoteIndex, EPTEmoteBody Body);

	/** Net.Action.Debug.SetTrainerLevel. Staff only (DebugCommands); a call without the permission is Invalid. */
	UFUNCTION(Server, Reliable)
	void ServerDebugSetTrainerLevel(int32 Level);

	/** Net.Action.Debug.Damage. Staff only; Power in (0, DebugMaxPower], Type a Type.* leaf name. */
	UFUNCTION(Server, Reliable)
	void ServerDebugDamage(float Power, FName Type, bool bSpecial);

	/** Net.Action.Debug.Heal. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugHeal();

	/** Net.Action.Debug.Buff. Staff only; Attribute in UPTGE_Debug_Buff::GetBuffableAttributes, values within the debug limits. */
	UFUNCTION(Server, Reliable)
	void ServerDebugBuff(FName Attribute, float Multiplier, float Seconds);

	/** Net.Action.SelectBody. Once per session; a second pick or an unknown body is Invalid. */
	UFUNCTION(Server, Reliable)
	void ServerSelectBody(uint8 BodyId);

	/** Net.Action.Debug.Dye. Staff only; Region a region name or Skin, Index inside its palette. */
	UFUNCTION(Server, Reliable)
	void ServerDebugDye(FName Region, int32 PaletteIndex);

	/** Net.Action.Debug.Outfit. Staff only; the outfit must exist and fit the body. */
	UFUNCTION(Server, Reliable)
	void ServerDebugOutfit(int32 OutfitId, bool bWear);

	/** Net.Action.Debug.Body. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugBody(int32 BodyId);
	/** Net.Action.Debug.Part. Staff only. Field: 0 a part (Index = EPTBodyPart), 1 a colour (0 hair, 1 eyes), 2 a slider. */
	UFUNCTION(Server, Reliable)
	void ServerDebugPart(uint8 Field, uint8 Index, uint8 Value);

	/** Net.Action.Debug.Look. Staff only; Layer Transform or Zone, the look must allow that layer (0 clears). */
	UFUNCTION(Server, Reliable)
	void ServerDebugLook(FName Layer, int32 LookId);

	/** Net.Action.Debug.GiveCreature. Staff only; the species must exist, the tier be 0-3 and the team have room. */
	UFUNCTION(Server, Reliable)
	void ServerDebugGiveCreature(int32 SpeciesId, int32 PotentialTier, bool bShiny);

	/**
	 * Net.Action.SelectTarget (ADR-013). Null clears. The server checks: alive, within TargetSelectRange of the trainer,
	 * UPTHostility::CanTarget. A refusal is Rejected with the reason. bProvoke (an explicit pick, never the
	 * automatic selection): a wild creature that was selected fights the player's side (APTWildAIController::Provoke).
	 */
	UFUNCTION(Server, Reliable)
	void ServerSelectTarget(AActor* Target, bool bProvoke);

	/** Net.Action.Debug.SpawnCreature. Staff only; the species must exist, Count in 1..DebugMaxSpawnCount. */
	UFUNCTION(Server, Reliable)
	void ServerDebugSpawnCreature(int32 SpeciesId, int32 Count, uint8 Variant);

	/** Net.Action.Debug.DamageTarget. Staff only; needs a selected, living target; Power and Type as Debug.Damage. */
	UFUNCTION(Server, Reliable)
	void ServerDebugDamageTarget(float Power, FName Type);

	/**
	 * Net.Action.TogglePartner (M2 S5): recalls the partner if one is out, else releases the lead conscious record.
	 * A refusal (no conscious creature, level too low, dead trainer) is Rejected with the reason.
	 */
	UFUNCTION(Server, Reliable)
	void ServerTogglePartner();

	/**
	 * Net.Action.PartnerStay (Vol. 2 ch. 6.3): the partner that is out stays where it is, or follows again if it was
	 * staying. The answer is a notice (Staying, Following; NoPartnerOut is an honest no, never a rejection).
	 */
	UFUNCTION(Server, Reliable)
	void ServerPartnerStay();

	/**
	 * Net.Action.DirectControl (the owner, 26/10): on, the trainer hides in the creature out (one comes out first when
	 * none is) and the player steers it; off, the trainer comes back where the creature stands. Inside a dungeon the
	 * player is always its creature, so the request does nothing there.
	 */
	UFUNCTION(Server, Reliable)
	void ServerSetDirectControl(bool bOn);

	/**
	 * Net.Action.SwapPartner (the party bar, equipe.md §2): releases team slot Slot, recalling the partner first. A bad
	 * slot, a fainted record or the one already out is Rejected. The swap cooldown (PartnerSwapCooldown, none after a
	 * faint) is a game rule: a request during it is ignored quietly, never counted as invalid.
	 */
	UFUNCTION(Server, Reliable)
	void ServerSwapPartner(int32 Slot);

	/**
	 * Net.Action.UseMove (M2 S6, ADR-016): the partner uses the move in Slot (0-5) on the selected target. The server
	 * checks (PTMoves::CheckUse): a living partner, a move in the slot, a living selected target it may hurt, the MP,
	 * the slot's cooldown. A refusal is Rejected with the reason.
	 */
	UFUNCTION(Server, Reliable)
	void ServerUseMove(uint8 Slot);

	/** Net.Action.Debug.DamagePartner. Staff only; needs a living partner; Power and Type as Debug.Damage. */
	UFUNCTION(Server, Reliable)
	void ServerDebugDamagePartner(float Power, FName Type);

	/** Net.Action.Debug.HealTeam. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugHealTeam();

	/**
	 * Net.Action.MoveItem (ADR-021). The server checks that the item is the player's, that source and destination are
	 * containers the player can reach now, and runs PTInventory::Move (all or nothing). A request an honest client can't
	 * send is Rejected; an honest "no" (full, occupied) comes back through ClientItemResult.
	 */
	UFUNCTION(Server, Reliable)
	void ServerMoveItem(FGuid InstanceId, FPTItemLocation Destination, int32 Count);

	UFUNCTION(Client, Reliable)
	void ClientItemResult(EPTItemResult Result);
	/** Server → owner: an item was used; the next use waits CooldownSeconds (one clock for every item, F08 of 18/10). */
	UFUNCTION(Client, Reliable)
	void ClientItemUsed(float CooldownSeconds);

	/** Net.Action.DiscardItem: Count units (1 to the stack) of an item in a container the player can reach now. */
	UFUNCTION(Server, Reliable)
	void ServerDiscardItem(FGuid InstanceId, int32 Count);

	/** Net.Action.ChargeMove: the partner starts charging the move of Slot (it fires on Net.Action.UseMove, charged by the time held). */
	UFUNCTION(Server, Reliable)
	void ServerChargeMove(uint8 Slot);

	/** Net.Action.RenameCreature: a creature of the team or the creature depot gets Nickname (PTStarter::IsValidNickname). */
	UFUNCTION(Server, Reliable)
	void ServerRenameCreature(FGuid InstanceId, const FString& Nickname);

	/** Net.Action.Debug.GiveItem. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugGiveItem(int32 ItemId, int32 Count);

	/** Net.Action.Debug.GiveMoney. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugGiveMoney(int64 Amount);
	/** Net.Action.Debug.SetMoney. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugSetMoney(int64 Amount);
	/** Net.Action.Debug.GiveXp. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugGiveXp(int64 Amount);
	/** Net.Action.Debug.Dungeon. Staff only; the dungeon must exist. */
	UFUNCTION(Server, Reliable)
	void ServerDebugDungeon(FName DungeonId, uint8 Mode, uint8 Tier);
	/** Net.Action.Debug.DirectControl. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugDirectControl(bool bOn);
public:
	// --- Social: chat and parties of this game server (docs/gdd/social.md; UPTSocialSubsystem decides) ---
	/** Local: says Text in Channel (Target is the name a whisper goes to). */
	void RequestChat(EPTChatChannel Channel, const FString& Target, const FString& Text);
	/** Local: what the chat box sends. "/p Name text" is a whisper; anything else goes to Channel. */
	void RequestChatLine(EPTChatChannel Channel, const FString& Line);
	void RequestPartyInvite(const FString& Name);
	void RequestPartyAnswer(bool bAccept);
	void RequestPartyLeave();
	void RequestPartyKick(const FString& Name);
	void RequestPartyLead(const FString& Name);
	/** Local: the names of this player's party as the server last said, the leader first; empty with no party. */
	const TArray<FString>& GetPartyNames() const { return PartyNames; }
	FPTOnChat OnChat;
	FPTOnPartyInvite OnPartyInvite;
	FPTOnPartyChanged OnPartyChanged;
	FPTOnSocialNotice OnSocialNotice;
	/** Local: a Market answer (night item 7) and the lines it carries (a search, the player's own). */
	DECLARE_MULTICAST_DELEGATE_TwoParams(FPTOnMarket, EPTMarketNotice, const TArray<FPTMarketLine>&);
	FPTOnMarket OnMarket;
	/** Local: the Market's screen opens (true) or closes (false). */
	DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnMarketScreen, bool);
	FPTOnMarketScreen OnMarketScreen;
	/** Local: opens or closes the Market's screen (week list item 6; it only shows, every request is Net.Action.Market*). */
	void ShowMarketScreen(bool bShow) { OnMarketScreen.Broadcast(bShow); }
	/** The same from the console: PTMarket. */
	UFUNCTION(Exec)
	void PTMarket() { ShowMarketScreen(true); }
	/** Server -> this player: a Market clerk was asked (the conversation answer "Market"). */
	UFUNCTION(Client, Reliable)
	void ClientOpenMarket();

	/**
	 * Mail between players and gifts to the guild (week list item 7, docs/gdd/guildas.md): Net.Action.MailSend /
	 * MailTake / GuildDonate through UPTExchangeSubsystem (the backend's record; Offline without one). Every answer is
	 * ClientExchange, never a Reject (honest requests).
	 */
	UFUNCTION(Server, Reliable)
	void ServerMailSend(const FString& ToName, const FString& Subject, const FString& Body, int64 Money, const TArray<FPTMailLine>& Lines);
	UFUNCTION(Server, Reliable)
	void ServerMailTake(FGuid MailId);
	UFUNCTION(Server, Reliable)
	void ServerGuildDonate(int32 Tier);
	UFUNCTION(Client, Reliable)
	void ClientExchange(uint8 Notice);
	/** Local: a mail or guild answer (the screens refresh on it). */
	DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnExchange, EPTExchangeNotice);
	FPTOnExchange OnExchange;

	/** Local navigation for provisional mail, ranking, guild finder and guild screens; NAME_None closes. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnCommunityScreen, FName);
	FPTOnCommunityScreen OnCommunityScreen;
	void ShowCommunityScreen(FName Screen) { OnCommunityScreen.Broadcast(Screen); }

	/** Local: the Social panel opens or closes (the Start menu's tile). */
	FPTOnPartyChanged OnSocialToggle;
	/** Local: open the chat box on a private line to this player (the social panel, the player menu; owner, 18/10). */
	void OpenPrivateMessage(const FString& Name) { OnPrivateMessageWanted.Broadcast(Name); }
	DECLARE_MULTICAST_DELEGATE_OneParam(FPTOnPrivateMessageWanted, const FString& /*Name*/);
	FPTOnPrivateMessageWanted OnPrivateMessageWanted;
	/** Local: Ctrl + the interact click on another player opens the player menu at the cursor (owner, 18/10). */
	DECLARE_MULTICAST_DELEGATE_TwoParams(FPTOnPlayerMenuWanted, const FString& /*Name*/, const FVector2D& /*Screen*/);
	FPTOnPlayerMenuWanted OnPlayerMenuWanted;
	/** Local: the other player's name under the mouse cursor, or empty (a trainer of someone else, alive). */
	FString FindPlayerUnderCursor() const;
	/**
	 * Local: a screen that covers the whole game opened or closed (the Start menu). While one is open the world takes
	 * no click and no walking: the mouse and the stick are the screen's.
	 */
	void SetFullScreenUi(const UObject* Screen, bool bOpen);
	bool IsWorldInputBlocked() const { return FullScreens.Num() > 0; }
	/** A full-screen panel is open: the HUD is hidden behind it (its widgets need not refresh). */
	bool IsFullPanelOpen() const;

private:
	TSet<TWeakObjectPtr<const UObject>> FullScreens;
	TArray<TPair<TWeakObjectPtr<const UObject>, FName>> OpenPanels;
	void UpdateHudVisibility();
	void RegisterHudWidget(UUserWidget* Widget);
	bool IsOpenFullPanel(const UObject* Panel) const;

public:
	/** Local: asks for the creature depot's own screen (it opens only at a depot point). */
	FPTOnPartyChanged OnCreatureDepotOpen;
	/** Local: the creature screen opens or closes (the Start menu's Team tile). */
	FPTOnPartyChanged OnCreatureScreenToggle;
	/** Local: the creature depot follows the item depot's open state. */
	FPTOnPartyChanged OnCreatureDepotToggle;
	/** Local: the Options panel opens or closes (the Start menu's Settings tile). */
	FPTOnPartyChanged OnOptionsToggle;
	/** Net.Action.Chat: a line of 1 to UPTSocialSettings::MaxChatLength characters. Longer or empty: a Reject. */
	UFUNCTION(Server, Reliable)
	void ServerChat(uint8 Channel, const FString& Target, const FString& Text);
	/**
	 * Net.Action.Announce (ui.md 2.8): a megaphone the player carries (UPTMegaphoneSettings::Tiers, by item id) and its
	 * line. A kind that is not a megaphone is a Reject; no megaphone, a line too long or filtered, or too soon are honest
	 * notices (ClientSocialNotice). The megaphone is spent only when the line goes.
	 */
	UFUNCTION(Server, Reliable)
	void ServerAnnounce(int32 MegaphoneItemId, const FString& Text);
	/** Net.Action.PartyInvite: only a leader (or someone with no party) invites; the answer is a notice. */
	UFUNCTION(Server, Reliable)
	void ServerPartyInvite(const FString& Name);
	/** Net.Action.PartyAnswer: the answer to the invite that waits for this player. */
	UFUNCTION(Server, Reliable)
	void ServerPartyAnswer(bool bAccept);
	/** Net.Action.PartyLeave. */
	UFUNCTION(Server, Reliable)
	void ServerPartyLeave();
	/** Net.Action.PartyLead: only the leader, to a member. */
	UFUNCTION(Server, Reliable)
	void ServerPartyLead(const FString& Name);
	/** Net.Action.PartyKick: only the leader. */
	UFUNCTION(Server, Reliable)
	void ServerPartyKick(const FString& Name);
	/** Net.Action.PartyOptions: only the leader; Bits are PTPartyOption (experience, loot, capture). */
	UFUNCTION(Server, Reliable)
	void ServerPartyOptions(uint8 Bits);
	/** Server: a chat line this player hears (Channel is an EPTChatChannel). What a player wrote: shown as it is. */
	UFUNCTION(Client, Reliable)
	void ClientChat(uint8 Channel, const FString& From, const FString& Target, const FString& Text);
	/** Local: add or remove a chat channel (Trade, Help) for this character (Net.Action.ChatChannel). */
	void RequestChatChannel(EPTChatChannel Channel, bool bJoin);
	UFUNCTION(Server, Reliable)
	void ServerChatChannel(uint8 Channel, bool bJoin);
	/** Server to owner: the chat channels the character has (bits of PTSocial::OptionalChannelBit). */
	UFUNCTION(Client, Reliable)
	void ClientChatChannels(uint8 Mask);
	/** Server: tells the owner its chat channels (after the load, after a change). */
	void SendChatChannels();
	/** Local: the channels this player added, and when that changes. */
	uint8 GetJoinedChatChannels() const { return JoinedChatChannels; }
	FSimpleMulticastDelegate OnChatChannelsChanged;
private:
	uint8 JoinedChatChannels = 0;
public:
	UFUNCTION(Client, Reliable)
	void ClientPartyInvite(const FString& From, float Seconds);
	/** Server: this player's party now (the leader first; empty = no party) and what it shares (PTPartyOption bits). */
	UFUNCTION(Client, Reliable)
	void ClientPartyState(const TArray<FString>& Names, uint8 Options);
	/** Local: what this player's party shares (PTPartyOption bits; 0 with no party). */
	uint8 GetPartyOptions() const { return PartyOptions; }
	/** Server: the answer to a social request (Notice is an EPTSocialNotice; Name is who it is about). */
	UFUNCTION(Client, Reliable)
	void ClientSocialNotice(uint8 Notice, const FString& Name);

private:
	TArray<FString> PartyNames;
	uint8 PartyOptions = 0;

public:
	/** Local: asks to register a seen species in the index (Net.Action.DexRegister). */
	void RequestDexRegister(int32 SpeciesId);
	/**
	 * Net.Action.DexRegister: a species this character has seen and not registered yet is marked and pays
	 * UPTDexSettings::GetRegisterXp (once, by evolution stage). Registered already: an honest second press, nothing happens. Never seen: a Reject.
	 */
	UFUNCTION(Server, Reliable)
	void ServerDexRegister(int32 SpeciesId);
	/**
	 * Server, at a dungeon's entrance: shows this player the difficulties of DungeonId to choose from (masmorras.md).
	 * The choice comes back as Net.Action.EnterDungeon.
	 */
	UFUNCTION(Client, Reliable)
	void ClientOfferDungeon(AActor* Entrance, FName DungeonId, int32 Energy);
	/** The lines of the difficulty window (pure): one per difficulty ("Easy · level 1"), then "Not now". */
	static TArray<FText> MakeDungeonOptions(const struct FPTDungeonDef& Dungeon);
	/** Local: the difficulty window of one dungeon at Entrance. */
	void OfferDungeonTiers(AActor* Entrance, FName DungeonId, int32 Energy);
	/**
	 * Net.Action.EnterDungeon: the entrance must be an NPC that keeps DungeonId, within reach, and Tier a difficulty
	 * it has (else a Reject); no creature able to fight or already in a run is an honest answer (a notice).
	 */
	UFUNCTION(Server, Reliable)
	void ServerEnterDungeon(AActor* Entrance, FName DungeonId, uint8 Tier);

	// --- Choice chests (interacao.md §6, ChestChoice.dc.html) ---
	/** Server, at a choice chest: this player sees the chests of its group and what each holds, to take one. */
	UFUNCTION(Client, Reliable)
	void ClientOfferChestChoice(class APTChestActor* Chest);
	/**
	 * Net.Action.Mount (night item 2, capacidades.md): ride the team's creature that carries a trainer (a flyer flies),
	 * or get off. Interact with nothing to use asks it (E, D-pad Left, the touch Interact button). Every answer is told
	 * (ClientPartnerNotice), never a Reject: an honest request.
	 */
	UFUNCTION(Server, Reliable)
	void ServerMount();

	/**
	 * The Market (night item 7, docs/gdd/mercado.md): Net.Action.MarketSell / MarketSearch / MarketBuy / MarketCancel.
	 * A search (ItemId 0 = everything; bMine = the player's own lines) answers numbered lines; buy and cancel take the
	 * line's number of the last answer. Every answer is ClientMarket, never a Reject (honest requests). Today from
	 * the chat: /sell <item> <count> <price>, /market [item], /mine, /buy <n>, /unsell <n>.
	 */
	UFUNCTION(Server, Reliable)
	void ServerMarketSell(int32 ItemId, int32 Count, int64 Price);
	UFUNCTION(Server, Reliable)
	void ServerMarketSearch(int32 ItemId, bool bMine);
	UFUNCTION(Server, Reliable)
	void ServerMarketBuy(int32 LineNumber);
	UFUNCTION(Server, Reliable)
	void ServerMarketCancel(int32 LineNumber);
	UFUNCTION(Client, Reliable)
	void ClientMarket(uint8 Notice, const TArray<FPTMarketLine>& Lines);
	/**
	 * Local: the announcement box (ui.md 2.8, the owner's answer of 20/10: from the bag, a box opens, type, Send): what
	 * the megaphone reaches, its letter limit, a text field, Announce or Cancel. Announce is ServerAnnounce.
	 */
	void OpenMegaphoneCompose(int32 MegaphoneItemId);
	/** The same box from the console (local, opens nothing on the server): PTAnnounceBox 9. */
	UFUNCTION(Exec)
	void PTAnnounceBox(int32 MegaphoneItemId) { OpenMegaphoneCompose(MegaphoneItemId); }
	/** The item a player typed: its number, its key (capture-orb) or its name in the game's language; 0 = none. */
	int32 ResolveTypedItem(const FString& Typed) const;
	/** Server: the lines of the last answer this player got (what /buy and /unsell number; a buy pays the price seen). */
	TArray<FPTMarketLine> LastMarketLines;

	/** Local: stops a click-to-move and sends Net.Action.Interact (public for the battery's bots). */
	void RequestInteract(UPTInteractableComponent* Interactable);

	/**
	 * Net.Action.ChooseChest: Chest must be a choice chest within reach and Option a chest of its group (else a Reject);
	 * a group already chosen only shows the choice again. The reward goes through the wallet, AddTrainerXp and GrantItem.
	 */
	UFUNCTION(Server, Reliable)
	void ServerChooseChest(class APTChestActor* Chest, uint8 Option);
	// --- Trading between two players (social.md, provisional; UPTTradeSubsystem) ---
	/** Local: asks Name to trade (Net.Action.TradeInvite). */
	void RequestTradeInvite(const FString& Name) { ServerTradeInvite(Name); }
	UFUNCTION(Server, Reliable)
	void ServerTradeInvite(const FString& Name);
	UFUNCTION(Server, Reliable)
	void ServerTradeAnswer(bool bAccept);
	/** The whole offer of this side (stacks it carries and money); a malformed one is a Reject. */
	UFUNCTION(Server, Reliable)
	void ServerTradeOffer(const TArray<FPTTradeLine>& Lines, int64 Money);
	/** Net.Action.TradeOffer: the creatures this player offers (its team's or depot's record ids). */
	UFUNCTION(Server, Reliable)
	void ServerTradeCreatures(const TArray<FGuid>& Creatures);
	UFUNCTION(Server, Reliable)
	void ServerTradeReady(bool bReady);
	UFUNCTION(Server, Reliable)
	void ServerTradeConfirm();
	UFUNCTION(Server, Reliable)
	void ServerTradeCancel();
	/** Server: From asks this player to trade (a yes / no box). */
	UFUNCTION(Client, Reliable)
	void ClientTradeInvite(const FString& From);
	/** Server: the trade as this side sees it (bOpen false: it ended). */
	UFUNCTION(Client, Reliable)
	void ClientTradeView(const FPTTradeView& View);
	/** Server: an honest answer about a trade (EPTTradeNotice), Name the other player when there is one. */
	UFUNCTION(Client, Reliable)
	void ClientTradeNotice(uint8 Notice, const FString& Name);
	/** Local: the last view the server sent, and its arrival (PTUI UPTTradeWidget). */
	const FPTTradeView& GetTradeView() const { return TradeView; }
	FSimpleMulticastDelegate OnTradeView;

	// --- The mirror (ui.md 6.4, provisional) ---
	/** Server, at a mirror: this player's mirror panel opens (PTUI UPTMirrorWidget listens to OnMirrorOpened). */
	UFUNCTION(Client, Reliable)
	void ClientOpenMirror(class APTMirrorActor* Mirror);
	TMulticastDelegate<void(class APTMirrorActor*)> OnMirrorOpened;
	/**
	 * Net.Action.MirrorLook: near a mirror and the same body (PTMirror::Check), else a Reject; then the look goes through
	 * APTPlayerState::TryApplyAppearance as a Player change (the catalog's rules, what the character owns).
	 */
	UFUNCTION(Server, Reliable)
	void ServerMirrorLook(class APTMirrorActor* Mirror, const FPTAppearance& Requested);

	/** Server: the group's choice (bNew: just taken, with its notice). The chest taken opens, the others go. */
	UFUNCTION(Client, Reliable)
	void ClientChestChosen(FName Group, uint8 Option, bool bNew);
	/**
	 * Server → owner, when the character is loaded: its chest records ("chest.<Map>.<Actor>", "choice.<Group>..."), so
	 * the chests it opened or chose stand open from the start, also after a chest is built again (F01 of 18/10).
	 */
	UFUNCTION(Client, Reliable)
	void ClientKnownChests(const TArray<FName>& ChestRecords);
	/** Server: sends this character's chest records to its owner (APTPlayerState records with a chest prefix). */
	void SendKnownChests();
	/** Local: the chest records this player is known to have (the load's list, then what it opens this session). */
	bool KnowsChestRecord(FName Record) const { return KnownChestRecords.Contains(Record); }
	void NoteChestRecord(FName Record) { KnownChestRecords.Add(Record); }
private:
	TSet<FName> KnownChestRecords;
	/** Net.Action.Dodge: the steered creature dashes (APTPartnerAIController::Dodge). Not steering, or still recharging: an honest press, nothing happens. */
	UFUNCTION(Server, Reliable)
	void ServerDodge();
	/**
	 * Net.Action.DirectMove: the direction the player points while it steers its creature (world, flat; zero = stop).
	 * Only while the trainer is hidden in its living partner; outside that it is simply not used (the mode may have
	 * just ended: an honest race, never a Reject).
	 */
	UFUNCTION(Server, Reliable)
	void ServerDirectMove(FVector_NetQuantizeNormal Direction);
	/** Net.Action.Debug.TrainerFight. Staff only; the trainer must exist. */
	UFUNCTION(Server, Reliable)
	void ServerDebugTrainerFight(FName TrainerId, uint8 Mode);
	/** Net.Action.Debug.QuestEvent. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugQuestEvent(const FString& Goal, const FString& Target, int32 Amount);
	/** Net.Action.Debug.Announce. Staff only: the message reaches every connected player. */
	UFUNCTION(Server, Reliable)
	void ServerDebugAnnounce(uint8 Kind, const FString& Message);

	/** Net.Action.ClaimMail. An unknown mail is Invalid; "the bag is full" is an honest no (what fits is taken). */
	UFUNCTION(Server, Reliable)
	void ServerClaimMail(FGuid MailId);

	/** Net.Action.Debug.Status. Staff only. An unknown status is Invalid; an immune target is said in the staff log. */
	UFUNCTION(Server, Reliable)
	void ServerDebugStatus(FName Status);

	/** Net.Action.Debug.ClearItems. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugClearItems();

	/** Net.Action.Debug.SendMail. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugSendMail(int32 ItemId, int32 Count, int64 Money);

	UFUNCTION()
	void OnRep_DepotOpen();
	/** Server, on a timer while the depot is open: closes it when the trainer walked away (or is gone). */
	void CheckDepotAccess();
	bool IsNearDepotPoint() const;

	UPROPERTY(ReplicatedUsing = OnRep_DepotOpen)
	bool bDepotOpen = false;
	UPROPERTY(ReplicatedUsing = OnRep_DepotOpen)
	bool bCreatureDepot = false;

	UFUNCTION()
	void OnRep_PartnerOrder();
	UPROPERTY(ReplicatedUsing = OnRep_PartnerOrder)
	uint8 PartnerOrder = 0;
	TWeakObjectPtr<AActor> DepotPoint;
	FTimerHandle DepotTimer;

	/**
	 * Net.Action.Capture (M4): UPTCaptureSubsystem::TryCapture checks it (a fainted wild body, the owner's time, the
	 * distance, a ball with the caller, one capture per body, the cooldown, room for the creature), consumes the ball
	 * and decides. A living creature or an item that is no ball is Invalid; every honest "no" goes back through
	 * ClientCaptureResult and consumes nothing.
	 */
	UFUNCTION(Server, Reliable)
	void ServerCapture(class APTCreatureCharacter* Body, FGuid BallInstanceId);
	/** Net.Action.Debug.EquipMove. Staff only. A move outside the species' list or a slot outside 1-6 is Invalid. */
	UFUNCTION(Server, Reliable)
	void ServerDebugEquipMove(int32 MoveId, int32 Slot);
	/** Net.Action.Debug.SetGuild. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugSetGuild(const FString& GuildId, const FString& Tag);
	/**
	 * Net.Action.Evolve (M4): PTEvolution::TryEvolve checks it (the item and the creature are the caller's, the
	 * species has that evolution, the trainer's level, not in combat) and consumes one unit of the item only when the
	 * creature evolves. An item or a creature the caller doesn't have is Invalid; every other "no" is honest.
	 */
	UFUNCTION(Server, Reliable)
	void ServerEvolve(FGuid ItemInstanceId, FGuid CreatureInstanceId);
	/** Net.Action.GrowCreature: spends cubes only for a record of this player's team. */
	UFUNCTION(Server, Reliable)
	void ServerGrowCreature(const FGuid& InstanceId);
	/**
	 * Net.Action.UpgradeMove / RefundMove / EquipMove (M4): the creature is in the caller's team and knows the move
	 * (else Invalid); the rest are honest answers through ClientMoveChangeResult (no points, the last level, in combat,
	 * no money, a move above the trainer's level). The pure rules are PTMoveUpgrades::Check*.
	 */
	UFUNCTION(Server, Reliable)
	void ServerUpgradeMove(FGuid CreatureInstanceId, int32 MoveId, EPTMovePath Path);
	UFUNCTION(Server, Reliable)
	void ServerRefundMove(FGuid CreatureInstanceId, int32 MoveId);
	UFUNCTION(Server, Reliable)
	void ServerEquipMove(FGuid CreatureInstanceId, int32 Slot, int32 MoveId);
	/** Net.Action.Debug.GiveMovePoints. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugGiveMovePoints(FGuid CreatureInstanceId, int32 Points);
	/**
	 * Server: the shared half of the three move actions: loads the creature's species, gathers the facts, lets Change
	 * check and edit a copy of the record, then stores it (and refreshes or re-releases the body that is out).
	 */
	void ChangeCreatureMoves(const FGameplayTag& Action, const FGuid& CreatureInstanceId, int32 MoveId, bool bMovesInPlay,
		TFunction<EPTMoveChangeResult(FPTCreatureInstance&, FPTMoveChangeRequest&)> Change);
	/** Local: the InstanceId of the creature in TeamSlot (1-6), or invalid. */
	FGuid GetTeamSlotId(int32 TeamSlot) const;
	/**
	 * Net.Action.MoveCreature (M4): the creature is in the list it would leave (else Invalid); the depot is open and
	 * the trainer still at the depot point; not in combat; the team keeps at least one and at most six; the depot has
	 * room (PTCreatureDepot::Check). A creature that is out is recalled first. The record moves whole.
	 */
	UFUNCTION(Server, Reliable)
	void ServerMoveCreature(FGuid CreatureInstanceId, bool bToDepot);
	/** Net.Action.Debug.CheckCapability. Staff only. A name that is no Capability.* tag is Invalid. */
	UFUNCTION(Server, Reliable)
	void ServerDebugCheckCapability(FName Capability);
	/** Net.Action.Debug.ForceShiny. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugForceShiny(bool bOn);
	/** Net.Action.Debug.ShinyPartner. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugShinyPartner(int32 On);
	/** Server: PTSpawnCreature makes shiny creatures for this player (PTForceShiny). */
	bool bDebugSpawnShiny = false;
	void HandleDexPressed();
	void HandleDexReleased();
	void HandleDexHeld();
	void HandleDexCanceled();
	FTimerHandle DexHoldTimer;
	FPTPressGesture DexGesture;
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> DexWidget;

	/**
	 * Net.Action.TakeLoot (ui.md 2.5): the body exists, has loot, is open to the caller and in reach of its Loot
	 * interaction (Range + ServerRangeTolerance; farther or a list too long = Invalid). A body that is gone or was
	 * emptied meanwhile is an honest race: the caller's window is closed, nothing is counted.
	 */
	UFUNCTION(Server, Reliable)
	void ServerTakeLoot(class APTCreatureCharacter* Body, const TArray<int32>& ItemIds, bool bMoney, bool bAll);
	FPTLootOffer LootOffer;
	bool bLootOfferOpen = false;
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> LootWindowWidget;

	/** IA_Moves. */
	void HandleMoves();
	void HandleTeamPrevious();
	void HandleTeamNext();
	void StepPartyCursor(int32 Delta);
	int32 PartyCursor = INDEX_NONE;
	/** Every widget added as part of the in-game HUD, centrally hidden behind an open Full panel. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UUserWidget>> ExtraHudWidgets;
	TMap<TWeakObjectPtr<UUserWidget>, uint8> HiddenHudVisibilities;
	/** While a full panel is open the hiding is applied again now and then: some HUD widgets show themselves on their own timers. */
	FTimerHandle HudHideTimer;
	/** The ball kind chosen with IA_CycleBall (0: the first one owned). Local. */
	int32 SelectedBallKind = 0;
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> MovesWidget;
	FPTDialogue Dialogue;
	FString DialogueText;
	bool bDialogueOpen = false;
	void CheckDialogueDistance();
	FVector DialogueOpenedAt = FVector::ZeroVector;
	FTimerHandle DialogueWalkTimer;
	TFunction<void(int32)> DialoguePick;
	/** Server: the NPC that offered the starters to this player. */
	TWeakObjectPtr<AActor> StarterPoint;
	void ShowStarterChoice();
	void ShowStarterConfirm(int32 SpeciesId, bool bBadNickname = false);
	/** Server: the counter and the shop the player is at. Client: the shop the server opened. */
	TWeakObjectPtr<AActor> ShopCounter;
	FName OpenShopId;
	bool IsAtShopCounter() const;
	void ShowShopMenu(const FText& Line);
	void ShowShopBuy(int32 Page = 0);
	void ShowDialogueNode(FName DialogueId, FName NodeId);
	/** Client: the NPC of the open conversation, and the conversations once loaded. */
	TWeakObjectPtr<AActor> DialogueNpc;
	UPROPERTY(Transient)
	TObjectPtr<const class UPTDialogueSet> DialogueSet;
	void ShowShopBuyQuantity(int32 ItemId);
	void ShowShopSell();
	void ShowShopSellQuantity(int32 ItemId);
	/** The open list panels, the last one opened last. */
	TArray<TPair<TWeakObjectPtr<const UObject>, FPTUiListHandler>> UiLists;
	/** The handler of the list panel that has the gamepad now, or null. */
	const FPTUiListHandler* GetUiList() const;
	/** Net.Action.Debug.ForceCapture. Staff only. */
	UFUNCTION(Server, Reliable)
	void ServerDebugForceCapture(int32 Result);
	/** IA_ThrowBall. */
	void HandleThrowBall();
	void SetAimingBall(bool bAiming);
	bool bAimingBall = false;

	/**
	 * Net.Action.UseItem (M4): the item is the caller's, in its bag or a backpack, and usable (else Invalid); the target
	 * is the caller's own active creature, out and conscious; the item-use cooldown passed; the item would do something.
	 * Then the effect is applied and one unit is consumed. An honest "no" goes back through ClientItemResult.
	 */
	UFUNCTION(Server, Reliable)
	void ServerUseItem(FGuid InstanceId);
	/** Server: a revive from the bag (EPTItemUse::Revive) on the team's first fainted creature in its ball. */
	void UseRevive(const FPTItemDefinition& Def, const FGuid& ItemInstanceId);

	/** Net.Action.SetQuickItem: the character's choice for quick slot Slot (1 to 3); 0 clears it. The item must be a usable one. */
	UFUNCTION(Server, Reliable)
	void ServerSetQuickItem(uint8 Slot, int32 ItemId);
	/** IA_QuickItem (R, D-pad Left, the touch "Item" button): uses FindQuickItem(). */
	void HandleQuickItem();
	/** Server: when this player last used an item (the cooldown). */
	double LastItemUseTime = -1000.0;
	/** Server: the last megaphone line (Net.Action.Announce; UPTMegaphoneSettings::CooldownSeconds). */
	double LastAnnounceTime = -1.0e9;
	/** Local: when the item clock the server told ends (world seconds), and how long it was. */
	double ItemCooldownEndsAt = 0.0;
	float ItemCooldownWhole = 0.f;

	void HandleBag();
	/** IA_Menu and IA_Map (M on the keyboard; on the gamepad the map is IA_Dex held). */
	void HandleMenu();
	void HandleMap();
	/** Server: may this player use a container of this kind now? (The depot and the mail have their own rules.) */
	bool CanReachContainer(EPTContainerKind Kind) const;

	/** Server: spawns the wild creatures of PTSpawnCreature once the creature class is loaded. */
	void SpawnDebugCreatures(int32 SpeciesId, int32 Count, uint8 Variant);

	/**
	 * Server: applies a staff appearance change through the PlayerState and turns a refusal into a rejection.
	 * Returns true if applied.
	 */
	bool ApplyDebugAppearance(const FGameplayTag& Action, const FPTAppearance& Requested, const TCHAR* Command, const FString& Arguments);

	/** Local: shows the pick screen while the body isn't chosen, removes it after. */
	void UpdateBodySelectScreen();

	/** Server: the trainer's ASC (on the PlayerState), or null. */
	UAbilitySystemComponent* GetTrainerAbilitySystem() const;

	/** Server: the staff gate shared by the debug RPCs. Rejects (Invalid) and returns false without the permission. */
	bool CheckDebugPermission(const FGameplayTag& Action);
	void LogPlaceholderAction(const FInputActionValue& Value, const UInputAction* Action);

	/** The context currently in the Enhanced Input subsystem, so a switch removes exactly that one. */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> ActiveContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> KeyboardContext;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> TouchControls;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> BodySelect;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> InteractionWidget;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> MoveBarWidget;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> PartyBarWidget;

	/** A click on an interactable out of range: interact with it when the walk arrives. */
	TWeakObjectPtr<UPTInteractableComponent> PendingInteract;

	/** The PlayerState whose OnBodyChosenChanged this controller listens to. */
	TWeakObjectPtr<class APTPlayerState> BodyChosenSource;
	FDelegateHandle BodyChosenHandle;
	bool bLoadingBodySelect = false;
	bool bAccountScreensOpen = false;
	FGuid MovesCreatureWanted;

	FDelegateHandle InputMethodChangedHandle;

	/** True while keys, stick or virtual joystick give move input. */
	bool bMoveInputHeld = false;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> EmoteWheelWidget;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> BagWidget;
	FTimerHandle EmoteHoldTimer;
	FPTTradeView TradeView;
	bool bItemWheelOpen = false;
	FVector2D ItemWheelStick = FVector2D::ZeroVector;
	void HandleItemWheelPressed();
	void HandleItemWheelReleased();
	bool bEmoteHeld = false;
	bool bEmoteWheelOpen = false;
	FVector2D EmoteWheelStick = FVector2D::ZeroVector;
};
