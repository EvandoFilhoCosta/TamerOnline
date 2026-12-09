// Copyright TamerOnline. All Rights Reserved.

#include "Characters/PTCreatureCharacter.h"
#include "Characters/PTTrainerCharacter.h"
#include "Emote/PTEmoteComponent.h"
#include "Framework/PTPlayerController.h"
#include "Net/PTNetSettings.h"
#include "Net/PTNetTags.h"
#include "Net/PTServerRpcGuardComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTNetDefaultsTest, "PT.Gameplay.Net.Defaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTNetDefaultsTest::RunTest(const FString& Parameters)
{
	// Vol. 1 ch. 10 budgets (docs/gdd/rede.md): players 30, creatures 10, server at 30 Hz.
	const APTTrainerCharacter* Trainer = GetDefault<APTTrainerCharacter>();
	TestEqual(TEXT("Trainer net update frequency"), Trainer->GetNetUpdateFrequency(), 30.f);
	TestEqual(TEXT("Creature net update frequency"), GetDefault<APTCreatureCharacter>()->GetNetUpdateFrequency(), 10.f);

	int32 ServerTickRate = 0;
	TestTrue(TEXT("NetServerMaxTickRate is set for the IpNetDriver"),
		GConfig->GetInt(TEXT("/Script/OnlineSubsystemUtils.IpNetDriver"), TEXT("NetServerMaxTickRate"), ServerTickRate, GEngineIni));
	TestEqual(TEXT("NetServerMaxTickRate"), ServerTickRate, 30);

	// The emote example: the state lives in a replicated component; the gate lives on the controller, server side only.
	const UPTEmoteComponent* Emote = Trainer->GetEmote();
	if (TestNotNull(TEXT("Trainer has an Emote component"), Emote))
	{
		TestTrue(TEXT("Emote component replicates"), Emote->GetIsReplicated());
	}
	// Every player action has its own rule (a missing one falls back to the permissive DefaultRule).
	const UPTNetSettings* NetSettings = GetDefault<UPTNetSettings>();
	for (const FGameplayTag& Action : { PTNetTags::Net_Action_Emote.GetTag(), PTNetTags::Net_Action_SelectBody.GetTag(), PTNetTags::Net_Action_Interact.GetTag() })
	{
		TestNotNull(*FString::Printf(TEXT("%s has its own rate-limit rule"), *Action.ToString()), NetSettings->FindRule(Action));
	}

	const UPTServerRpcGuardComponent* Guard = GetDefault<APTPlayerController>()->GetRpcGuard();
	if (TestNotNull(TEXT("Controller has an RpcGuard"), Guard))
	{
		TestFalse(TEXT("RpcGuard is not replicated (server only)"), Guard->GetIsReplicated());
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
