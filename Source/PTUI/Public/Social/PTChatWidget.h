// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Social/PTSocial.h"
#include "PTChatWidget.generated.h"

class UBorder;
class UEditableTextBox;
class UTextBlock;
class UVerticalBox;
struct FKeyEvent;

/**
 * The chat box and the party invite card (ui.md 9.1 and 9.3; docs/UI/telas/Social.dc.html, Invites.dc.html).
 * It only shows what the server said (APTPlayerController::OnChat, OnSocialNotice, OnPartyInvite) and sends what the
 * player wrote through RequestChatLine; who hears a line, and every rule of a party, is the server's.
 * The window lets clicks through to the game: only its tabs, its text box and the card's buttons take the mouse.
 * Closed (the default) it is a small bubble in the corner with a dot when something arrived; Enter or a click on
 * the bubble opens it, Enter on an empty line or Esc closes it. An answer of the server to this player opens it.
 */
UCLASS()
class PTUI_API UPTChatWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** The String Table key of the line a notice writes in the chat ("Social.Notice.<Name>"). */
	static FString NoticeKey(EPTSocialNotice Notice);
	/** The String Table key of a channel's tab ("Chat.Tab.<Name>"). */
	static FString ChannelKey(EPTChatChannel Channel);
	/**
	 * Does the tab of Tab show this line (pure; F09 of 18/10)? A tab shows its own channel; a private line and the
	 * server's answers to this player show in every tab.
	 */
	static bool ShowsLine(EPTChatChannel Tab, EPTChatChannel LineChannel, bool bSystem);
	/** The most lines the window shows; older ones scroll away. */
	static constexpr int32 MaxShown = 9;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	struct FLine
	{
		EPTChatChannel Channel = EPTChatChannel::Say;
		bool bSystem = false;
		FString From;
		FString Target;
		FText Text;
	};

	void BuildLayout();
	void BuildInvite(class UOverlay* Root);
	void Refresh();
	void RefreshTabs();
	void RefreshInvite();
	void RefreshInviteGamepad(bool bCardUp);
	/** The window, or only its bubble in the corner (the default: the chat is out of the way until asked for). */
	void SetOpen(bool bInOpen);
	void FocusInput();
	void AddSystemLine(const FText& Text);
	void HandleChat(EPTChatChannel InChannel, const FString& From, const FString& Target, const FString& Text);
	void HandleNotice(EPTSocialNotice Notice, const FString& Name);
	void HandleInvite(const FString& From, float Seconds);
	void HandleClicked(int32 Index);
public:
	/** Every key, first (Enter opens the chat). */
	void HandleKeyDown(const FKeyEvent& Event);
private:
	UFUNCTION()
	void HandleCommitted(const FText& Text, ETextCommit::Type Method);

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> LinesBox;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> TabFrames;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UPTIndexedButton>> TabButtons;
	/** The line of the channels a player adds (under "+"), and its two labels. */
	UPROPERTY(Transient)
	TObjectPtr<class UHorizontalBox> ChannelsRow;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TradeToggleLabel;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HelpToggleLabel;
	FDelegateHandle ChannelsHandle;
	FDelegateHandle PrivateHandle;
	FDelegateHandle TradeHandle;
	/** The trade's talk tab is shown (from the trade's opening until its "x"). */
	bool bDealTab = false;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> CloseDealWidget;
	void HandleTradeView();
	/** Opens on a private line to Name: "/p Name " in the box, the cursor after it. */
	void StartPrivate(const FString& Name);
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ChannelTag;
	UPROPERTY(Transient)
	TObjectPtr<UEditableTextBox> Input;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> WindowBox;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> Bubble;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> UnreadDot;
	UPROPERTY(Transient)
	TObjectPtr<UWidget> InviteCard;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> InviteTitle;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> InviteSeconds;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> InviteAcceptLabel;
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> InviteDeclineLabel;

	TArray<FLine> Lines;
	bool bOpen = false;
	EPTChatChannel Channel = EPTChatChannel::Say;
	FDelegateHandle ChatHandle;
	FDelegateHandle NoticeHandle;
	FDelegateHandle InviteHandle;
	TSharedPtr<class IInputProcessor> KeyProcessor;
	FTimerHandle InviteTimer;
	double InviteEnd = 0.0;
	bool bInviteHasGamepad = false;
};
