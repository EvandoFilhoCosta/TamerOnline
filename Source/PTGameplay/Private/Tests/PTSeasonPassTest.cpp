// Copyright TamerOnline. All Rights Reserved.

#include "SeasonPass/PTSeasonPass.h"
#include "Framework/PTPlayerState.h"
#include "Tests/PTTestWorld.h"
#include "Items/PTItemCatalog.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPassRulesTest, "PT.Gameplay.SeasonPass.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTPassRulesTest::RunTest(const FString& Parameters)
{
	FPTSeasonPassDef Season;
	Season.SeasonId = TEXT("Test");
	Season.StartsAtUtc = FDateTime(2026, 1, 1);
	Season.EndsAtUtc = FDateTime(2026, 2, 1);
	Season.LevelXpThresholds = { 100, 200, 400 };
	FPTPassReward Reward;
	Reward.Level = 1;
	Reward.ItemId = 1;
	Reward.Count = 5;
	Season.Rewards.Add(Reward);
	const FDateTime Now(2026, 1, 15);
	TestFalse(TEXT("Before start"), PTSeasonPass::InWindow(Season, Season.StartsAtUtc - FTimespan(1)));
	TestTrue(TEXT("Start included"), PTSeasonPass::InWindow(Season, Season.StartsAtUtc));
	TestFalse(TEXT("End excluded"), PTSeasonPass::InWindow(Season, Season.EndsAtUtc));
	TestEqual(TEXT("No earned level at zero"), PTSeasonPass::Level(Season, 0), 0);
	TestEqual(TEXT("Exact threshold"), PTSeasonPass::Level(Season, 100), 1);
	TestEqual(TEXT("Cross several levels"), PTSeasonPass::Level(Season, 450), 3);
	TestEqual(TEXT("XP saturates without overflow"), PTSeasonPass::AddXp(Season, 399, MAX_int32), 400);
	TestEqual(TEXT("No XP loss"), PTSeasonPass::AddXp(Season, 150, -50), 150);
	TestTrue(TEXT("Earned free reward"), PTSeasonPass::CanClaim(Season, 100, 1, false, Now));
	TestFalse(TEXT("Below threshold"), PTSeasonPass::CanClaim(Season, 99, 1, false, Now));
	TestFalse(TEXT("Duplicate claim"), PTSeasonPass::CanClaim(Season, 100, 1, true, Now));
	TestFalse(TEXT("Expired claim"), PTSeasonPass::CanClaim(Season, 100, 1, false, Season.EndsAtUtc));
	TestFalse(TEXT("No reward defined"), PTSeasonPass::CanClaim(Season, 400, 2, false, Now));
	TestFalse(TEXT("Invalid level"), PTSeasonPass::CanClaim(Season, 400, 0, false, Now));
	TestTrue(TEXT("Separate season keys"), PTSeasonPass::Key(TEXT("A"), TEXT("Xp"))
		!= PTSeasonPass::Key(TEXT("B"), TEXT("Xp")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPassEventsTest, "PT.Gameplay.SeasonPass.Events",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTPassEventsTest::RunTest(const FString& Parameters)
{
	UPTSeasonPassSettings* Settings = GetMutableDefault<UPTSeasonPassSettings>();
	const TArray<FPTSeasonPassDef> Before = Settings->Seasons;
	FPTSeasonPassDef Season;
	Season.SeasonId = TEXT("EventTest");
	Season.StartsAtUtc = FDateTime::UtcNow() - FTimespan::FromDays(1);
	Season.EndsAtUtc = FDateTime::UtcNow() + FTimespan::FromDays(1);
	Season.LevelXpThresholds = { 100, 200, 300 };
	FPTPassXpRule Rule;
	Rule.Source = TEXT("Quest");
	Rule.Xp = 100;
	Rule.Limit = 2;
	Season.XpRules.Add(Rule);
	Settings->Seasons = { Season };
	{
		FPTTestWorld World;
		APTPlayerState* Player = World.World->SpawnActor<APTPlayerState>();
		UPTSeasonPassComponent* Pass = Player->GetSeasonPass();
		TestFalse(TEXT("Unknown source"), Pass->Notify(TEXT("ClientXp"), TEXT("A")));
		TestFalse(TEXT("Missing event id"), Pass->Notify(TEXT("Quest"), NAME_None));
		TestTrue(TEXT("One event"), Pass->Notify(TEXT("Quest"), TEXT("A")));
		TestFalse(TEXT("Repeated event"), Pass->Notify(TEXT("Quest"), TEXT("A")));
		TMap<FName, int32> Saved;
		Pass->CaptureCounters(Saved);
		Pass->Restore(Saved);
		TestFalse(TEXT("Replay after restore"), Pass->Notify(TEXT("Quest"), TEXT("A")));
		TestTrue(TEXT("Another event"), Pass->Notify(TEXT("Quest"), TEXT("B")));
		TestFalse(TEXT("Season source limit"), Pass->Notify(TEXT("Quest"), TEXT("C")));
		TestEqual(TEXT("Only two grants"), Pass->Xp(Season.SeasonId), 200);
		TestEqual(TEXT("Premium never granted"), Pass->Read(PTSeasonPass::Key(Season.SeasonId, TEXT("Premium"))), 0);
		TestFalse(TEXT("Unknown season claim"), Pass->Claim(TEXT("Other"), 1));
	}
	Settings->Seasons = Before;
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPassDataTest, "PT.Gameplay.SeasonPass.Data",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTPassDataTest::RunTest(const FString& Parameters)
{
	const TArray<FPTSeasonPassDef>& Seasons = GetDefault<UPTSeasonPassSettings>()->Seasons;
	TestFalse(TEXT("Configured seasons"), Seasons.IsEmpty());
	TSet<FName> Seen;
	for (const FPTSeasonPassDef& Season : Seasons)
	{
		TestFalse(TEXT("Season id is unique"), Seen.Contains(Season.SeasonId));
		Seen.Add(Season.SeasonId);
		TestTrue(TEXT("Stable short id"), !Season.SeasonId.IsNone() && Season.SeasonId.ToString().Len() <= 32);
		TestTrue(TEXT("Valid window"), Season.StartsAtUtc < Season.EndsAtUtc);
		int32 Last = 0;
		for (const int32 Threshold : Season.LevelXpThresholds)
		{
			TestTrue(TEXT("Strictly rising positive thresholds"), Threshold > Last);
			Last = Threshold;
		}
		TSet<int32> RewardLevels;
		for (const FPTPassReward& Reward : Season.Rewards)
		{
			TestFalse(TEXT("Only one grant per level"), RewardLevels.Contains(Reward.Level));
			RewardLevels.Add(Reward.Level);
			TestTrue(TEXT("Reward level in range"), Reward.Level > 0 && Reward.Level <= Season.LevelXpThresholds.Num());
			TestTrue(TEXT("Positive item and quantity"), Reward.ItemId > 0 && Reward.Count > 0);
		}
		TSet<FName> Sources;
		for (const FPTPassXpRule& Rule : Season.XpRules)
		{
			TestFalse(TEXT("One rule per source"), Sources.Contains(Rule.Source));
			Sources.Add(Rule.Source);
			TestTrue(TEXT("Valid rule"), Rule.Xp > 0 && Rule.Limit >= 0);
		}
		TestEqual(TEXT("Four play sources"), Sources.Num(), 4);
	}
	return true;
}

#endif
