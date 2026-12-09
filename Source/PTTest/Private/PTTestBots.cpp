// Copyright TamerOnline. All Rights Reserved.

#include "PTTestBots.h"
#include "AbilitySystemComponent.h"
#include "Appearance/PTAppearanceComponent.h"
#include "Characters/PTTrainerCharacter.h"
#include "EngineUtils.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Interaction/PTInteractableComponent.h"
#include "Net/PTServerRpcGuardComponent.h"

namespace PTTestBots
{
	FString BotName(int32 Bot)
	{
		return FString::Printf(TEXT("PTBot%d"), Bot);
	}

	APTPlayerState* FindState(const UWorld* World, int32 Bot)
	{
		const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
		if (!GameState)
		{
			return nullptr;
		}
		const FString Name = BotName(Bot);
		for (APlayerState* State : GameState->PlayerArray)
		{
			if (State && State->GetPlayerName() == Name)
			{
				return Cast<APTPlayerState>(State);
			}
		}
		return nullptr;
	}

	APTTrainerCharacter* FindBody(const UWorld* World, int32 Bot)
	{
		const APTPlayerState* State = FindState(World, Bot);
		APTTrainerCharacter* Body = State ? State->GetPawn<APTTrainerCharacter>() : nullptr;
		return IsValid(Body) && !Body->IsActorBeingDestroyed() ? Body : nullptr;
	}

	float GetAttribute(const APTPlayerState* State, const FGameplayAttribute& Attribute)
	{
		const UAbilitySystemComponent* ASC = State ? State->GetAbilitySystemComponent() : nullptr;
		bool bFound = false;
		const float Value = ASC ? ASC->GetGameplayAttributeValue(Attribute, bFound) : 0.f;
		return bFound ? Value : -1.f;
	}

	const FPTAppearance* GetBodyAppearance(const APTTrainerCharacter* Body)
	{
		const UPTAppearanceComponent* Appearance = Body ? Body->GetAppearance() : nullptr;
		return Appearance ? &Appearance->GetAppearance() : nullptr;
	}

	UPTInteractableComponent* FindInteractable(const UWorld* World, const FString& Label)
	{
		if (!World)
		{
			return nullptr;
		}
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			bool bMatch = It->GetName() == Label;
#if WITH_EDITOR
			bMatch = bMatch || It->GetActorLabel() == Label;
#endif
			if (bMatch)
			{
				return It->FindComponentByClass<UPTInteractableComponent>();
			}
		}
		return nullptr;
	}

	FPTRpcActionStats GetStats(const APTPlayerController* Controller, const FGameplayTag& Action)
	{
		const UPTServerRpcGuardComponent* Guard = Controller ? Controller->GetRpcGuard() : nullptr;
		return Guard ? Guard->GetStats(Action) : FPTRpcActionStats();
	}

	FString Describe(const FPTAppearance& Appearance)
	{
		return Appearance.ToString();
	}
}
