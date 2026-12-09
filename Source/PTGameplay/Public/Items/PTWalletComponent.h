// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PTWalletComponent.generated.h"

namespace PTWallet
{
	/** May Amount be added to Balance without passing Max (pure)? Amount must be above 0. */
	PTGAMEPLAY_API bool CanAdd(int64 Balance, int64 Amount, int64 Max);

	/** May Amount be spent from Balance (pure)? Amount must be above 0 and covered. */
	PTGAMEPLAY_API bool CanSpend(int64 Balance, int64 Amount);
}

/**
 * The character's money (F2, Vol. 3 ch. 8.1): a 64-bit balance, never an item, on the PlayerState, replicated to the
 * owner only. The server is the only writer; every change is logged with its reason (the economy log table is Vol. 4).
 * Kept in memory for the session: persistence is M5. Premium currency is a separate ledger (later).
 */
UCLASS(ClassGroup = (TamerOnline), meta = (BlueprintSpawnableComponent))
class PTGAMEPLAY_API UPTWalletComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTWalletComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	int64 GetBalance() const { return Balance; }

	/** Server: adds Amount (above 0). False, and nothing changes, if the balance would pass UPTItemSettings::WalletMax. */
	bool Add(int64 Amount, const TCHAR* Reason);

	/** Server: spends Amount (above 0). False, and nothing changes, if the balance doesn't cover it. */
	bool Spend(int64 Amount, const TCHAR* Reason);

	/** Owner and server: the balance changed. */
	FSimpleMulticastDelegate OnBalanceChanged;

private:
	UFUNCTION()
	void OnRep_Balance();

	UPROPERTY(ReplicatedUsing = OnRep_Balance)
	int64 Balance = 0;
};
