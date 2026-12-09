// Copyright TamerOnline. All Rights Reserved.

#include "SeasonPass/PTSeasonPass.h"
#include "Economy/PTMarketService.h"
#include "Framework/PTPersistence.h"
#include "PTGameplayTags.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Framework/PTPlayerState.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTWalletComponent.h"
#include "Tests/PTTestWorld.h"
#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTPersistenceTestPrivate
{
	/** What character_load would answer after character_save stored Saved (the database's side, in a few lines). */
	FString AsLoadAnswer(const FString& Saved, const FGuid& CharacterId, const FString& Name, int32 Version)
	{
		TSharedPtr<FJsonObject> In;
		FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Saved), In);
		const TSharedRef<FJsonObject> Out = MakeShared<FJsonObject>();
		Out->SetStringField(TEXT("id"), PTCharacterSnapshot::GuidToText(CharacterId));
		Out->SetStringField(TEXT("name"), Name);
		Out->SetNumberField(TEXT("version"), Version);
		Out->SetNumberField(TEXT("staff_role"), 0);
		for (const TCHAR* Field : { TEXT("trainer_level"), TEXT("money"), TEXT("region"), TEXT("pos"), TEXT("dex"), TEXT("flags"), TEXT("appearance"), TEXT("format"), TEXT("records") })
		{
			Out->SetField(Field, In->TryGetField(Field));
		}
		TArray<TSharedPtr<FJsonValue>> Creatures;
		for (const TSharedPtr<FJsonValue>& Value : In->GetArrayField(TEXT("creatures")))
		{
			const TSharedRef<FJsonObject> Row = MakeShared<FJsonObject>();
			Row->SetField(TEXT("place"), Value->AsObject()->TryGetField(TEXT("place")));
			Row->SetField(TEXT("slot"), Value->AsObject()->TryGetField(TEXT("slot")));
			Row->SetField(TEXT("data"), Value->AsObject()->TryGetField(TEXT("data")));
			Creatures.Add(MakeShared<FJsonValueObject>(Row));
		}
		Out->SetArrayField(TEXT("creatures"), Creatures);
		TArray<TSharedPtr<FJsonValue>> Items;
		for (const TSharedPtr<FJsonValue>& Value : In->GetArrayField(TEXT("items")))
		{
			Items.Add(Value->AsObject()->TryGetField(TEXT("data")));
		}
		Out->SetArrayField(TEXT("items"), Items);
		TArray<TSharedPtr<FJsonValue>> Mails;
		for (const TSharedPtr<FJsonValue>& Value : In->GetArrayField(TEXT("mail")))
		{
			Mails.Add(Value->AsObject()->TryGetField(TEXT("data")));
		}
		Out->SetArrayField(TEXT("mail"), Mails);
		FString Text;
		FJsonSerializer::Serialize(Out, TJsonWriterFactory<>::Create(&Text));
		return Text;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPersistenceSnapshotTest, "PT.Gameplay.Persistence.Snapshot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTPersistenceSnapshotTest::RunTest(const FString& Parameters)
{
	FPTTestWorld TestWorld;
	APTPlayerState* First = TestWorld.World->SpawnActor<APTPlayerState>();
	APTPlayerState* Second = TestWorld.World->SpawnActor<APTPlayerState>();
	if (!TestNotNull(TEXT("PlayerState"), First) || !TestNotNull(TEXT("PlayerState"), Second))
	{
		return false;
	}
	const FGuid CharacterId = FGuid::NewGuid();
	First->SetCharacter(CharacterId, 4);
	First->SetTrainerLevel(12);
	First->GetWallet()->Add(123456789012LL, TEXT("test"));
	First->SetCharacterFlag(TEXT("starter"));
	First->GetSeasonPass()->Restore({ { TEXT("Pass.History.Xp"), 300 }, { TEXT("Pass.History.Claimed.1"), 1 },
		{ TEXT("Pass.History.Event.Quest.First"), 1 } });

	FPTCreatureInstance Lead;
	Lead.InstanceId = FGuid::NewGuid();
	Lead.SpeciesId = 4;
	Lead.Nickname = TEXT("Flame \"the\" first");
	Lead.CurrentHP = 321.5f;
	Lead.CurrentMP = 12.f;
	Lead.bShiny = true;
	Lead.Potential[1] = EPTPotentialTier::Regular;
	Lead.Enhancement[0] = 3;
	Lead.EquippedMoves[0] = 1;
	Lead.EquippedMoves[PTCreature::NumMoveSlots - 1] = 9;
	Lead.TaughtMoves = { 7, 8 };
	Lead.BonusMovePoints = 2;
	Lead.Statuses = { { PTTags::Status_Burn, 7.5f } }; // carried in the ball (the owner, 18/10)
	Lead.OriginalTrainerId = CharacterId;
	Lead.CaughtAt = FDateTime(2026, 10, 13, 8, 30, 0);
	Lead.BallType = 11;
	FPTCreatureInstance Stored = Lead;
	Stored.InstanceId = FGuid::NewGuid();
	Stored.SpeciesId = 5;
	Stored.bShiny = false;
	TestTrue(TEXT("The team takes the record"), First->GetCreatureTeam()->AddCreature(Lead) == EPTTeamAddResult::Added);
	TestTrue(TEXT("The depot takes the record"), First->GetCreatureDepot()->AddCreature(Stored) == EPTTeamAddResult::Added);

	FPTItemInstance Potion;
	Potion.InstanceId = FGuid::NewGuid();
	Potion.ItemId = 1;
	Potion.Count = 7;
	Potion.Location = FPTItemLocation(EPTContainerKind::Bag, 3);
	FPTItemInstance InDepot = Potion;
	InDepot.InstanceId = FGuid::NewGuid();
	InDepot.ItemId = 10;
	InDepot.Location = FPTItemLocation(EPTContainerKind::Depot, 0);
	First->GetInventory()->RestoreItems({ Potion, InDepot });
	// A system mail that waits (with an item inside it) and an opened chest.
	const FGuid MailId = First->GetInventory()->SendSystemMail(TEXT("Overflow"), {}, 77);
	FPTItemInstance Mailed = Potion;
	Mailed.InstanceId = FGuid::NewGuid();
	Mailed.ItemId = 2;
	Mailed.Location = FPTItemLocation(EPTContainerKind::Mail, INDEX_NONE, MailId);
	TArray<FPTItemInstance> WithMail = First->GetInventory()->GetItems();
	WithMail.Add(Mailed);
	First->GetInventory()->RestoreItems(WithMail);
	First->AddRecord(TEXT("chest.L_Dev.Chest_Test"));
	// The Market's notes (week list item 6): an unconfirmed listing, kept as counters "Market.*".
	const FGuid MarketRequest = FGuid::NewGuid();
	First->GetMarketNotes().Add(PTMarketNotes::SellItem(MarketRequest), 1);
	First->GetMarketNotes().Add(PTMarketNotes::SellCount(MarketRequest), 2);
	First->GetDex()->MarkSeen(7);
	First->GetDex()->MarkCaught(4, /*bShiny*/ true);
	TestTrue(TEXT("A seen species is registered once"), First->GetDex()->MarkRegistered(4) && !First->GetDex()->MarkRegistered(4));
	TestFalse(TEXT("A species never seen can't be registered"), First->GetDex()->MarkRegistered(150));

	const FPTCharacterSnapshot Taken = PTCharacterSnapshot::Capture(*First);
	const FString Saved = PTCharacterSnapshot::ToSaveJson(Taken);
	TestEqual(TEXT("The same character gives the same text (an unchanged character is not saved again)"), PTCharacterSnapshot::ToSaveJson(PTCharacterSnapshot::Capture(*First)), Saved);
	TestTrue(TEXT("The save carries the typed columns the site reads"), Saved.Contains(TEXT("\"species_id\":4")) && Saved.Contains(TEXT("\"shiny\":true")) && Saved.Contains(TEXT("\"item_id\":10")));
	TestTrue(TEXT("Money is a whole number, however big"), Saved.Contains(TEXT("\"money\":123456789012")));

	FPTCharacterSnapshot Loaded;
	TestTrue(TEXT("The stored character is read back"), PTCharacterSnapshot::FromLoadJson(PTPersistenceTestPrivate::AsLoadAnswer(Saved, CharacterId, TEXT("Tester"), 5), Loaded));
	FPTCharacterSnapshot Nothing;
	TestFalse(TEXT("null is not a character"), PTCharacterSnapshot::FromLoadJson(TEXT("null"), Nothing));
	TestFalse(TEXT("an error answer is not a character"), PTCharacterSnapshot::FromLoadJson(TEXT("{\"message\":\"no_session\"}"), Nothing));

	PTCharacterSnapshot::Apply(*Second, Loaded);
	TestTrue(TEXT("The player is that character, at the stored version"), Second->GetCharacterId() == CharacterId && Second->GetSaveVersion() == 5);
	TestEqual(TEXT("Trainer level"), Second->GetTrainerLevel(), 12);
	TestTrue(TEXT("Pass counters survive the full save round trip"),
		Second->GetSeasonPass()->Xp(TEXT("History")) == 300
		&& Second->GetSeasonPass()->Claimed(TEXT("History"), 1)
		&& Second->GetSeasonPass()->Read(TEXT("Pass.History.Event.Quest.First")) == 1);
	TestTrue(TEXT("Money"), Second->GetWallet()->GetBalance() == 123456789012LL);
	TestTrue(TEXT("The once-per-character flag"), Second->HasCharacterFlag(TEXT("starter")));
	TestTrue(TEXT("The index keeps what was registered"), Second->GetDex()->IsRegistered(4) && !Second->GetDex()->IsRegistered(7));
	TestTrue(TEXT("The index: seen, caught and caught shiny"), Second->GetDex()->IsSeen(7) && !Second->GetDex()->IsCaught(7) && Second->GetDex()->IsCaughtShiny(4));
	TestEqual(TEXT("Items (two of the bag and depot, one inside the mail)"), Second->GetInventory()->GetItems().Num(), 3);
	TestTrue(TEXT("The save is written in the current format"), Saved.Contains(FString::Printf(TEXT("\"format\":%d"), PTCharacterSnapshot::CurrentFormat)));
	const FPTMailMessage* BackMail = Second->GetInventory()->FindMail(MailId);
	TestTrue(TEXT("The waiting mail is back, with its money and its subject"), BackMail && BackMail->Money == 77 && BackMail->Subject == FName(TEXT("Overflow")));
	const FPTItemInstance* BackMailed = Second->GetInventory()->FindItem(Mailed.InstanceId);
	TestTrue(TEXT("...and its item is still inside it"), BackMailed && BackMailed->Location.Kind == EPTContainerKind::Mail && BackMailed->Location.ParentId == MailId);
	TestTrue(TEXT("The Market's unconfirmed escrow comes back"), Second->GetMarketNotes().FindRef(PTMarketNotes::SellItem(MarketRequest)) == 1
		&& Second->GetMarketNotes().FindRef(PTMarketNotes::SellCount(MarketRequest)) == 2);
	TestTrue(TEXT("The opened chest stays opened"), Second->HasRecord(TEXT("chest.L_Dev.Chest_Test")) && !Second->HasRecord(TEXT("chest.L_Dev.Other")));
	const FPTItemInstance* BackPotion = Second->GetInventory()->FindItem(Potion.InstanceId);
	TestTrue(TEXT("An item keeps its id, count and place"), BackPotion && BackPotion->Count == 7 && BackPotion->Location.Slot == 3 && BackPotion->Location.Kind == EPTContainerKind::Bag);
	const FPTItemInstance* BackDepot = Second->GetInventory()->FindItem(InDepot.InstanceId);
	TestTrue(TEXT("An item of the depot stays in the depot"), BackDepot && BackDepot->Location.Kind == EPTContainerKind::Depot);

	const FPTCreatureInstance* Back = Second->GetCreatureTeam()->FindRecord(Lead.InstanceId);
	if (TestNotNull(TEXT("The creature of the team is in the team"), Back))
	{
		TestTrue(TEXT("Identity"), Back->SpeciesId == 4 && Back->Nickname == Lead.Nickname && Back->bShiny);
		TestTrue(TEXT("Vitals"), FMath::IsNearlyEqual(Back->CurrentHP, 321.5f) && FMath::IsNearlyEqual(Back->CurrentMP, 12.f));
		TestTrue(TEXT("Quality"), Back->Potential[1] == EPTPotentialTier::Regular && Back->Enhancement[0] == 3);
		TestTrue(TEXT("Moves: the first and the last slot, taught moves, bonus points"),
			Back->EquippedMoves[0] == 1 && Back->EquippedMoves[PTCreature::NumMoveSlots - 1] == 9 && Back->TaughtMoves == Lead.TaughtMoves && Back->BonusMovePoints == 2);
		TestTrue(TEXT("A status carried in the ball, with its seconds"), Back->Statuses.Num() == 1 && Back->Statuses[0].Status == PTTags::Status_Burn
			&& FMath::IsNearlyEqual(Back->Statuses[0].Seconds, 7.5f));
		TestTrue(TEXT("Origin"), Back->OriginalTrainerId == CharacterId && Back->CaughtAt == Lead.CaughtAt && Back->BallType == 11);
	}
	TestNotNull(TEXT("The creature of the depot is in the depot"), Second->GetCreatureDepot()->FindRecord(Stored.InstanceId));
	TestEqual(TEXT("...and only there"), Second->GetCreatureTeam()->Num(), 1);

	// Round trip: what the second player would save is what the first one saved.
	TestEqual(TEXT("Saving the loaded character gives the same data"), PTCharacterSnapshot::ToSaveJson(PTCharacterSnapshot::Capture(*Second)), Saved);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTPersistenceOldSavesTest, "PT.Gameplay.Persistence.OldSaves",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FPTPersistenceOldSavesTest::RunTest(const FString& Parameters)
{
	// A character exactly as the database answered it before the format number existed (format 1, 2026-10-13): no
	// "format", no "mail", no "records". It must keep loading for ever; this text is never edited, only added to.
	const TCHAR* Format1 = TEXT("{\"id\":\"0f8fad5b-d9cb-469f-a165-70867728950e\",\"name\":\"Oldtimer\",\"body\":0,\"appearance\":{},")
		TEXT("\"trainer_level\":7,\"money\":1234,\"region\":\"L_Starter\",\"pos\":[10,-20,30],")
		TEXT("\"dex\":[{\"SpeciesId\":4,\"bCaught\":true,\"bCaughtShiny\":false}],\"flags\":{\"starter\":true},\"version\":9,\"staff_role\":0,")
		TEXT("\"creatures\":[{\"place\":0,\"slot\":0,\"data\":{\"InstanceId\":\"0F8FAD5BD9CB469FA16570867728950F\",\"SpeciesId\":4,\"Nickname\":\"Flame\",\"CurrentHP\":300,\"bShiny\":true}}],")
		TEXT("\"items\":[{\"InstanceId\":\"0f8fad5b-d9cb-469f-a165-708677289510\",\"ItemId\":1,\"Count\":5,\"Binding\":0,\"Kind\":0,\"ParentId\":\"\",\"Slot\":2}]}");
	FPTCharacterSnapshot Old;
	if (!TestTrue(TEXT("A format 1 save loads"), PTCharacterSnapshot::FromLoadJson(Format1, Old)))
	{
		return false;
	}
	TestEqual(TEXT("It is known as format 1"), Old.Format, 1);
	TestTrue(TEXT("The character"), Old.Name == TEXT("Oldtimer") && Old.TrainerLevel == 7 && Old.Money == 1234 && Old.Version == 9 && Old.Region == TEXT("L_Starter"));
	TestTrue(TEXT("Its creature"), Old.Team.Num() == 1 && Old.Team[0].SpeciesId == 4 && Old.Team[0].Nickname == TEXT("Flame") && Old.Team[0].bShiny);
	TestTrue(TEXT("Its item"), Old.Items.Num() == 1 && Old.Items[0].Count == 5 && Old.Items[0].Location.Slot == 2);
	TestTrue(TEXT("Its index and its marks"), Old.Dex.Num() == 1 && Old.Flags.Contains(FName(TEXT("starter"))));
	TestTrue(TEXT("What did not exist then starts empty"), Old.Mails.IsEmpty() && Old.Records.IsEmpty());
	TestTrue(TEXT("Saved again, it is written in the current format"), PTCharacterSnapshot::ToSaveJson(Old).Contains(FString::Printf(TEXT("\"format\":%d"), PTCharacterSnapshot::CurrentFormat)));

	// A save of a format this build does not know yet is refused (an old server must never overwrite a newer save).
	FString Newer = Format1;
	Newer.ReplaceInline(TEXT("\"version\":9"), *FString::Printf(TEXT("\"version\":9,\"format\":%d"), PTCharacterSnapshot::CurrentFormat + 1));
	FPTCharacterSnapshot Refused;
	TestFalse(TEXT("A newer format is not loaded"), PTCharacterSnapshot::FromLoadJson(Newer, Refused));
	FString Same = Format1;
	Same.ReplaceInline(TEXT("\"version\":9"), *FString::Printf(TEXT("\"version\":9,\"format\":%d,\"records\":[\"chest.A.B\"]"), PTCharacterSnapshot::CurrentFormat));
	TestTrue(TEXT("The current format loads, with its records"), PTCharacterSnapshot::FromLoadJson(Same, Refused) && Refused.Records.Num() == 1);
	return true;
}

#endif
