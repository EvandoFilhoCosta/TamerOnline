// Copyright TamerOnline. All Rights Reserved.

#include "SeasonPass/PTSeasonPass.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"

const FPTSeasonPassDef* UPTSeasonPassSettings::Find(FName Id) const
{
	return Seasons.FindByPredicate([Id](const FPTSeasonPassDef& S) { return S.SeasonId == Id; });
}

const FPTSeasonPassDef* UPTSeasonPassSettings::Active(FDateTime Now) const
{
	return Seasons.FindByPredicate([Now](const FPTSeasonPassDef& S) { return PTSeasonPass::InWindow(S, Now); });
}

bool PTSeasonPass::InWindow(const FPTSeasonPassDef& Season, FDateTime Now)
{
	return !Season.SeasonId.IsNone() && Now >= Season.StartsAtUtc && Now < Season.EndsAtUtc;
}

int32 PTSeasonPass::Level(const FPTSeasonPassDef& Season, int32 Xp)
{
	int32 Result = 0;
	for (const int32 Threshold : Season.LevelXpThresholds)
	{
		if (Xp < Threshold)
		{
			break;
		}
		++Result;
	}
	return Result;
}

int32 PTSeasonPass::AddXp(const FPTSeasonPassDef& Season, int32 Xp, int32 Amount)
{
	const int32 Cap = Season.LevelXpThresholds.IsEmpty() ? 0 : Season.LevelXpThresholds.Last();
	return static_cast<int32>(FMath::Clamp<int64>(static_cast<int64>(Xp) + FMath::Max(Amount, 0), 0, Cap));
}

bool PTSeasonPass::CanClaim(const FPTSeasonPassDef& Season, int32 Xp, int32 RewardLevel,
	bool bClaimed, FDateTime Now)
{
	const FPTPassReward* Reward = Season.Rewards.FindByPredicate(
		[RewardLevel](const FPTPassReward& R) { return R.Level == RewardLevel; });
	return InWindow(Season, Now) && RewardLevel > 0 && Level(Season, Xp) >= RewardLevel
		&& !bClaimed && Reward && Reward->ItemId > 0 && Reward->Count > 0;
}

FName PTSeasonPass::Key(FName Season, const FString& Suffix)
{
	return FName(*(TEXT("Pass.") + Season.ToString() + TEXT(".") + Suffix));
}

FName PTSeasonPass::DefeatId(const AActor& Victim)
{
	static const FString Session = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	return FName(*(Session + TEXT(".") + Victim.GetPathName()));
}

UPTSeasonPassComponent::UPTSeasonPassComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UPTSeasonPassComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UPTSeasonPassComponent, Counters, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UPTSeasonPassComponent, ClockUnix, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UPTSeasonPassComponent, ClockWorldSeconds, COND_OwnerOnly);
}

void UPTSeasonPassComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetOwner()->HasAuthority())
	{
		ClockUnix = FDateTime::UtcNow().ToUnixTimestamp();
		ClockWorldSeconds = GetWorld()->GetTimeSeconds();
	}
}

FDateTime UPTSeasonPassComponent::NowUtc() const
{
	if (GetOwner()->HasAuthority())
	{
		return FDateTime::UtcNow();
	}
	const AGameStateBase* State = GetWorld()->GetGameState();
	const double Elapsed = State ? State->GetServerWorldTimeSeconds() - ClockWorldSeconds : 0.0;
	return FDateTime::FromUnixTimestamp(ClockUnix) + FTimespan::FromSeconds(FMath::Max(Elapsed, 0.0));
}

int32 UPTSeasonPassComponent::Read(FName Key) const
{
	const FPTPassCounter* Found = Counters.Items.FindByPredicate(
		[Key](const FPTPassCounter& C) { return C.Key == Key; });
	return Found ? Found->Value : ServerCounters.FindRef(Key);
}

void UPTSeasonPassComponent::Write(FName Key, int32 Value)
{
	const FString Name = Key.ToString();
	if (Name.Contains(TEXT(".Event.")) || Name.Contains(TEXT(".Source.")))
	{
		ServerCounters.Add(Key, Value);
		return;
	}
	FPTPassCounter* Found = Counters.Items.FindByPredicate(
		[Key](const FPTPassCounter& C) { return C.Key == Key; });
	if (!Found)
	{
		Found = &Counters.Items.AddDefaulted_GetRef();
		Found->Key = Key;
	}
	Found->Value = Value;
	Counters.MarkItemDirty(*Found);
}

