// Copyright TamerOnline. All Rights Reserved.

#include "Net/PTServerRpcGuardComponent.h"
#include "Net/PTNetSettings.h"
#include "PTCore.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerState.h"

UPTServerRpcGuardComponent::UPTServerRpcGuardComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

bool UPTServerRpcGuardComponent::CheckRateLimit(const FGameplayTag& Action)
{
	if (!ensureMsgf(IsServer(), TEXT("CheckRateLimit is server only (called for %s)"), *Action.ToString()))
	{
		return false;
	}

	const FPTRateLimitRule& Rule = GetDefault<UPTNetSettings>()->GetRule(Action);
	if (RateLimiter.TryConsume(Action, GetNow(), Rule))
	{
		return true;
	}

	LogRejection(Action, EPTRpcRejectKind::RateLimited, TEXT("rate limit"));
	return false;
}

void UPTServerRpcGuardComponent::Reject(const FGameplayTag& Action, const TCHAR* Reason)
{
	LogRejection(Action, EPTRpcRejectKind::Invalid, Reason);
}

bool UPTServerRpcGuardComponent::IsServer() const
{
	const AActor* Owner = GetOwner();
	return Owner && Owner->HasAuthority();
}

double UPTServerRpcGuardComponent::GetNow() const
{
	// Real time: pause and time dilation must not refill or freeze the buckets.
	const UWorld* World = GetWorld();
	return World ? World->GetRealTimeSeconds() : 0.0;
}

FString UPTServerRpcGuardComponent::DescribePlayer() const
{
	const AController* Controller = Cast<AController>(GetOwner());
	const APlayerState* PlayerState = Controller ? Controller->PlayerState.Get() : nullptr;
	return PlayerState ? FString::Printf(TEXT("%s (%s)"), *PlayerState->GetPlayerName(), *GetNameSafe(Controller)) : GetNameSafe(GetOwner());
}

void UPTServerRpcGuardComponent::LogRejection(const FGameplayTag& Action, EPTRpcRejectKind Kind, const TCHAR* Reason)
{
	int32 Suppressed = 0;
	const double Interval = GetDefault<UPTNetSettings>()->ViolationLogInterval;
	if (!Rejections.Record(Action, Kind, GetNow(), Interval, Suppressed))
	{
		return;
	}

	const FPTRpcActionStats Stats = Rejections.GetStats(Action);
	// Mashing a key is honest behavior (Log); a call that fails validation is not (Warning). ADR-003.
	if (Kind == EPTRpcRejectKind::RateLimited)
	{
		UE_LOG(LogPTCore, Log, TEXT("RPC rejected: %s %s %s (+%d not logged; totals: rate limited %d, invalid %d)"),
			*DescribePlayer(), *Action.ToString(), Reason, Suppressed, Stats.RateLimited, Stats.Invalid);
	}
	else
	{
		UE_LOG(LogPTCore, Warning, TEXT("RPC rejected: %s %s invalid: %s (+%d not logged; totals: rate limited %d, invalid %d)"),
			*DescribePlayer(), *Action.ToString(), Reason, Suppressed, Stats.RateLimited, Stats.Invalid);
	}
}
