// Copyright TamerOnline. All Rights Reserved.

#include "Net/PTNetSettings.h"
#include "Net/PTNetTags.h"
#include "Net/PTRateLimiter.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTTokenBucketTest, "PT.Core.Net.TokenBucket",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTTokenBucketTest::RunTest(const FString& Parameters)
{
	FPTRateLimitRule Rule;
	Rule.Burst = 2;
	Rule.RefillPerSecond = 0.5f; // one token every 2 s

	FPTTokenBucket Bucket;
	TestTrue(TEXT("A new bucket starts full: 1st call passes"), Bucket.TryConsume(10.0, Rule));
	TestTrue(TEXT("2nd call in the burst passes"), Bucket.TryConsume(10.0, Rule));
	TestFalse(TEXT("3rd call at once is limited"), Bucket.TryConsume(10.0, Rule));
	TestFalse(TEXT("1 s later there is only half a token"), Bucket.TryConsume(11.0, Rule));
	TestTrue(TEXT("2 s after the burst one token is back"), Bucket.TryConsume(12.0, Rule));
	TestFalse(TEXT("...and only one"), Bucket.TryConsume(12.0, Rule));

	TestTrue(TEXT("A long wait refills"), Bucket.TryConsume(1000.0, Rule));
	TestTrue(TEXT("...up to the burst"), Bucket.TryConsume(1000.0, Rule));
	TestFalse(TEXT("...and never beyond it"), Bucket.TryConsume(1000.0, Rule));

	TestFalse(TEXT("Time going backwards gives no tokens"), Bucket.TryConsume(500.0, Rule));
	TestFalse(TEXT("...nor does coming back to the old time"), Bucket.TryConsume(1000.0, Rule));

	FPTRateLimitRule NoRefill;
	NoRefill.Burst = 1;
	NoRefill.RefillPerSecond = 0.f;
	FPTTokenBucket OneShot;
	TestTrue(TEXT("Burst 1 without refill: first call passes"), OneShot.TryConsume(0.0, NoRefill));
	TestFalse(TEXT("Burst 1 without refill: never again"), OneShot.TryConsume(1000.0, NoRefill));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTRateLimiterTest, "PT.Core.Net.RateLimiter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTRateLimiterTest::RunTest(const FString& Parameters)
{
	const FGameplayTag Emote = PTNetTags::Net_Action_Emote;
	const FGameplayTag Other = FGameplayTag::EmptyTag; // stands for any other action: buckets are keyed by tag

	FPTRateLimitRule Rule;
	Rule.Burst = 1;
	Rule.RefillPerSecond = 0.f;

	FPTRateLimiter Limiter;
	TestTrue(TEXT("Emote passes"), Limiter.TryConsume(Emote, 0.0, Rule));
	TestFalse(TEXT("Emote is now limited"), Limiter.TryConsume(Emote, 0.0, Rule));
	TestTrue(TEXT("Another action has its own bucket"), Limiter.TryConsume(Other, 0.0, Rule));

	// Rejections: two kinds, counted apart (ADR-003: rate-limited alone never leads to a kick), logs throttled.
	FPTRpcRejectTracker Tracker;
	int32 Suppressed = -1;
	TestTrue(TEXT("First rate-limited rejection is logged"), Tracker.Record(Emote, EPTRpcRejectKind::RateLimited, 0.0, 1.0, Suppressed));
	TestEqual(TEXT("...with nothing suppressed before it"), Suppressed, 0);
	TestFalse(TEXT("A second one within the interval is not logged"), Tracker.Record(Emote, EPTRpcRejectKind::RateLimited, 0.5, 1.0, Suppressed));
	TestFalse(TEXT("...nor a third"), Tracker.Record(Emote, EPTRpcRejectKind::RateLimited, 0.6, 1.0, Suppressed));
	TestTrue(TEXT("An invalid call has its own log throttle"), Tracker.Record(Emote, EPTRpcRejectKind::Invalid, 0.7, 1.0, Suppressed));
	TestTrue(TEXT("After the interval the next rate-limited one is logged"), Tracker.Record(Emote, EPTRpcRejectKind::RateLimited, 1.5, 1.0, Suppressed));
	TestEqual(TEXT("...reporting the two it held back"), Suppressed, 2);

	const FPTRpcActionStats Stats = Tracker.GetStats(Emote);
	TestEqual(TEXT("Rate-limited count"), Stats.RateLimited, 4);
	TestEqual(TEXT("Invalid count is separate"), Stats.Invalid, 1);
	TestEqual(TEXT("An action with no rejections has zero counts"), Tracker.GetStats(Other).RateLimited + Tracker.GetStats(Other).Invalid, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTNetSettingsTest, "PT.Core.Net.Settings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTNetSettingsTest::RunTest(const FString& Parameters)
{
	const UPTNetSettings* Settings = GetDefault<UPTNetSettings>();

	// DefaultGame.ini [/Script/PTCore.PTNetSettings]: the emote has its own, strict rule.
	const FPTRateLimitRule* EmoteRule = Settings->FindRule(PTNetTags::Net_Action_Emote);
	if (TestNotNull(TEXT("Net.Action.Emote has a rule in DefaultGame.ini"), EmoteRule))
	{
		TestEqual(TEXT("Emote burst"), EmoteRule->Burst, 2);
		TestEqual(TEXT("Emote refill"), EmoteRule->RefillPerSecond, 0.5f);
		TestTrue(TEXT("GetRule returns the emote's own rule"), &Settings->GetRule(PTNetTags::Net_Action_Emote) == EmoteRule);
	}

	// GetRule on an unlisted action falls back to DefaultRule; not called here because it logs a config warning.
	TestNull(TEXT("An unlisted action has no rule of its own"), Settings->FindRule(FGameplayTag::EmptyTag));
	TestTrue(TEXT("The default rule allows at least one call"), Settings->DefaultRule.Burst >= 1);
	TestTrue(TEXT("Rejections are logged at most once per interval"), Settings->ViolationLogInterval > 0.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
