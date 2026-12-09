// Copyright TamerOnline. All Rights Reserved.

#include "PTTestBotLink.h"
#include "PTTest.h"
#include "Net/UnrealNetwork.h"

FString FPTTestCheckResult::ToLogLine() const
{
	return FString::Printf(TEXT("PTTEST %s | step=%s | bot=%d | check=%s | expected=%s | actual=%s"),
		bPassed ? TEXT("PASS") : TEXT("FAIL"), *Step, Bot, *Check, *Expected, *Actual);
}

UPTTestBotLink::UPTTestBotLink()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UPTTestBotLink::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UPTTestBotLink, Step);
}

void UPTTestBotLink::ServerSetStep(int32 NewStep)
{
	Step = NewStep;
}

void UPTTestBotLink::ServerHello_Implementation(int32 InBotIndex)
{
	if (BotIndex == 0 && InBotIndex >= 1 && InBotIndex <= PTM1::NumBots)
	{
		BotIndex = InBotIndex;
		UE_LOG(LogPTTest, Log, TEXT("%s is bot %d"), *GetNameSafe(GetOwner()), BotIndex);
	}
}

void UPTTestBotLink::ServerReportStep_Implementation(int32 InStep, const TArray<FPTTestCheckResult>& Results)
{
	Reports.Add(InStep, Results);
}
