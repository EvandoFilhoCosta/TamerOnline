// Copyright TamerOnline. All Rights Reserved.

#include "Characters/PTTrainerCharacter.h"
#include "Framework/PTPlayerController.h"
#include "Net/PTNetRelevancy.h"
#include "PTTestWorld.h"
#include "Misc/AutomationTest.h"
#include "UObject/UObjectIterator.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTNetRelevancyTest, "PT.Gameplay.Net.Relevancy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTNetRelevancyTest::RunTest(const FString& Parameters)
{
	// ADR-010: relevancy is measured from the viewer's body. The camera sits 13-19 m away (PTTrainerCharacter arm length).
	FPTTestWorld TestWorld;
	const FVector CameraOffset(0.f, 0.f, 1600.f);
	const float CullDistance = 1200.f;

	APTTrainerCharacter* Seen = TestWorld.World->SpawnActor<APTTrainerCharacter>(FVector::ZeroVector, FRotator::ZeroRotator);
	APTTrainerCharacter* ViewerBody = TestWorld.World->SpawnActor<APTTrainerCharacter>(FVector(500.f, 0.f, 0.f), FRotator::ZeroRotator);
	APTPlayerController* Viewer = TestWorld.World->SpawnActor<APTPlayerController>();
	if (!TestNotNull(TEXT("Seen trainer"), Seen) || !TestNotNull(TEXT("Viewer body"), ViewerBody) || !TestNotNull(TEXT("Viewer"), Viewer))
	{
		return false;
	}
	Seen->SetNetCullDistanceSquared(FMath::Square(CullDistance));

	// The helper: body first, then the view target, then the engine's view point.
	const FVector Camera = ViewerBody->GetActorLocation() + CameraOffset;
	TestEqual(TEXT("No body, no view target: the view point"), PTNetRelevancy::GetViewerLocation(Viewer, nullptr, Camera), Camera);
	TestEqual(TEXT("No body: the view target"), PTNetRelevancy::GetViewerLocation(Viewer, ViewerBody, Camera), ViewerBody->GetActorLocation());
	TestEqual(TEXT("A controller viewing itself: the view point"), PTNetRelevancy::GetViewerLocation(Viewer, Viewer, Camera), Camera);
	static_cast<AController*>(Viewer)->SetPawn(ViewerBody); // public on AController
	TestEqual(TEXT("With a body: the body"), PTNetRelevancy::GetViewerLocation(Viewer, Viewer, Camera), ViewerBody->GetActorLocation());

	// 5 m apart, camera 16 m up: the engine's camera distance would cull it, the body distance keeps it.
	TestFalse(TEXT("The camera alone is out of range (the case this guards)"), FVector::DistSquared(Camera, Seen->GetActorLocation()) < Seen->GetNetCullDistanceSquared());
	TestTrue(TEXT("Relevant from the body 5 m away"), Seen->IsNetRelevantFor(Viewer, ViewerBody, Camera));

	// 17 m apart: out of range even though the camera's view point is passed in.
	ViewerBody->SetActorLocation(FVector(1700.f, 0.f, 0.f));
	TestFalse(TEXT("Not relevant from the body 17 m away"), Seen->IsNetRelevantFor(Viewer, ViewerBody, ViewerBody->GetActorLocation() + CameraOffset));
	TestFalse(TEXT("Not relevant from the body even with the camera passed in close"), Seen->IsNetRelevantFor(Viewer, ViewerBody, FVector::ZeroVector));

	// Guard: every replicated, distance-culled native actor of ours must get the body rule. Today only APTCharacterBase
	// has it; a new class failing here needs the same IsNetRelevantFor override (docs/gdd/rede.md §3).
	for (TObjectIterator<UClass> It; It; ++It)
	{
		const UClass* Class = *It;
		if (!Class->IsChildOf<AActor>() || !Class->IsNative() || !Class->GetOutermost()->GetName().StartsWith(TEXT("/Script/PT")))
		{
			continue;
		}
		const AActor* Default = Class->GetDefaultObject<AActor>();
		if (Default->GetIsReplicated() && !Default->bAlwaysRelevant && !Default->bOnlyRelevantToOwner && !Default->bNetUseOwnerRelevancy)
		{
			TestTrue(*FString::Printf(TEXT("%s is distance-culled and measures from the viewer's body"), *Class->GetName()), Class->IsChildOf<APTCharacterBase>());
		}
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
