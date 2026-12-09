// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PTTestTypes.h"
#include "PTTestBotLink.generated.h"

/**
 * Test harness only (never in Shipping): the line between the server's scenario controller and one bot.
 * The server adds it to each player controller; it replicates to that bot only (a controller is owner-only), carries
 * the current step down, and carries the bot's hello and check results up. It is not a player action and never
 * touches gameplay state, so it sits outside the ADR-003 RPC rules (ADR-009).
 */
UCLASS(ClassGroup = (TamerOnline), NotBlueprintable)
class UPTTestBotLink : public UActorComponent
{
	GENERATED_BODY()

public:
	UPTTestBotLink();

	/** Server: starts a step on this bot. */
	void ServerSetStep(int32 NewStep);

	/** Client: the step the server is on (0 = waiting). */
	int32 GetStep() const { return Step; }

	/** Client → server: which bot this controller drives (-PTBot=N). */
	UFUNCTION(Server, Reliable)
	void ServerHello(int32 InBotIndex);

	/** Client → server: the bot finished a step; its check results. */
	UFUNCTION(Server, Reliable)
	void ServerReportStep(int32 InStep, const TArray<FPTTestCheckResult>& Results);

	/** Server: the bot index from the hello (0 = not yet). */
	int32 GetBotIndex() const { return BotIndex; }

	/** Server: the report for a step, or null if it hasn't arrived. */
	const TArray<FPTTestCheckResult>* FindReport(int32 InStep) const { return Reports.Find(InStep); }

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UPROPERTY(Replicated)
	int32 Step = 0;

	int32 BotIndex = 0;
	TMap<int32, TArray<FPTTestCheckResult>> Reports;
};
