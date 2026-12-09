// Copyright TamerOnline. All Rights Reserved.

#include "Combat/PTMoveShapes.h"
#include "Abilities/PTGA_Move.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Combat/PTTelegraphFx.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Creatures/PTCreatureVisualComponent.h"
#include "Creatures/PTMoveData.h"
#include "Misc/AutomationTest.h"
#include "PTTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTMoveShapesTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;

	UPTMoveData* MakeMove(EPTMoveShape Shape, float Range, float Size)
	{
		UPTMoveData* Move = NewObject<UPTMoveData>(GetTransientPackage());
		Move->Shape = Shape;
		Move->Range = Range;
		Move->ShapeSize = Size;
		return Move;
	}
}

/** M4 (Vol. 2 ch. 7.1): what a cone, a line and a circle cover on the ground, and where they are put. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveShapesGeometryTest, "PT.Gameplay.Move.Shapes", PTMoveShapesTest::Flags)

bool FPTMoveShapesGeometryTest::RunTest(const FString& Parameters)
{
	using namespace PTMoveShapesTest;
	const FVector Caster(100.f, 100.f, 50.f);
	const FVector Target(600.f, 100.f, 50.f); // 500 cm away, along +X

	// A cone: 60 degrees wide, 700 long, toward the target.
	const FPTMoveArea Cone = PTMoveShapes::Make(*MakeMove(EPTMoveShape::Cone, 700.f, 60.f), Caster, FVector::RightVector, &Target);
	TestTrue(TEXT("A cone points at its target, not where the caster looks"), Cone.Forward.Equals(FVector::ForwardVector, 0.001f));
	TestTrue(TEXT("Cone: the target is inside"), PTMoveShapes::Contains(Cone, Target, 0.f));
	TestTrue(TEXT("Cone: 25 degrees off axis is inside"), PTMoveShapes::Contains(Cone, Caster + FVector(400.f, 400.f * FMath::Tan(FMath::DegreesToRadians(25.f)), 0.f), 0.f));
	TestFalse(TEXT("Cone: 40 degrees off axis is outside"), PTMoveShapes::Contains(Cone, Caster + FVector(400.f, 400.f * FMath::Tan(FMath::DegreesToRadians(40.f)), 0.f), 0.f));
	TestFalse(TEXT("Cone: beyond its reach is outside"), PTMoveShapes::Contains(Cone, Caster + FVector(800.f, 0.f, 0.f), 0.f));
	TestTrue(TEXT("Cone: a body's width reaches into it"), PTMoveShapes::Contains(Cone, Caster + FVector(740.f, 0.f, 0.f), 50.f));
	TestFalse(TEXT("Cone: behind the caster is outside"), PTMoveShapes::Contains(Cone, Caster - FVector(200.f, 0.f, 0.f), 30.f));
	TestTrue(TEXT("Cone: height doesn't matter (measured on the ground)"), PTMoveShapes::Contains(Cone, Target + FVector(0.f, 0.f, 300.f), 0.f));

	// A line: 900 long, 140 wide.
	const FPTMoveArea Line = PTMoveShapes::Make(*MakeMove(EPTMoveShape::Line, 900.f, 140.f), Caster, FVector::RightVector, &Target);
	TestTrue(TEXT("Line: on the axis is inside"), PTMoveShapes::Contains(Line, Caster + FVector(850.f, 0.f, 0.f), 0.f));
	TestTrue(TEXT("Line: within half its width is inside"), PTMoveShapes::Contains(Line, Caster + FVector(300.f, 65.f, 0.f), 0.f));
	TestFalse(TEXT("Line: beside it is outside"), PTMoveShapes::Contains(Line, Caster + FVector(300.f, 100.f, 0.f), 0.f));
	TestTrue(TEXT("Line: a body's width reaches into it"), PTMoveShapes::Contains(Line, Caster + FVector(300.f, 100.f, 0.f), 40.f));
	TestFalse(TEXT("Line: past its end is outside"), PTMoveShapes::Contains(Line, Caster + FVector(1000.f, 0.f, 0.f), 0.f));
	TestFalse(TEXT("Line: behind the caster is outside"), PTMoveShapes::Contains(Line, Caster - FVector(100.f, 0.f, 0.f), 0.f));

	// A circle on the target, within the move's range; at the range's end when the target is farther.
	const FPTMoveArea OnTarget = PTMoveShapes::Make(*MakeMove(EPTMoveShape::Area, 600.f, 300.f), Caster, FVector::ForwardVector, &Target);
	TestTrue(TEXT("Area: centered on the target"), OnTarget.Origin.Equals(Target, 0.01f));
	TestTrue(TEXT("Area: a body 250 cm from the center is inside"), PTMoveShapes::Contains(OnTarget, Target + FVector(0.f, 250.f, 0.f), 0.f));
	TestFalse(TEXT("Area: a body 350 cm from the center is outside"), PTMoveShapes::Contains(OnTarget, Target + FVector(0.f, 350.f, 0.f), 0.f));
	TestFalse(TEXT("Area: the caster, 500 cm away, is outside"), PTMoveShapes::Contains(OnTarget, Caster, 0.f));
	const FPTMoveArea Clamped = PTMoveShapes::Make(*MakeMove(EPTMoveShape::Area, 200.f, 300.f), Caster, FVector::ForwardVector, &Target);
	TestEqual(TEXT("Area: no farther than the move's range"), static_cast<float>(FVector::Dist2D(Clamped.Origin, Caster)), 200.f, 0.01f);
	const FPTMoveArea Around = PTMoveShapes::Make(*MakeMove(EPTMoveShape::Area, 0.f, 450.f), Caster, FVector::ForwardVector, &Target);
	TestTrue(TEXT("Area with no range: around the caster"), Around.Origin.Equals(Caster, 0.01f));

	TestFalse(TEXT("A single-target move covers no area"), PTMoveShapes::Contains(PTMoveShapes::Make(*MakeMove(EPTMoveShape::Single, 900.f, 0.f), Caster, FVector::ForwardVector, &Target), Target, 50.f));

	// Which moves need a target, and how close the caster must get.
	TestTrue(TEXT("A single-target move needs a target"), PTMoveShapes::NeedsTarget(*MakeMove(EPTMoveShape::Single, 200.f, 0.f)));
	TestTrue(TEXT("A cone needs a target (its direction)"), PTMoveShapes::NeedsTarget(*MakeMove(EPTMoveShape::Cone, 700.f, 60.f)));
	TestTrue(TEXT("An area with a range needs a target (its center)"), PTMoveShapes::NeedsTarget(*MakeMove(EPTMoveShape::Area, 600.f, 300.f)));
	TestFalse(TEXT("An area around the caster needs none"), PTMoveShapes::NeedsTarget(*MakeMove(EPTMoveShape::Area, 0.f, 450.f)));
	TestFalse(TEXT("A move on itself needs none"), PTMoveShapes::NeedsTarget(*MakeMove(EPTMoveShape::Self, 0.f, 0.f)));
	TestEqual(TEXT("Reach of a cone: its range"), PTMoveShapes::GetReach(*MakeMove(EPTMoveShape::Cone, 700.f, 60.f)), 700.f);
	TestEqual(TEXT("Reach of an area: its range plus most of its radius"), PTMoveShapes::GetReach(*MakeMove(EPTMoveShape::Area, 600.f, 300.f)), 810.f, 0.01f);

	// The template that runs each shape.
	TestTrue(TEXT("Cone -> GA_Move_Cone"), PTMoves::GetAbilityClass(*MakeMove(EPTMoveShape::Cone, 700.f, 60.f)) == UPTGA_MoveCone::StaticClass());
	TestTrue(TEXT("Line -> GA_Move_Beam"), PTMoves::GetAbilityClass(*MakeMove(EPTMoveShape::Line, 900.f, 140.f)) == UPTGA_MoveBeam::StaticClass());
	TestTrue(TEXT("Area -> GA_Move_Area"), PTMoves::GetAbilityClass(*MakeMove(EPTMoveShape::Area, 600.f, 300.f)) == UPTGA_MoveArea::StaticClass());
	TestTrue(TEXT("Self -> GA_Move_Self"), PTMoves::GetAbilityClass(*MakeMove(EPTMoveShape::Self, 0.f, 0.f)) == UPTGA_MoveSelf::StaticClass());
	TestTrue(TEXT("Single, short -> melee"), PTMoves::GetAbilityClass(*MakeMove(EPTMoveShape::Single, 200.f, 0.f)) == UPTGA_MoveMelee::StaticClass());
	TestTrue(TEXT("Single, long -> projectile"), PTMoves::GetAbilityClass(*MakeMove(EPTMoveShape::Single, 900.f, 0.f)) == UPTGA_MoveProjectile::StaticClass());

	// A miss gives part of the cooldown back, never more than what is left.
	TestEqual(TEXT("Half of a 6 s cooldown"), PTMoveShapes::MissRefundSeconds(6.f, 0.5f, 5.5f), 3.f);
	TestEqual(TEXT("Never more than what is left"), PTMoveShapes::MissRefundSeconds(6.f, 0.5f, 1.2f), 1.2f);
	TestEqual(TEXT("No refund in the data: nothing"), PTMoveShapes::MissRefundSeconds(6.f, 0.f, 5.f), 0.f);
	TestEqual(TEXT("A fraction above 1 is the whole cooldown at most"), PTMoveShapes::MissRefundSeconds(6.f, 3.f, 10.f), 6.f);

	// The mark on the ground follows the same numbers (engine shapes are 100 cm).
	const FTransform Circle = APTTelegraphFx::GetPartTransform(OnTarget, 1.f, 2.f);
	TestEqual(TEXT("The circle's mark: its diameter"), static_cast<float>(Circle.GetScale3D().X), 6.f, 0.001f);
	const FTransform HalfLine = APTTelegraphFx::GetPartTransform(Line, 0.5f, 2.f);
	TestEqual(TEXT("The line's fill at half: half its length"), static_cast<float>(HalfLine.GetScale3D().X), 4.5f, 0.001f);
	TestEqual(TEXT("...starting at the caster"), static_cast<float>(FVector::Dist2D(HalfLine.GetLocation(), Caster)), 225.f, 0.01f);
	const FTransform FullCone = APTTelegraphFx::GetPartTransform(Cone, 1.f, 2.f);
	TestEqual(TEXT("The cone's mark: as long as its reach"), static_cast<float>(FullCone.GetScale3D().Z), 7.f, 0.001f);
	TestEqual(TEXT("...and as wide as its angle at the end"), static_cast<float>(FullCone.GetScale3D().X), 2.f * 700.f * FMath::Tan(FMath::DegreesToRadians(30.f)) / 100.f, 0.001f);

	// DitherFade: linear, clamped, at once with no duration.
	TestEqual(TEXT("A fade half way"), PTCreatureVisuals::ComputeFade(0.f, 1.f, 0.75f, 1.5f), 0.5f, 0.0001f);
	TestEqual(TEXT("A fade that is over"), PTCreatureVisuals::ComputeFade(0.f, 1.f, 9.f, 1.5f), 1.f);
	TestEqual(TEXT("A fade with no duration is immediate"), PTCreatureVisuals::ComputeFade(1.f, 0.f, 0.f, 0.f), 0.f);

	// The telegraph cue: Size and Range travel as one float and come back whole (a Range of 700 used to arrive as 0).
	float Size = 0.f;
	float Range = 0.f;
	PTMoveShapes::UnpackSizeAndRange(PTMoveShapes::PackSizeAndRange(60.f, 700.f), Size, Range);
	TestTrue(TEXT("A cone of 60 degrees and 700 cm survives the cue"), Size == 60.f && Range == 700.f);
	PTMoveShapes::UnpackSizeAndRange(PTMoveShapes::PackSizeAndRange(349.6f, 0.f), Size, Range);
	TestTrue(TEXT("An area with no range: rounded to the whole centimeter"), Size == 350.f && Range == 0.f);
	PTMoveShapes::UnpackSizeAndRange(PTMoveShapes::PackSizeAndRange(99999.f, -5.f), Size, Range);
	TestTrue(TEXT("Out of range values are clamped, never wrapped"), Size == static_cast<float>(PTMoveShapes::MaxPackedUnit) && Range == 0.f);
	PTMoveShapes::UnpackSizeAndRange(PTMoveShapes::PackSizeAndRange(4095.f, 4095.f), Size, Range);
	TestTrue(TEXT("The largest pair is still exact in a float"), Size == 4095.f && Range == 4095.f);
	return true;
}

/** M4: the move data has every shape, with a size where a shape needs one; and the equipped moves can be rearranged. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMoveShapesDataTest, "PT.Gameplay.Move.ShapeData", PTMoveShapesTest::Flags)

bool FPTMoveShapesDataTest::RunTest(const FString& Parameters)
{
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	Registry.ScanPathsSynchronous({ TEXT("/Game/TamerOnline/Data/Creatures") }, /*bForceRescan*/ false);
	TArray<FAssetData> Assets;
	Registry.GetAssetsByClass(UPTMoveData::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
	TMap<EPTMoveShape, int32> ByShape;
	for (const FAssetData& Asset : Assets)
	{
		const UPTMoveData* Move = Cast<UPTMoveData>(Asset.GetAsset());
		if (!Move)
		{
			continue;
		}
		ByShape.FindOrAdd(Move->Shape)++;
		const bool bShaped = Move->Shape == EPTMoveShape::Cone || Move->Shape == EPTMoveShape::Line || Move->Shape == EPTMoveShape::Area;
		TestTrue(*FString::Printf(TEXT("Move %d: a shaped move has a size, the others none"), Move->MoveId), bShaped == (Move->ShapeSize > 0.f));
		TestTrue(*FString::Printf(TEXT("Move %d: only a move on itself heals its user"), Move->MoveId), Move->SelfHealFraction <= 0.f || Move->Shape == EPTMoveShape::Self);
		TestTrue(*FString::Printf(TEXT("Move %d: the miss refund is a fraction"), Move->MoveId), Move->MissCooldownRefund >= 0.f && Move->MissCooldownRefund <= 1.f);
	}
	for (const EPTMoveShape Shape : { EPTMoveShape::Single, EPTMoveShape::Cone, EPTMoveShape::Line, EPTMoveShape::Area, EPTMoveShape::Self })
	{
		TestTrue(*FString::Printf(TEXT("At least one move of shape %d in the data"), static_cast<int32>(Shape)), ByShape.FindRef(Shape) > 0);
	}

	// Rearranging a record's six moves: a move is never equipped twice.
	FPTTestWorld TestWorld;
	AActor* Owner = TestWorld.World->SpawnActor<AActor>();
	UPTCreatureTeamComponent* Team = NewObject<UPTCreatureTeamComponent>(Owner);
	Team->RegisterComponent();
	FPTCreatureInstance Record;
	Record.InstanceId = FGuid::NewGuid();
	Record.SpeciesId = 4;
	Record.EquippedMoves[0] = 1;
	Record.EquippedMoves[1] = 2;
	Team->AddCreature(Record);
	TestTrue(TEXT("A new move goes into an empty slot"), Team->SetEquippedMove(Record.InstanceId, 2, 7));
	TestTrue(TEXT("Equipping a move that is already in another slot swaps the two"), Team->SetEquippedMove(Record.InstanceId, 0, 7));
	const FPTCreatureInstance* Now = Team->FindRecord(Record.InstanceId);
	TestTrue(TEXT("...so no move is equipped twice"), Now && Now->EquippedMoves[0] == 7 && Now->EquippedMoves[1] == 2 && Now->EquippedMoves[2] == 1);
	TestFalse(TEXT("A slot outside the bar is refused"), Team->SetEquippedMove(Record.InstanceId, PTCreature::NumMoveSlots, 7));
	TestFalse(TEXT("An unknown record is refused"), Team->SetEquippedMove(FGuid::NewGuid(), 0, 7));
	return true;
}

#endif
