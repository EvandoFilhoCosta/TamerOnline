// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "PTPlayerMenuWidget.generated.h"

class UBorder;
class UTextBlock;
class UVerticalBox;

/**
 * The player menu (the owner, 18/10): Ctrl + the interact click (the right button) on another player opens, at the
 * cursor, a small menu of the game (not a window of the system) with Add friend, Invite to the group, Trade and a
 * private Message. Each line asks what the social panel already asks (the server and the backend decide); the menu
 * closes after a choice, on Esc, or with a click elsewhere. The gamepad and touch reach the same actions from the
 * social panel's "Near you" and "Friends" lists.
 */
UCLASS()
class PTUI_API UPTPlayerMenuWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** The menu's lines, in order (pure; their texts are PTUI "PlayerMenu.<line>"). */
	static TArray<FName> Lines();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void Open(const FString& Name, const FVector2D& Screen);
	void Close();
	void HandleClicked(int32 Index);

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Card;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Title;
	FString Who;
	FDelegateHandle MenuHandle;
};
