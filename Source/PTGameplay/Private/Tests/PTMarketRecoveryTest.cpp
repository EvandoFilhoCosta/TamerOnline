// Copyright TamerOnline. All Rights Reserved.

#include "Economy/PTMarketService.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTMarketRecoveryTest, "PT.Gameplay.Economy.MarketRecovery",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter)

bool FPTMarketRecoveryTest::RunTest(const FString& Parameters)
{
	// Escrows written down before a call come back from the notes, whole.
	TMap<FName, int32> Notes;
	const FGuid Sell = FGuid::NewGuid();
	const FGuid Buy = FGuid::NewGuid();
	Notes.Add(PTMarketNotes::SellItem(Sell), 7);
	Notes.Add(PTMarketNotes::SellCount(Sell), 3);
	Notes.Add(PTMarketNotes::Buy(Buy), 1500);
	Notes.Add(TEXT("Quest.Other"), 9);
	const TArray<PTMarketNotes::FEscrow> Escrows = PTMarketNotes::Escrows(Notes);
	TestEqual(TEXT("Two escrows"), Escrows.Num(), 2);
	const PTMarketNotes::FEscrow* Listing = Escrows.FindByPredicate([](const PTMarketNotes::FEscrow& E) { return !E.bBuy; });
	const PTMarketNotes::FEscrow* Purchase = Escrows.FindByPredicate([](const PTMarketNotes::FEscrow& E) { return E.bBuy; });
	TestTrue(TEXT("The listing's items"), Listing && Listing->Request == Sell && Listing->ItemId == 7 && Listing->Count == 3);
	TestTrue(TEXT("The purchase's money"), Purchase && Purchase->Request == Buy && Purchase->Money == 1500);
	TestTrue(TEXT("Market notes are told apart"), PTMarketNotes::IsMarketNote(PTMarketNotes::Buy(Buy)) && !PTMarketNotes::IsMarketNote(TEXT("Quest.Other")));
	if (Listing && Purchase)
	{
		PTMarketNotes::Forget(Notes, *Listing);
		PTMarketNotes::Forget(Notes, *Purchase);
	}
	TestEqual(TEXT("Forgotten escrows leave only the other notes"), Notes.Num(), 1);

	// Delivery: a new row is granted; a granted row waits for a later landed save, then is acknowledged.
	FPTMarketReturnRow Money;
	Money.Id = FGuid::NewGuid();
	Money.Money = 950;
	FPTMarketReturnRow Items;
	Items.Id = FGuid::NewGuid();
	Items.ItemId = 7;
	Items.Count = 3;
	const TArray<FPTMarketReturnRow> Pending = { Money, Items };
	PTMarketNotes::FDeliveryPlan Plan = PTMarketNotes::PlanDelivery(Pending, Notes, 4);
	TestEqual(TEXT("Both rows granted the first time"), Plan.Grant.Num(), 2);
	TestEqual(TEXT("Nothing acknowledged yet"), Plan.Ack.Num(), 0);
	for (const FPTMarketReturnRow& Row : Plan.Grant)
	{
		Notes.Add(PTMarketNotes::Got(Row.Id), 4);
	}
	Plan = PTMarketNotes::PlanDelivery(Pending, Notes, 4);
	TestTrue(TEXT("No second grant, no ack before a save landed"), Plan.Grant.IsEmpty() && Plan.Ack.IsEmpty());
	Plan = PTMarketNotes::PlanDelivery(Pending, Notes, 5);
	TestTrue(TEXT("Acknowledged after a later save"), Plan.Grant.IsEmpty() && Plan.Ack.Num() == 2);
	PTMarketNotes::ForgetDelivered(Notes, Plan.Ack, Pending);
	TestEqual(TEXT("Acknowledged rows forget their notes"), Notes.Num(), 1);

	// A crash after the ack: the save still had a Got note of a row that is no longer pending.
	Notes.Add(PTMarketNotes::Got(Money.Id), 5);
	PTMarketNotes::ForgetDelivered(Notes, TArray<FGuid>(), { Items });
	TestFalse(TEXT("A stale Got note is dropped"), Notes.Contains(PTMarketNotes::Got(Money.Id)));

	// The doors' errors as the player's notices.
	TestEqual(TEXT("listing_not_open"), PTMarketNotes::RefusalOf(TEXT("listing_not_open")), EPTMarketNotice::NotFound);
	TestEqual(TEXT("price_changed"), PTMarketNotes::RefusalOf(TEXT("price_changed")), EPTMarketNotice::NotFound);
	TestEqual(TEXT("listing_limit"), PTMarketNotes::RefusalOf(TEXT("listing_limit")), EPTMarketNotice::TooManyLines);
	TestEqual(TEXT("own_listing"), PTMarketNotes::RefusalOf(TEXT("own_listing")), EPTMarketNotice::OwnLine);
	TestEqual(TEXT("not_seller"), PTMarketNotes::RefusalOf(TEXT("not_seller")), EPTMarketNotice::NotSeller);
	TestEqual(TEXT("price_too_high"), PTMarketNotes::RefusalOf(TEXT("price_too_high")), EPTMarketNotice::BadPrice);
	return true;
}

#endif
