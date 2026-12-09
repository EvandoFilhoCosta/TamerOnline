// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTWalletComponent.h"
#include "Items/PTItemCatalog.h"
#include "PTGameplay.h"
#include "Net/UnrealNetwork.h"

bool PTWallet::CanAdd(int64 Balance, int64 Amount, int64 Max)
{
	// Written without Balance + Amount, so it can't overflow whatever the numbers are.
	return Amount > 0 && Balance >= 0 && Balance <= Max && Amount <= Max - Balance;
}

bool PTWallet::CanSpend(int64 Balance, int64 Amount)
{
	return Amount > 0 && Amount <= Balance;
}

UPTWalletComponent::UPTWalletComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UPTWalletComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Private data (CLAUDE.md): only the owning player knows its balance.
	DOREPLIFETIME_CONDITION(UPTWalletComponent, Balance, COND_OwnerOnly);
}

bool UPTWalletComponent::Add(int64 Amount, const TCHAR* Reason)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("Wallet Add is server only"))
		|| !PTWallet::CanAdd(Balance, Amount, GetDefault<UPTItemSettings>()->WalletMax))
	{
		return false;
	}
	Balance += Amount;
	UE_LOG(LogPTGameplay, Log, TEXT("Wallet %s: +%lld (%s) -> %lld"), *GetNameSafe(GetOwner()), Amount, Reason, Balance);
	OnBalanceChanged.Broadcast();
	return true;
}

bool UPTWalletComponent::Spend(int64 Amount, const TCHAR* Reason)
{
	if (!ensureMsgf(GetOwner() && GetOwner()->HasAuthority(), TEXT("Wallet Spend is server only")) || !PTWallet::CanSpend(Balance, Amount))
	{
		return false;
	}
	Balance -= Amount;
	UE_LOG(LogPTGameplay, Log, TEXT("Wallet %s: -%lld (%s) -> %lld"), *GetNameSafe(GetOwner()), Amount, Reason, Balance);
	OnBalanceChanged.Broadcast();
	return true;
}

void UPTWalletComponent::OnRep_Balance()
{
	OnBalanceChanged.Broadcast();
}
