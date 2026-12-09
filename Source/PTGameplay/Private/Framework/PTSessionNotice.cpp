// Copyright TamerOnline. All Rights Reserved.

#include "Framework/PTSessionNotice.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UPTSessionNotice* UPTSessionNotice::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<UPTSessionNotice>() : nullptr;
}

FText UPTSessionNotice::Take()
{
	const FText Taken = Text;
	Text = FText::GetEmpty();
	return Taken;
}
