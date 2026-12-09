// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PTSocialWidget.generated.h"

class UBorder;
class UEditableTextBox;
class UTextBlock;
class UVerticalBox;

/**
 * The Social panel, its Group tab (ui.md 9.1; docs/UI/telas/Social.dc.html): who is in the party, who leads, and the
 * buttons that ask the server (invite by name, remove, leave). It shows APTPlayerController::GetPartyNames and
 * decides nothing. Opened by the Start menu's Social tile (APTPlayerController::OnSocialToggle).
 * "Near you" lists the players in sight with an Invite button each: with the gamepad the right stick walks that
 * list and Interact invites, so nobody has to type a name (ADR-033).
 */
UCLASS()
class PTUI_API UPTSocialWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Whether the player called MyName leads the party Names (the server sends the leader first). */
	static bool IsLeader(const TArray<FString>& Names, const FString& MyName);
	/** Who the "near you" list offers: the players in sight, less this player and its party, by name. */
	static TArray<FString> PickNearby(const TArray<FString>& InSight, const TArray<FString>& Party, const FString& MyName);
	/** The gamepad's walk over a list of Num lines: one step, stopping at the ends. */
	static int32 MoveHighlight(int32 Index, int32 Delta, int32 Num);
	/** How many more friends may be asked (pure): under both the friends limit and the waiting requests limit. */
	static int32 FriendRoomLeft(int32 NumFriends, int32 NumSent, int32 MaxFriends, int32 MaxPending);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildLayout();
	void Refresh();
	void Toggle();
	void HandlePanelShouldClose(const UObject* Panel);
	void HandleClicked(int32 Index);
	void SendInvite();
	void SetTab(int32 InTab);
	void RefreshFriends();
	/** The requests tab: shown with its count while someone asked; a notice when a new one came (owner, 18/10). */
	void RefreshRequestsTab(int32 Incoming);
	/** On a timer, panel open or not: asks the backend for the lists again (a new request is noticed). */
	void CheckRequests();
	/** False (and a line saying why) when this account may not ask anyone more (the friends limits). */
	bool CanAskFriend();
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> TabLabels;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UPTIndexedButton>> TabButtons;
	int32 KnownIncoming = 0;
	double LastFriendsAsk = -1000.0;
	bool bRequestsLooked = false;
	FTimerHandle RequestsTimer;
	/** Whether Name is one of this account's friends (any of their characters), and whether that player is here now. */
	bool IsFriend(const FString& Name) const;
	bool IsHere(const FString& Name) const;
	void AskFriends();
	/** What the backend answered to a friends request: the lists again, or a line saying it did not work. */
	void HandleFriendsDone(bool bOk, const FString& ErrorKey);
	UFUNCTION()
	void HandleCommitted(const FText& Text, ETextCommit::Type Method);

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CountText;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LeaderText;
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> MembersBox;
	/** What the party shares (experience, loot, capture): the leader switches each one. */
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> OptionsBox;
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> NearbyBox;
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> FriendsBox;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FriendsNote;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> TabFrames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidget>> PartyWidgets;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidget>> NearWidgets;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidget>> FriendWidgets;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NearbyTitle;
	UPROPERTY(Transient)
	TObjectPtr<UEditableTextBox> InviteBox;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> LeaveButton;
	/** The words of the button beside the name box: "Invite" for the party, "Add" on the friends tab. */
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameButtonText;

	/** The party on screen: the controller's, or the preview's. */
	TArray<FString> Names;
	/** The players in sight who can be invited, as last listed. */
	TArray<FString> Nearby;
	/** The line of Nearby the gamepad is on. */
	int32 Highlight = 0;
	/** 0 the party, 1 who is near, 2 the friends (ADR-033). */
	int32 Tab = 0;
	FTimerHandle RefreshTimer;
	bool bPreview = false;
	FDelegateHandle ToggleHandle;
	FDelegateHandle PartyHandle;
	FDelegateHandle PanelCloseHandle;
};
