// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Engine/DeveloperSettings.h"
#include "PTNpcBarkWidget.generated.h"

class APTNpcActor;
class UBorder;
class UTextBlock;

/** The NPCs' short speech bubbles (ui.md 2.3). [/Script/PTUI.PTNpcBarkSettings] of DefaultGame.ini. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "PT NPC Speech Bubbles"))
class PTUI_API UPTNpcBarkSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** The player comes this close (cm) and the NPC says its line. */
	UPROPERTY(Config, EditAnywhere, Category = "Bubble", meta = (ClampMin = "0"))
	float Radius = 450.f;

	/** How long the bubble stays (s). */
	UPROPERTY(Config, EditAnywhere, Category = "Bubble", meta = (ClampMin = "0.5"))
	float Seconds = 3.5f;

	/** The same NPC says it again only after this long (s). */
	UPROPERTY(Config, EditAnywhere, Category = "Bubble", meta = (ClampMin = "0"))
	float Cooldown = 30.f;

	/** How high over the NPC's feet the bubble sits (cm). */
	UPROPERTY(Config, EditAnywhere, Category = "Bubble")
	float Height = 300.f;

	/** How high over a player's feet a chat line's bubble sits (cm; UPTChatBubblesWidget), just over the name. */
	UPROPERTY(Config, EditAnywhere, Category = "Bubble")
	float ChatHeight = 160.f;
};

/**
 * A short line over an NPC's head when the player walks up (PTDialogue "Bark.<DialogueId>"; an NPC with no line says
 * nothing). Local and cosmetic, like the NPC's glances: it never opens the conversation or changes the game. One
 * bubble at a time; none while a conversation is open. Timers only (a faster one only while a bubble shows).
 */
UCLASS()
class PTUI_API UPTNpcBarkWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** Whether an NPC at Distance may speak now (pure). */
	static bool ShouldSpeak(float Distance, float Radius, double Now, double LastSpoke, float Cooldown);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildLayout();
	void Look();
	void Place();
	void Hide();

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Bubble;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Line;

	TWeakObjectPtr<APTNpcActor> Speaker;
	double SpeakerUntil = 0.0;
	TMap<TWeakObjectPtr<APTNpcActor>, double> LastSpoke;
	FTimerHandle LookTimer;
	FTimerHandle PlaceTimer;
};
