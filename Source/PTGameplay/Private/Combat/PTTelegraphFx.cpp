// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTTelegraphFx.h"
#include "Combat/PTCombatSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

namespace
{
	/** Custom Primitive Data index of Opacity in M_PT_Telegraph. */
	constexpr int32 OpacityCpdIndex = 0;
	constexpr float OutlineOpacity = 0.18f;
	constexpr float FillOpacity = 0.45f;
	/** The mark stays this long after the hit, so the eye links the two. */
	constexpr float LingerSeconds = 0.15f;
}

APTTelegraphFx::APTTelegraphFx()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	const auto MakePart = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Root);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetGenerateOverlapEvents(false);
		Part->SetUsingAbsoluteLocation(true);
		Part->SetUsingAbsoluteRotation(true);
		Part->SetUsingAbsoluteScale(true);
		Part->SetVisibility(false);
		return Part;
	};
	Outline = MakePart(TEXT("Outline"));
	Fill = MakePart(TEXT("Fill"));
}

FTransform APTTelegraphFx::GetPartTransform(const FPTMoveArea& Area, float Alpha, float Thickness)
{
	// The engine's basic shapes are 100 cm wide, long and tall, centered on their origin.
	const float T = FMath::Clamp(Alpha, 0.f, 1.f);
	const float Flat = Thickness / 100.f;
	const FVector Up = FVector::UpVector;
	const FVector Forward = Area.Forward.GetSafeNormal2D(UE_KINDA_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Lift(0.f, 0.f, Thickness);
	switch (Area.Shape)
	{
	case EPTMoveShape::Line:
	{
		// A cube stretched from the caster along the direction.
		const float Length = Area.Range * T;
		return FTransform(Forward.Rotation(), Area.Origin + Forward * Length * 0.5f + Lift, FVector(Length / 100.f, Area.Size / 100.f, Flat));
	}
	case EPTMoveShape::Cone:
	{
		// A cone lying on its side, its tip on the caster and its base at the end of the reach, squashed flat: the
		// mesh's Z (base to tip) runs back toward the caster, its X across.
		const float Length = Area.Range * T;
		const float Width = 2.f * Length * FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(Area.Size, 1.f, 170.f) * 0.5f));
		const FVector Across = FVector::CrossProduct(Up, Forward);
		return FTransform(FRotationMatrix::MakeFromZX(-Forward, Across).Rotator(), Area.Origin + Forward * Length * 0.5f + Lift, FVector(Width / 100.f, Flat, Length / 100.f));
	}
	default:
	{
		// A cylinder squashed flat: the circle, growing from its center.
		const float Diameter = Area.Size * 2.f * T;
		return FTransform(FRotator::ZeroRotator, Area.Origin + Lift, FVector(Diameter / 100.f, Diameter / 100.f, Flat));
	}
	}
}

void APTTelegraphFx::Play(const FPTMoveArea& InArea, float Seconds)
{
	Area = InArea;
	Duration = FMath::Max(Seconds, 0.05f);
	StartTime = GetWorld()->GetTimeSeconds();
	SetLifeSpan(Duration + LingerSeconds + 1.f); // a safety net: Step removes it first

	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	const FSoftObjectPath MeshPath = Area.Shape == EPTMoveShape::Line ? Settings->TelegraphLineMesh
		: Area.Shape == EPTMoveShape::Cone ? Settings->TelegraphConeMesh : Settings->TelegraphCircleMesh;
	const FSoftObjectPath MaterialPath = Settings->TelegraphMaterial;
	LoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad({ MeshPath, MaterialPath },
		FStreamableDelegate::CreateWeakLambda(this, [this, MeshPath, MaterialPath]()
		{
			UStaticMesh* Mesh = Cast<UStaticMesh>(MeshPath.ResolveObject());
			UMaterialInterface* Material = Cast<UMaterialInterface>(MaterialPath.ResolveObject());
			if (!Mesh)
			{
				return;
			}
			for (UStaticMeshComponent* Part : { Outline.Get(), Fill.Get() })
			{
				Part->SetStaticMesh(Mesh);
				for (int32 Slot = 0; Material && Slot < Part->GetNumMaterials(); ++Slot)
				{
					Part->SetMaterial(Slot, Material);
				}
				Part->SetVisibility(true);
			}
			Outline->SetCustomPrimitiveDataFloat(OpacityCpdIndex, OutlineOpacity);
			Fill->SetCustomPrimitiveDataFloat(OpacityCpdIndex, FillOpacity);
			Step();
		}));
	// A short timer instead of a tick (CLAUDE.md): an effect of about a second.
	GetWorldTimerManager().SetTimer(Timer, this, &ThisClass::Step, 1.f / 60.f, true);
}

void APTTelegraphFx::Step()
{
	const UPTCombatSettings* Settings = GetDefault<UPTCombatSettings>();
	const float Elapsed = static_cast<float>(GetWorld()->GetTimeSeconds() - StartTime);
	// A cosmetic actor with no collision: placing its parts directly is fine (rule 2 is about bodies that walk).
	Outline->SetWorldTransform(GetPartTransform(Area, 1.f, Settings->TelegraphThickness));
	Fill->SetWorldTransform(GetPartTransform(Area, FMath::Max(Elapsed / Duration, 0.02f), Settings->TelegraphThickness * 1.5f));
	if (Elapsed >= Duration + LingerSeconds)
	{
		GetWorldTimerManager().ClearTimer(Timer);
		Destroy();
	}
}
