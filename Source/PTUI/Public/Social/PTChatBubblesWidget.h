// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Social/PTSocial.h"
#include "PTChatBubblesWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UTextBlock;

/**
 * Chat lines over the speakers' heads (the owner, 18/10): a line said nearby or in the group shows a short bubble over
 * that player's character for this player. A group line only ever reaches the group's members (the server sends it
 * to them alone), so only they see its bubble. Local and cosmetic: one bubble per speaker, the newest line wins; the
 * bubble's look is the NPCs' (UPTNpcBarkWidget), its height and time are [/Script/PTUI.PTNpcBarkSettings].
 */
UCLASS()
class PTUI_API UPTChatBubblesWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** Does a line of this channel get a bubble (pure)? Nearby and group lines; never the world, a private line or a notice. */
	static bool ShowsBubble(EPTChatChannel Channel);
	/** The words a bubble shows (pure): at most MaxChars characters, cut with "...". */
	static FString BubbleText(const FString& Text, int32 MaxChars);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	struct FBubble
	{
		TWeakObjectPtr<APawn> Speaker;
		TObjectPtr<UBorder> Frame;
		TObjectPtr<UTextBlock> Line;
		double Until = 0.0;
	};

	void HandleChat(EPTChatChannel Channel, const FString& From, const FString& Target, const FString& Text);
	void Place();

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Root;
	/** The bubble widgets, kept so they are not collected (one per speaker in Bubbles). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> Frames;
	TArray<FBubble> Bubbles;
	FDelegateHandle ChatHandle;
	FTimerHandle PlaceTimer;
};