int32 UPTSeasonPassComponent::Xp(FName Season) const
{
	return Read(PTSeasonPass::Key(Season, TEXT("Xp")));
}

bool UPTSeasonPassComponent::Claimed(FName Season, int32 RewardLevel) const
{
	return Read(PTSeasonPass::Key(Season, FString::Printf(TEXT("Claimed.%d"), RewardLevel))) != 0;
}

bool UPTSeasonPassComponent::Notify(FName Source, FName EventId)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || EventId.IsNone())
	{
		return false;
	}
	const FPTSeasonPassDef* Season = GetDefault<UPTSeasonPassSettings>()->Active(FDateTime::UtcNow());
	if (!Season)
	{
		return false;
	}
	const FPTPassXpRule* Rule = Season->XpRules.FindByPredicate(
		[Source](const FPTPassXpRule& R) { return R.Source == Source; });
	const FName CountKey = PTSeasonPass::Key(Season->SeasonId, TEXT("Source.") + Source.ToString());
	const FName EventKey = PTSeasonPass::Key(Season->SeasonId,
		TEXT("Event.") + Source.ToString() + TEXT(".") + EventId.ToString());
	const int32 Count = Read(CountKey);
	if (!Rule || Rule->Xp <= 0 || Read(EventKey) != 0 || (Rule->Limit > 0 && Count >= Rule->Limit))
	{
		return false;
	}
	Write(EventKey, 1);
	Write(CountKey, static_cast<int32>(FMath::Min<int64>(static_cast<int64>(Count) + 1, MAX_int32)));
	Write(PTSeasonPass::Key(Season->SeasonId, TEXT("Xp")), PTSeasonPass::AddXp(*Season, Xp(Season->SeasonId), Rule->Xp));
	return true;
}

bool UPTSeasonPassComponent::Claim(FName SeasonId, int32 RewardLevel)
{
	APTPlayerState* Player = Cast<APTPlayerState>(GetOwner());
	const FPTSeasonPassDef* Season = GetDefault<UPTSeasonPassSettings>()->Find(SeasonId);
	if (!Player || !Player->HasAuthority() || !Season || !Player->GetInventory() || bGrantInProgress
		|| !PTSeasonPass::CanClaim(*Season, Xp(SeasonId), RewardLevel, Claimed(SeasonId, RewardLevel), FDateTime::UtcNow()))
	{
		return false;
	}
	TGuardValue<bool> Guard(bGrantInProgress, true);
	const FPTPassReward* Reward = Season->Rewards.FindByPredicate(
		[RewardLevel](const FPTPassReward& R) { return R.Level == RewardLevel; });
	int32 Mailed = 0;
	const int32 Bag = Player->GetInventory()->GrantItem(Reward->ItemId, Reward->Count, TEXT("SeasonPass"), &Mailed);
	if (Bag + Mailed != Reward->Count)
	{
		return false;
	}
	// No async work between delivery and marker. Both are captured in the same character snapshot.
	Write(PTSeasonPass::Key(SeasonId, FString::Printf(TEXT("Claimed.%d"), RewardLevel)), 1);
	return true;
}

void UPTSeasonPassComponent::CaptureCounters(TMap<FName, int32>& Out) const
{
	Out.Append(ServerCounters);
	for (const FPTPassCounter& Counter : Counters.Items)
	{
		Out.Add(Counter.Key, Counter.Value);
	}
}

void UPTSeasonPassComponent::Restore(const TMap<FName, int32>& Saved)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	Counters.Items.Reset();
	ServerCounters.Reset();
	Counters.MarkArrayDirty();
	for (const TPair<FName, int32>& Counter : Saved)
	{
		if (Counter.Key.ToString().StartsWith(TEXT("Pass."))
			&& !Counter.Key.ToString().EndsWith(TEXT(".Premium")))
		{
			Write(Counter.Key, Counter.Value);
		}
	}
}
