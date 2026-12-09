// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTCombatTextActor.h"
#include "Components/TextRenderComponent.h"
#include "PTGameplay.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "TimerManager.h"

APTCombatTextActor::APTCombatTextActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	SetCanBeDamaged(false);

	Text = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Text"));
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Text->SetCastShadow(false);
	RootComponent = Text;

	Caption = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Caption"));
	Caption->SetHorizontalAlignment(EHTA_Center);
	Caption->SetVerticalAlignment(EVRTA_TextCenter);
	Caption->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Caption->SetCastShadow(false);
	Caption->SetupAttachment(Text);
}

FText APTCombatTextActor::MainText(int32 Damage, PTCombat::EHitKind Kind)
{
	switch (Kind)
	{
	case PTCombat::EHitKind::Miss:
		return FText::FromStringTable(PTGameplayStringTables::Combat, TEXT("Miss"));
	case PTCombat::EHitKind::Immune:
		return FText::FromStringTable(PTGameplayStringTables::Combat, TEXT("Hit.Immune"));
	case PTCombat::EHitKind::Strong:
		return FText::Format(FText::FromStringTable(PTGameplayStringTables::Combat, TEXT("Hit.StrongNumber")), FText::AsNumber(Damage));
	default:
		return FText::AsNumber(Damage);
	}
}

FName APTCombatTextActor::CaptionKey(PTCombat::EHitKind Kind)
{
	return Kind == PTCombat::EHitKind::Strong ? FName(TEXT("Hit.Strong")) : Kind == PTCombat::EHitKind::Weak ? FName(TEXT("Hit.Weak")) : NAME_None;
}

void APTCombatTextActor::Show(int32 Damage, PTCombat::EHitKind Kind)
{
	const bool bStrong = Kind == PTCombat::EHitKind::Strong;
	const FColor Color = bStrong ? StrongColor : Kind == PTCombat::EHitKind::Weak ? WeakColor : Kind == PTCombat::EHitKind::Immune ? ImmuneColor
		: Kind == PTCombat::EHitKind::Miss ? MissColor : HitColor;
	const float Size = WorldSize * (bStrong ? StrongScale : Kind == PTCombat::EHitKind::Normal ? 1.f : WeakScale);
	Text->SetText(MainText(Damage, Kind));
	Text->SetTextRenderColor(Color);
	Text->SetWorldSize(Size);
	const FName Key = CaptionKey(Kind);
	Caption->SetVisibility(!Key.IsNone());
	if (!Key.IsNone())
	{
		Caption->SetText(FText::FromStringTable(PTGameplayStringTables::Combat, Key.ToString()));
		Caption->SetTextRenderColor(Color);
		Caption->SetWorldSize(Size * CaptionScale);
		Caption->SetRelativeLocation(FVector(0.f, 0.f, -Size * 0.75f));
	}
	FaceLocalCamera();

	Elapsed = 0.f;
	GetWorldTimerManager().SetTimer(RiseTimer, this, &ThisClass::StepRise, 1.f / UpdateRate, true);
}

FText APTCombatTextActor::HealText(int32 Amount)
{
	return FText::Format(FText::FromStringTable(PTGameplayStringTables::Combat, TEXT("Heal.Number")), FText::AsNumber(Amount));
}

void APTCombatTextActor::ShowHeal(int32 Amount)
{
	Text->SetText(HealText(Amount));
	Text->SetTextRenderColor(HealColor);
	Text->SetWorldSize(WorldSize);
	Caption->SetVisibility(false);
	FaceLocalCamera();
	Elapsed = 0.f;
	GetWorldTimerManager().SetTimer(RiseTimer, this, &ThisClass::StepRise, 1.f / UpdateRate, true);
}

void APTCombatTextActor::ShowText(const FText& Line, PTCombat::EHitKind Kind)
{
	Text->SetText(Line);
	Text->SetTextRenderColor(Kind == PTCombat::EHitKind::Experience ? ExperienceColor : ItemColor);
	Text->SetWorldSize(WorldSize);
	Caption->SetVisibility(false);
	FaceLocalCamera();
	Elapsed = 0.f;
	GetWorldTimerManager().SetTimer(RiseTimer, this, &ThisClass::StepRise, 1.f / UpdateRate, true);
}

void APTCombatTextActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(RiseTimer);
	Super::EndPlay(EndPlayReason);
}

void APTCombatTextActor::FaceLocalCamera()
{
	// The top-down camera never rotates freely (ADR-002), so facing it once at spawn is enough.
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC && PC->PlayerCameraManager)
	{
		const FRotator CameraRotation = PC->PlayerCameraManager->GetCameraRotation();
		SetActorRotation(FRotator(-CameraRotation.Pitch, CameraRotation.Yaw + 180.f, 0.f));
	}
}

void APTCombatTextActor::StepRise()
{
	const float DeltaTime = 1.f / UpdateRate;
	Elapsed += DeltaTime;
	AddActorWorldOffset(FVector(0.f, 0.f, RiseSpeed * DeltaTime));
	if (Elapsed >= Lifetime)
	{
		Destroy();
	}
}
