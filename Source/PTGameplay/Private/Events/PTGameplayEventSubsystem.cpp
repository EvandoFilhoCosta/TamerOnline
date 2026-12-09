// Copyright TamerOnline. All Rights Reserved.

#include "Events/PTGameplayEventSubsystem.h"
#include "PTGameplay.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

UPTGameplayEventSubsystem* UPTGameplayEventSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UPTGameplayEventSubsystem>() : nullptr;
}

bool UPTGameplayEventSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

bool UPTGameplayEventSubsystem::CanPublish(const TCHAR* EventName) const
{
	const UWorld* World = GetWorld();
	if (!ensureMsgf(World && World->GetNetMode() != NM_Client, TEXT("Gameplay event %s published on a client"), EventName))
	{
		return false;
	}
	UE_LOG(LogPTGameplay, Verbose, TEXT("Event %s"), EventName);
	return true;
}

void UPTGameplayEventSubsystem::Publish(const FPTDamagedEvent& Event)
{
	if (CanPublish(TEXT("Damaged")))
	{
		Damaged.Broadcast(Event);
	}
}

void UPTGameplayEventSubsystem::Publish(const FPTDefeatedEvent& Event)
{
	if (CanPublish(TEXT("Defeated")))
	{
		Defeated.Broadcast(Event);
	}
}

void UPTGameplayEventSubsystem::Publish(const FPTCapturedEvent& Event)
{
	if (CanPublish(TEXT("Captured")))
	{
		Captured.Broadcast(Event);
	}
}

void UPTGameplayEventSubsystem::Publish(const FPTEvolvedEvent& Event)
{
	if (CanPublish(TEXT("Evolved")))
	{
		Evolved.Broadcast(Event);
	}
}

void UPTGameplayEventSubsystem::Publish(const FPTLootedEvent& Event)
{
	if (CanPublish(TEXT("Looted")))
	{
		Looted.Broadcast(Event);
	}
}

void UPTGameplayEventSubsystem::Publish(const FPTQuestCompletedEvent& Event)
{
	if (CanPublish(TEXT("QuestCompleted")))
	{
		QuestCompleted.Broadcast(Event);
	}
}
