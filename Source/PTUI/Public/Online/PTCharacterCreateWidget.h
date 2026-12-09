// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/DeveloperSettings.h"
#include "Appearance/PTCharacterCreation.h"
#include "PTCharacterCreateWidget.generated.h"

class APTAppearancePreviewActor;
class ASceneCapture2D;
class UCanvasPanel;
class UEditableTextBox;
class UPanelWidget;
class UPTIndexedButton;
class UTextBlock;
class UTextureRenderTarget2D;
class UVerticalBox;

/** Data of the creation screen that is not the catalog's. Section [/Script/PTUI.PTCharacterCreateSettings] of DefaultGame.ini. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "PT Character Creation"))
class PTUI_API UPTCharacterCreateSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** What "Random" offers, in order (each must pass PTOnline::CheckCharacterName). */
	UPROPERTY(Config, EditAnywhere, Category = "Creation")
	TArray<FString> RandomNames;

	/** Degrees the model turns per step of the turn buttons. */
	UPROPERTY(Config, EditAnywhere, Category = "Creation")
	float TurnStep = 30.f;

	/** Degrees the model turns per pixel the mouse drags across it. */
	UPROPERTY(Config, EditAnywhere, Category = "Creation")
	float DragDegreesPerPixel = 0.5f;
};

/** The fixed lines the gamepad walks through; dynamic clothing lines sit between HairColor and Turn. */
enum class EPTCreateRow : uint8
{
	Name,
	Body,
	Skin,
	Hair,
	HairColor,
	Turn,
	Create,
	Back,
	Count,
};

/**
 * The character creation screen (ui.md 1.4, docs/UI/telas/CharCreate.dc.html, step "Criar"): the name, the body, the
 * skin, the hair and its colour, each starter piece and its colour, with the trainer itself turning in the middle. Everything it
 * offers comes from PTCharacterCreation (the catalogs); the look goes to UPTOnlineSubsystem::CreateCharacterWithAppearance.
 *
 * Devices: mouse and touch click every control and type the name; a gamepad walks the lines (EPTCreateRow) and gets its
 * name from "Random" (typing with the pad waits for the shared on-screen keyboard, controles.md).
 * Opened by the login screen; "-PTCreateScreen" opens it by itself over the game to look at it (nothing is sent).
 */
UCLASS()
class PTUI_API UPTCharacterCreateWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Call right after CreateWidget: the world the character is created in and what happens when the screen leaves. */
	void Setup(int32 InWorldId, TFunction<void(bool bCreated)> InDone);

	/** The String Table key of what to say about a typed name ("Create.Name.Ok", ".Short", ".Long", ".Bad"). */
	static FString NameMessageKey(const FString& Name);
	/** The next index of a list of Count entries, wrapping both ways (0 when the list is empty). */
	static int32 Step(int32 Index, int32 Delta, int32 Count);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	// The mouse turns the model by dragging across it (the turn buttons stay for the pad and touch).
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	void BuildLayout();
	/** The gamepad's way to type the name: the choice box with the keys on the screen. */
	void AskName();
	UPROPERTY(Transient)
	TObjectPtr<class UImage> ModelPicture;
	bool bTurning = false;
	void BuildPreview();
	void RebuildOptions();
	void RebuildSlotRows();
	void ApplyChoice();
	void RefreshName();
	void HandleClicked(int32 Code);
	void ChangeRow(EPTCreateRow Row, int32 Delta);
	void ChangeSlotRow(int32 Row, int32 Delta);
	int32 FixedNavigationRow(EPTCreateRow Row) const;
	void Confirm();
	void Leave(bool bCreated);
	void TakeShot();
	UFUNCTION()
	void HandleNameChanged(const FText& Text);

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Canvas;
	UPROPERTY(Transient)
	TObjectPtr<UEditableTextBox> NameBox;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameMessage;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Status;
	/** One container per option line, refilled when the body changes. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPanelWidget>> OptionBoxes;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> RowLabels;
	/** Dynamic clothing rows, two navigation lines (piece and colour) per offered slot. */
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> SlotRowsBox;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPanelWidget>> SlotOptionBoxes;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> SlotRowLabels;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> ActionButtons;

	UPROPERTY(Transient)
	TObjectPtr<APTAppearancePreviewActor> Model;
	UPROPERTY(Transient)
	TObjectPtr<ASceneCapture2D> Capture;
	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> Target;

	TFunction<void(bool)> Done;
	FPTCreationChoice Choice;
	TArray<EPTOutfitSlot> OfferedSlots;
	FTimerHandle ShotTimer;
	int32 WorldId = 0;
	int32 PadRow = 0;
	int32 NameIndex = INDEX_NONE;
	int32 Shot = 0;
	float Yaw = 0.f;
	bool bBuilt = false;
	bool bBusy = false;
	/** Opened by -PTCreateScreen: a look at the screen, nothing is sent. */
	bool bPreviewOnly = false;
};
