// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTLoginWidget.generated.h"

class UEditableTextBox;
class UBorder;
class UCanvasPanelSlot;
class UPTIndexedButton;
class USizeBox;
class UTextBlock;
class UVerticalBox;
class UWidget;
class UWrapBox;

/** Which screen of the login flow is shown. */
enum class EPTLoginScreen : uint8
{
	Login,
	Worlds,
	Characters,
	CreateCharacter,
};

/** What a line of the screen does when it is used. */
enum class EPTLoginAction : uint8
{
	None,
	SignIn,
	SignUp,
	Close,
	PickWorld,
	PickCharacter,
	NewCharacter,
	Play,
	DeleteCharacter,
	ConfirmDelete,
	Create,
	Back,
	SignOut,
	ForgotPassword,
	ResendConfirmation,
	/** The next language of UPTLanguageSettings::Cultures (the choice is remembered on this machine). */
	Language,
};

struct FPTLoginRow
{
	FText Label;
	EPTLoginAction Action = EPTLoginAction::None;
	/** PickWorld: the world's index; PickCharacter: the character's index. */
	int32 Index = INDEX_NONE;
	bool bSelected = false;
};

/**
 * The account screens (M5, docs/gdd/contas.md section 4): login with e-mail and password (or a new account), the
 * world, the up to three characters of that world, a new character (UPTCharacterCreateWidget), delete, and "Play", which asks
 * for the ticket. A list built in code like the other panels (the canvas's look comes with the UI stage); every text is
 * a String Table entry ("Login.*"). Opened by the command PTLogin, or at the start with UPTOnlineSettings::bStartAtLogin.
 * It talks only to UPTOnlineSubsystem: nothing here knows the backend.
 *
 * Devices: mouse and touch click the lines and the text boxes; the keyboard types. A gamepad can't type yet (the
 * on-screen keyboard comes with the options menu): NOT_APPLICABLE for now, recorded in controles.md.
 */
UCLASS()
class PTUI_API UPTLoginWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * The lines of a screen (pure, for the test). Worlds and characters come as names; Selected is the picked
	 * character (or none); bConfirmDelete asks "really delete?" before it does.
	 */
	/** The game opens on this screen (pure; PT.UI.Login.Rows): a standalone or packaged game, never PIE or a battery run. */
	static bool ShouldOpenAtStart(bool bStartAtLogin, bool bUnattended, bool bPlayInEditor, bool bStandalone);
	static TArray<FPTLoginRow> BuildRows(EPTLoginScreen Screen, TConstArrayView<FString> Worlds, TConstArrayView<FString> Characters, int32 MaxCharacters,
		int32 Selected, bool bConfirmDelete, bool bOfferResend = false);

	// --- The on-screen keyboard (gamepad and touch; pure pieces for PT.UI.Login.Keyboard) ---
	/** The character rows; the last row of the keyboard is the four special keys (shift, space, erase, done). */
	static const TArray<FString>& KeyboardRows();
	static constexpr int32 NumSpecialKeys = 4;
	/** Text after one key: a character (upper case with shift), "space", "erase". Never longer than MaxLen. */
	static FString TypeKey(const FString& Current, const FString& Key, bool bShift, int32 MaxLen);
	/** The key the pad lands on from (Row, Col) by one step; rows have different lengths, both directions wrap. */
	static FIntPoint MoveKey(FIntPoint From, int32 DeltaRow, int32 DeltaCol);

	bool IsOpen() const { return bOpen; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

private:
	static constexpr int32 MaxRows = 10;

	void BuildLayout();
	void Open();
	void Close();
	void Show(EPTLoginScreen NewScreen);
	void Refresh();
	void HandleRowClicked(int32 Index);
	void SetMessage(const FText& Text, bool bError);
	/** The answer of a request: on failure shows the error's text, on success runs Then. */
	TFunction<void(bool, const FString&)> Answer(TFunction<void()> Then);

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Title;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Message;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StepText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ContextText;
	UPROPERTY(Transient)
	TObjectPtr<UBorder> Panel;
	UPROPERTY(Transient)
	TObjectPtr<USizeBox> PanelSize;
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanelSlot> PanelSlot;
	UPROPERTY(Transient)
	TObjectPtr<UWrapBox> RowsPanel;
	UPROPERTY(Transient)
	TObjectPtr<UEditableTextBox> EmailBox;
	UPROPERTY(Transient)
	TObjectPtr<UEditableTextBox> PasswordBox;
	UPROPERTY(Transient)
	TObjectPtr<UEditableTextBox> NameBox;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> RowButtons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> RowLabels;
	UPROPERTY(Transient)
	TArray<TObjectPtr<USizeBox>> RowSizes;

	UPROPERTY(Transient)
	TObjectPtr<class UVerticalBox> KeyboardPanel;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> KeyboardTitle;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPTIndexedButton>> KeyButtons;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> KeyLabels;
	/** The text box the keyboard types into; null = the keyboard is closed. */
	UPROPERTY(Transient)
	TObjectPtr<UEditableTextBox> KeyboardTarget;

	/** The text boxes shown on this screen, then the rows: what the gamepad walks through. */
	TArray<UEditableTextBox*> VisibleBoxes() const;
	void MovePad(int32 Delta);
	void SidePad(int32 Delta);
	void ActivatePad();
	void OpenKeyboard(UEditableTextBox* Target);
	void CloseKeyboard();
	void HandleKeyClicked(int32 Code);
	void RefreshKeyboard();
	static int32 KeyCode(FIntPoint Key);
	static FIntPoint KeyFromCode(int32 Code);

	int32 PadIndex = 0;
	FIntPoint PadKey = FIntPoint::ZeroValue;
	bool bShift = false;
	bool bOfferResend = false;

	TArray<FPTLoginRow> Rows;
	EPTLoginScreen Screen = EPTLoginScreen::Login;
	int32 WorldId = 0;
	int32 MaxCharacters = 0;
	int32 Selected = INDEX_NONE;
	bool bConfirmDelete = false;
	bool bBusy = false;
	bool bOpen = false;
	bool bPreviewOnly = false;
};
