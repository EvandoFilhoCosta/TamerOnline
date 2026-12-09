// Copyright TamerOnline. All Rights Reserved.

#include "World/PTGateVolume.h"
#include "Characters/PTTrainerCharacter.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTPartner.h"
#include "Framework/PTPlayerController.h"
#include "Framework/PTPlayerState.h"
#include "PTGameplay.h"
#include "Components/BoxComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

APTGateVolume::APTGateVolume()
{
	PrimaryActorTick.bCanEverTick = false;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(100.f, 300.f, 200.f));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Box->SetGenerateOverlapEvents(true);
	Box->SetCanEverAffectNavigation(false);
	SetRootComponent(Box);
}

void APTGateVolume::SetBoxExtent(const FVector& Extent)
{
	Box->SetBoxExtent(Extent);
}

void APTGateVolume::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Box->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleOverlap);
	}
}

void APTGateVolume::HandleOverlap(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	APTTrainerCharacter* Trainer = Cast<APTTrainerCharacter>(OtherActor);
	APTPlayerController* Controller = Trainer ? Cast<APTPlayerController>(Trainer->GetController()) : nullptr;
	const APTPlayerState* PS = Controller ? Controller->GetPlayerState<APTPlayerState>() : nullptr;
	if (!PS)
	{
		return;
	}
	const int32 Owned = (PS->GetCreatureTeam() ? PS->GetCreatureTeam()->Num() : 0) + (PS->GetCreatureDepot() ? PS->GetCreatureDepot()->Num() : 0);
	if (!ShouldTurnBack(Owned))
	{
		return;
	}
	Controller->StopMovement();
	if (UCharacterMovementComponent* Movement = Trainer->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}
	const FVector Back = GetActorLocation() + GetActorRotation().RotateVector(ReturnOffset);
	Trainer->TeleportTo(FVector(Back.X, Back.Y, Trainer->GetActorLocation().Z), Trainer->GetActorRotation(), /*bIsATest*/ false, /*bNoCheck*/ false);
	Controller->ClientPartnerNotice(static_cast<uint8>(EPTPartnerNotice::NeedPartnerFirst));
	UE_LOG(LogPTGameplay, Log, TEXT("%s was turned back at %s: no creature yet"), *PS->GetPlayerName(), *GetName());
}
