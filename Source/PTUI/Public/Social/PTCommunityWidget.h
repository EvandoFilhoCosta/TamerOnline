// Copyright TamerOnline. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Social/PTGuild.h"
#include "PTCommunityWidget.generated.h"

class UVerticalBox;
class UHorizontalBox;
class UTextBlock;
class UEditableTextBox;
class UMultiLineEditableTextBox;
class UPTIndexedButton;
class UPTOnScreenKeyboard;
class UScrollBox;

/** Provisional canvas 8.6, 9.5, 10.1 and 10.2. Backend records are read through PTOnline;
 * attachments and donations always use the existing game-server exchange RPCs. */
UCLASS()
class PTUI_API UPTCommunityWidget : public UCommonUserWidget
{
	GENERATED_BODY()
public:
	FName GetScreen() const { return Screen; }
	bool IsServiceOffline() const;
protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
private:
	void Show(FName Name);
	void Close();
	void PanelClose(const UObject* Panel);
	void Refresh();
	void Ask();
	void Click(int32 Index);
	void Move(int32 Delta);
	void Paint();
	void Exchange(EPTExchangeNotice Notice);
	TFunction<void(bool, const FString&)> Done(bool bReload = true);
	UTextBlock* Text(UVerticalBox* Box, const FText& Value, int32 Size = 12, bool bGold = false);
	void Action(UVerticalBox* Box, const FText& Label, TFunction<void()> Run, bool bEnabled = true);
	void Field(UVerticalBox* Box, const TCHAR* Key, const TCHAR* Hint, int32 MaxLength);
	void Mail(UVerticalBox* List, UVerticalBox* Detail);
	void Ranking(UVerticalBox* List, UVerticalBox* Detail);
	void Finder(UVerticalBox* List, UVerticalBox* Detail);
	void Guild(UVerticalBox* List, UVerticalBox* Detail);
	void Confirm(const FText& Label, TFunction<void()> Run);
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> Page;
	UPROPERTY(Transient) TObjectPtr<UHorizontalBox> Header;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Title;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Status;
	UPROPERTY(Transient) TObjectPtr<UPTOnScreenKeyboard> Keyboard;
	UPROPERTY(Transient) TObjectPtr<UScrollBox> Scroller;
	UPROPERTY(Transient) TArray<TObjectPtr<UPTIndexedButton>> Buttons;
	UPROPERTY(Transient) TArray<TObjectPtr<UTextBlock>> Labels;
	UPROPERTY(Transient) TMap<FString, TObjectPtr<UEditableTextBox>> Edits;
	UPROPERTY(Transient) TObjectPtr<UMultiLineEditableTextBox> BodyEdit;
	TArray<TFunction<void()>> Actions;
	TMap<FString, FString> Fields;
	TArray<FPTMailLine> Attachments;
	TFunction<void()> Confirmation;
	FText ConfirmationText;
	FText Message;
	FName Screen;
	FString SelectedMail;
	FString Editing;
	int32 EditingMax = 0;
	int32 Tab = 0;
	int32 Highlight = 0;
	int32 Generation = 0;
	bool bBusy = false;
	FDelegateHandle ScreenHandle;
	FDelegateHandle CloseHandle;
	FDelegateHandle ExchangeHandle;
};
