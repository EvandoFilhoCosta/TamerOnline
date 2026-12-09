// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTInteractionWidget.generated.h"

class UBorder;
class UButton;
enum class EPTCaptureResult : uint8;
enum class EPTEvolveResult : uint8;
enum class EPTCreatureMoveResult : uint8;
enum class EPTMoveChangeResult : uint8;
class UPTInteractableComponent;
class UTextBlock;
enum class ECommonInputType : uint8;
enum class EPTFocusChannel : uint8;
enum class EPTInteractionOutcome : uint8;
struct FKey;

/**
 * The interaction prompt and the result text (Vol. 1 ch. 13, ADR-008). Event driven, no tick: it follows the focus
 * (UPTFocusComponent, Interact channel), the input device (CommonInput) and the server's answers.
 * - Prompt per device: "[E] Read" (the key comes from the active mapping context), "[D-pad Down] Read" on gamepad,
 *   "Tap: Read" on touch, where the prompt itself is the button (it injects IA_Interact).
 * - Result text: a sign's text, "the chest is empty"... It hides after MessageDuration, when the focus moves away, or
 *   on using the same target again.
 * Layout: a WBP child can provide the widgets below. Without one, a placeholder layout is built in code.
 */
UCLASS()
class PTUI_API UPTInteractionWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** "[Key] Action", or "Tap: Action" on touch (PTUI String Table, so languages can reorder). */
	/** "Loot: Flame Scale x2, +9 money", plus where the overflow went (pure, for the test). */
	static FText FormatLoot(const TArray<FText>& ItemLines, int64 Money, int32 MailedUnits);

	static FText FormatPrompt(bool bTouch, const FText& KeyLabel, const FText& Action);

	/**
	 * Where the prompt sits (pure; ui.md 2.3): beside the thing's point on the screen, to its right and a little up;
	 * on the left when it would leave the screen; never outside it.
	 */
	static FVector2D PromptPosition(const FVector2D& ThingOnScreen, const FVector2D& PromptSize, const FVector2D& ScreenSize);

	/** The short label of a key: the PTUI String Table entry "Key.<key name>", or the engine's short display name. */
	static FText GetKeyLabel(const FKey& Key);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Layout")
	TObjectPtr<UButton> PromptButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Layout")
	TObjectPtr<UTextBlock> PromptLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Layout")
	TObjectPtr<UBorder> MessagePanel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Layout")
	TObjectPtr<UTextBlock> MessageText;

	/** Placeholder layout: distance of the prompt from the bottom of the screen, and the text width. */
	UPROPERTY(EditDefaultsOnly, Category = "Layout|Placeholder")
	float PlaceholderBottomOffset = 260.f;

	UPROPERTY(EditDefaultsOnly, Category = "Layout|Placeholder")
	float PlaceholderMessageWidth = 420.f;

	/** Multiplies the default button brush; dark so the white prompt text reads on any floor. */
	UPROPERTY(EditDefaultsOnly, Category = "Layout|Placeholder")
	FLinearColor PromptBackgroundColor = FLinearColor(0.02f, 0.02f, 0.02f, 0.85f);

private:
	void BuildPlaceholderLayout();
	void Bind();
	void Unbind();

	void HandleFocusChanged(EPTFocusChannel Channel, UObject* OldFocus, UObject* NewFocus);
	void HandleInputMethodChanged(ECommonInputType NewInputType);
void HandleLootReceived(const TArray<struct FPTItemGrant>& Items, int64 Money, int32 MailedUnits);
	FDelegateHandle LootHandle;
	/** How a ball throw ended, or why nothing was thrown (M4 capture). */
	void HandleCaptureResult(EPTCaptureResult Result, int32 SpeciesId);
	FDelegateHandle CaptureHandle;
	FDelegateHandle PartnerNoticeHandle;
	/** How an evolution request ended (M4). */
	void HandleEvolveResult(EPTEvolveResult Result, int32 FromSpeciesId, int32 ToSpeciesId);
	FDelegateHandle EvolveHandle;
	/** How a creature depot request ended (M4). */
	void HandleCreatureMoveResult(EPTCreatureMoveResult Result, int32 SpeciesId);
	FDelegateHandle CreatureMoveHandle;
	/** How a move upgrade, refund or equip request ended (M4). */
	void HandleMoveChangeResult(EPTMoveChangeResult Result, int32 MoveId);
	FDelegateHandle MoveChangeHandle;
	void HandleInteractionResult(UPTInteractableComponent* Interactable, EPTInteractionOutcome Outcome, const FText& Message);

	UFUNCTION()
	void HandlePromptPressed();

	void RefreshPrompt();
	/** Moves the prompt beside the focused thing (a timer while it shows). */
	void PlacePrompt();
	void RestoreNpcName();
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NpcLabel;
	TWeakObjectPtr<class UTextRenderComponent> ReplacedNpcName;
	bool bNpcNameWasVisible = false;
	bool bPromptShowing = false;
	float PromptAppearedAt = 0.f;
	FTimerHandle PlaceTimer;

	/** The key of the prompt, in its own chip (the canvas: round and green on the gamepad, a key on the keyboard). */
	UPROPERTY(Transient)
	TObjectPtr<UBorder> PromptKeyChip;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PromptKeyText;

	/** The key's icon for the device in use (PTButtonIcons); the letter shows while it loads or when there is none. */
	UPROPERTY(Transient)
	TObjectPtr<class UImage> PromptKeyIcon;
	/** The label of the first IA_Interact key of the current device, from the active mapping context. */
	FText GetInteractKeyLabel() const;
	/** The Interact key of the device in use; false with none. */
	bool GetInteractKey(FKey& OutKey) const;
	void ShowMessage(const FText& Text, UPTInteractableComponent* Source);
	void HideMessage();

	TWeakObjectPtr<UPTInteractableComponent> Focused;
	TWeakObjectPtr<UPTInteractableComponent> MessageSource;
	/** The current input device, from CommonInput. */
	bool bTouchInput = false;
	bool bGamepadInput = false;
	FDelegateHandle FocusChangedHandle;
	FDelegateHandle InputMethodChangedHandle;
	FDelegateHandle InteractionResultHandle;
	FTimerHandle MessageTimer;
};
