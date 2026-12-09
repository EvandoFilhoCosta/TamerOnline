// Copyright TamerOnline. All Rights Reserved.

#include "Framework/PTPersistence.h"
#include "SeasonPass/PTSeasonPass.h"
#include "Economy/PTMarketService.h"
#include "Social/PTGuild.h"
#include "Appearance/PTAppearanceSettings.h"
#include "Appearance/PTCharacterCreation.h"
#include "Items/PTQuickItems.h"
#include "Creatures/PTCreatureTeamComponent.h"
#include "Framework/PTPlayerState.h"
#include "Framework/PTPlayerController.h"
#include "Items/PTInventoryComponent.h"
#include "Items/PTWalletComponent.h"
#include "Quests/PTQuests.h"
#include "PTGameplay.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "JsonObjectConverter.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Subsystems/GameInstanceSubsystem.h"

namespace PTPersistencePrivate
{
	using FJsonArray = TArray<TSharedPtr<FJsonValue>>;

	template <typename TStruct>
	TSharedRef<FJsonObject> StructToJson(const TStruct& Value)
	{
		const TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		FJsonObjectConverter::UStructToJsonObject(TStruct::StaticStruct(), &Value, Object, 0, 0);
		return Object;
	}

	void AddCreatures(FJsonArray& Out, const TArray<FPTCreatureInstance>& Records, int32 Place)
	{
		for (int32 Slot = 0; Slot < Records.Num(); ++Slot)
		{
			const FPTCreatureInstance& Record = Records[Slot];
			const TSharedRef<FJsonObject> Row = MakeShared<FJsonObject>();
			Row->SetStringField(TEXT("id"), PTCharacterSnapshot::GuidToText(Record.InstanceId));
			Row->SetNumberField(TEXT("place"), Place);
			Row->SetNumberField(TEXT("slot"), Slot);
			Row->SetNumberField(TEXT("species_id"), Record.SpeciesId);
			Row->SetStringField(TEXT("nickname"), Record.Nickname);
			Row->SetBoolField(TEXT("shiny"), Record.bShiny);
			const TSharedRef<FJsonObject> Data = StructToJson(Record);
			Data->RemoveField(TEXT("GrowthStep"));
			Data->SetNumberField(TEXT("growth"), Record.GrowthStep);
			Row->SetObjectField(TEXT("data"), Data);
			Out.Add(MakeShared<FJsonValueObject>(Row));
		}
	}
}

IPTPersistence* IPTPersistence::Find(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	if (Instance)
	{
		for (UGameInstanceSubsystem* Subsystem : Instance->GetSubsystemArrayCopy<UGameInstanceSubsystem>())
		{
			if (IPTPersistence* Service = Cast<IPTPersistence>(Subsystem))
			{
				return Service;
			}
		}
	}
	return nullptr;
}

FString PTCharacterSnapshot::GuidToText(const FGuid& Id)
{
	return Id.ToString(EGuidFormats::DigitsWithHyphensLower);
}

FPTCharacterSnapshot PTCharacterSnapshot::Capture(const APTPlayerState& Player)
{
	FPTCharacterSnapshot Out;
	Out.CharacterId = Player.GetCharacterId();
	Out.Name = Player.GetPlayerName();
	Out.Version = Player.GetSaveVersion();
	Out.StaffRole = static_cast<int32>(Player.GetStaffRole());
	Out.TrainerLevel = Player.GetTrainerLevel();
	Out.TrainerXp = Player.GetTrainerXp();
	Out.Money = Player.GetWallet() ? Player.GetWallet()->GetBalance() : 0;
	Out.Region = Player.GetWorld() ? UWorld::RemovePIEPrefix(Player.GetWorld()->GetOutermost()->GetName()) : FString();
	Out.Region = FPackageName::GetShortName(Out.Region);
	// With no body right now (dead, or leaving) the last place a body was seen is kept.
	const APawn* Body = Player.GetPawn();
	Out.Position = Body ? Body->GetActorLocation() : Player.GetSavedSpot().Get(FVector::ZeroVector);
	Out.bHasAppearance = true;
	Out.Appearance = Player.GetAppearance();
	Out.Team = Player.GetCreatureTeam() ? Player.GetCreatureTeam()->GetRecords() : TArray<FPTCreatureInstance>();
	Out.Depot = Player.GetCreatureDepot() ? Player.GetCreatureDepot()->GetRecords() : TArray<FPTCreatureInstance>();
	Out.Items = Player.GetInventory() ? Player.GetInventory()->GetItems() : TArray<FPTItemInstance>();
	Out.Dex = Player.GetDex() ? Player.GetDex()->GetEntries() : TArray<FPTDexEntry>();
	Out.Flags = Player.GetCharacterFlags().Array();
	Out.Flags.Sort(FNameLexicalLess());
	if (Player.GetQuests())
	{
		Player.GetQuests()->CaptureCounters(Out.Counters);
	}
	// The quick items the character chose: a name each, only when something was chosen.
	for (int32 Slot = 1; Slot <= PTQuickItems::NumSlots; ++Slot)
	{
		if (const int32 ItemId = Player.GetQuickItem(Slot); ItemId != 0)
		{
			Out.Counters.Add(PTQuickItems::CounterName(Slot), ItemId);
		}
	}
	// The dungeon energy: two numbers by name, only once some was spent (a character that never spent any is full).
	int32 EnergyStored = 0;
	if (Player.GetChatChannels() != 0)
	{
		Out.Counters.Add(TEXT("ChatChannels"), Player.GetChatChannels());
	}
	int32 EnergyAtMinute = 0;
	Player.GetStoredEnergy(EnergyStored, EnergyAtMinute);
	if (EnergyAtMinute > 0)
	{
		Out.Counters.Add(TEXT("Energy"), EnergyStored);
		Out.Counters.Add(TEXT("EnergyAtMinute"), EnergyAtMinute);
	}
	// The Market's notes (escrows not yet confirmed, returns granted): counters "Market.*" (PTMarketNotes).
	Out.Counters.Append(Player.GetMarketNotes());
	Player.GetSeasonPass()->CaptureCounters(Out.Counters);
	Out.Format = CurrentFormat;
	Out.Mails = Player.GetInventory() ? Player.GetInventory()->GetMails() : TArray<FPTMailMessage>();
	Out.Records = Player.GetRecords().Array();
	Out.Records.Sort(FNameLexicalLess());
	return Out;
}

void PTCharacterSnapshot::Apply(APTPlayerState& Player, const FPTCharacterSnapshot& Snapshot)
{
	Player.SetCharacter(Snapshot.CharacterId, Snapshot.Version);
	Player.SetStaffRole(static_cast<EPTStaffRole>(FMath::Clamp(Snapshot.StaffRole, 0, static_cast<int32>(EPTStaffRole::GOD))));
	Player.SetTrainerLevel(Snapshot.TrainerLevel);
	Player.SetTrainerXp(Snapshot.TrainerXp);
	Player.GetSeasonPass()->Restore(Snapshot.Counters);
	{
		if (const int32* Channels = Snapshot.Counters.Find(TEXT("ChatChannels")))
	{
		Player.SetChatChannels(static_cast<uint8>(*Channels & 0xFF));
	}
	const int32* EnergyStored = Snapshot.Counters.Find(TEXT("Energy"));
		const int32* EnergyAtMinute = Snapshot.Counters.Find(TEXT("EnergyAtMinute"));
		Player.SetStoredEnergy(EnergyStored ? *EnergyStored : 0, EnergyAtMinute ? *EnergyAtMinute : 0);
	}
	for (int32 Slot = 1; Slot <= PTQuickItems::NumSlots; ++Slot)
	{
		if (const int32* ItemId = Snapshot.Counters.Find(PTQuickItems::CounterName(Slot)))
		{
			Player.SetQuickItem(Slot, *ItemId);
		}
	}
	if (Snapshot.bHasAppearance)
	{
		// A stored character made its look at creation: the dev pick screen (male / female) is not for it.
		Player.MarkBodyChosen();
		FString Reason;
		const UPTAppearanceSettings* Settings = GetDefault<UPTAppearanceSettings>();
		const UPTAppearanceCatalog* Catalog = Settings->GetCatalog();
		const bool bFirstLoad = Snapshot.Version == 0;
		if (!bFirstLoad || (Catalog && PTCharacterCreation::IsCreationLook(*Catalog, Settings->GetBodyParts(), Snapshot.Appearance)))
		{
			Player.TryApplyAppearance(Snapshot.Appearance, bFirstLoad ? EPTAppearanceChangeSource::Player : EPTAppearanceChangeSource::System, Reason);
		}
		else
		{
			UE_LOG(LogPTGameplay, Warning, TEXT("Character %s: the initial appearance was not offered by character creation; it keeps the default look"), *Snapshot.Name);
		}
	}
	if (UPTWalletComponent* Wallet = Player.GetWallet(); Wallet && Snapshot.Money > 0)
	{
		Wallet->Add(Snapshot.Money, TEXT("loaded"));
	}
	int32 Lost = 0;
	if (UPTCreatureTeamComponent* Team = Player.GetCreatureTeam())
	{
		for (const FPTCreatureInstance& Record : Snapshot.Team)
		{
			Lost += Team->AddCreature(Record) == EPTTeamAddResult::Added ? 0 : 1;
		}
	}
	if (UPTCreatureTeamComponent* Depot = Player.GetCreatureDepot())
	{
		for (const FPTCreatureInstance& Record : Snapshot.Depot)
		{
			Lost += Depot->AddCreature(Record) == EPTTeamAddResult::Added ? 0 : 1;
		}
	}
	if (UPTInventoryComponent* Inventory = Player.GetInventory())
	{
		Inventory->RestoreItems(Snapshot.Items);
		Inventory->RestoreMails(Snapshot.Mails);
	}
	for (const FName Record : Snapshot.Records)
	{
		Player.AddRecord(Record);
	}
	for (const TPair<FName, int32>& Counter : Snapshot.Counters)
	{
		if (PTMarketNotes::IsMarketNote(Counter.Key) || PTExchangeNotes::IsExchangeNote(Counter.Key))
		{
			Player.GetMarketNotes().Add(Counter.Key, Counter.Value);
		}
	}
	if (UPTDexComponent* Dex = Player.GetDex())
	{
		Dex->RestoreEntries(Snapshot.Dex);
	}
	for (const FName Flag : Snapshot.Flags)
	{
		Player.SetCharacterFlag(Flag);
	}
	if (Player.GetQuests())
	{
		Player.GetQuests()->Restore(Player.GetCharacterFlags(), Snapshot.Counters);
	}
	if (!Snapshot.Position.IsNearlyZero() && Player.GetWorld()
		&& Snapshot.Region == FPackageName::GetShortName(UWorld::RemovePIEPrefix(Player.GetWorld()->GetOutermost()->GetName())))
	{
		Player.SetSavedSpot(Snapshot.Position);
	}
	UE_CLOG(Lost > 0, LogPTGameplay, Error, TEXT("Character %s: %d stored creature(s) could not be restored (unknown species or a full list)"), *Snapshot.Name, Lost);
	// The chests it opened or chose stand open on its screen from the start (F01 of 18/10).
	if (APTPlayerController* Owner = Cast<APTPlayerController>(Player.GetOwner()))
	{
		Owner->SendKnownChests();
		Owner->SendChatChannels(); // the chat channels it added come back as tabs
	}
	UE_LOG(LogPTGameplay, Log, TEXT("Character %s loaded: level %d, %d creature(s) in the team, %d in the depot, %d item stack(s), money %lld, %d index entries, version %d"),
		*Snapshot.Name, Snapshot.TrainerLevel, Snapshot.Team.Num(), Snapshot.Depot.Num(), Snapshot.Items.Num(), Snapshot.Money, Snapshot.Dex.Num(), Snapshot.Version);
}

FString PTCharacterSnapshot::ToSaveJson(const FPTCharacterSnapshot& Snapshot)
{
	using namespace PTPersistencePrivate;
	const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetNumberField(TEXT("format"), CurrentFormat);
	Root->SetNumberField(TEXT("trainer_level"), Snapshot.TrainerLevel);
	Root->SetNumberField(TEXT("trainer_xp"), static_cast<double>(Snapshot.TrainerXp));
	Root->SetNumberField(TEXT("money"), static_cast<double>(Snapshot.Money));
	Root->SetNumberField(TEXT("body"), Snapshot.Appearance.BodyId);
	if (Snapshot.bHasAppearance)
	{
		Root->SetObjectField(TEXT("appearance"), StructToJson(Snapshot.Appearance));
	}
	Root->SetStringField(TEXT("region"), Snapshot.Region);
	Root->SetArrayField(TEXT("pos"), { MakeShared<FJsonValueNumber>(FMath::RoundToDouble(Snapshot.Position.X)), MakeShared<FJsonValueNumber>(FMath::RoundToDouble(Snapshot.Position.Y)),
		MakeShared<FJsonValueNumber>(FMath::RoundToDouble(Snapshot.Position.Z)) });

	FJsonArray Dex;
	for (const FPTDexEntry& Entry : Snapshot.Dex)
	{
		const TSharedRef<FJsonObject> Row = MakeShared<FJsonObject>();
		Row->SetNumberField(TEXT("SpeciesId"), Entry.SpeciesId);
		Row->SetBoolField(TEXT("bCaught"), Entry.bCaught);
		Row->SetBoolField(TEXT("bCaughtShiny"), Entry.bCaughtShiny);
		Row->SetBoolField(TEXT("bRegistered"), Entry.bRegistered);
		Dex.Add(MakeShared<FJsonValueObject>(Row));
	}
	Root->SetArrayField(TEXT("dex"), Dex);

	const TSharedRef<FJsonObject> Flags = MakeShared<FJsonObject>();
	for (const FName Flag : Snapshot.Flags)
	{
		Flags->SetBoolField(Flag.ToString(), true);
	}
	for (const TPair<FName, int32>& Counter : Snapshot.Counters)
	{
		Flags->SetNumberField(Counter.Key.ToString(), Counter.Value);
	}
	Root->SetObjectField(TEXT("flags"), Flags);

	FJsonArray Creatures;
	AddCreatures(Creatures, Snapshot.Team, 0);
	AddCreatures(Creatures, Snapshot.Depot, 1);
	Root->SetArrayField(TEXT("creatures"), Creatures);

	FJsonArray Items;
	for (const FPTItemInstance& Item : Snapshot.Items)
	{
		const TSharedRef<FJsonObject> Data = MakeShared<FJsonObject>();
		Data->SetStringField(TEXT("InstanceId"), GuidToText(Item.InstanceId));
		Data->SetNumberField(TEXT("ItemId"), Item.ItemId);
		Data->SetNumberField(TEXT("Count"), Item.Count);
		Data->SetNumberField(TEXT("Binding"), static_cast<int32>(Item.Binding));
		Data->SetNumberField(TEXT("Kind"), static_cast<int32>(Item.Location.Kind));
		Data->SetStringField(TEXT("ParentId"), Item.Location.ParentId.IsValid() ? GuidToText(Item.Location.ParentId) : FString());
		Data->SetNumberField(TEXT("Slot"), Item.Location.Slot);
		const TSharedRef<FJsonObject> Row = MakeShared<FJsonObject>();
		Row->SetStringField(TEXT("id"), GuidToText(Item.InstanceId));
		Row->SetNumberField(TEXT("item_id"), Item.ItemId);
		Row->SetNumberField(TEXT("count"), Item.Count);
		Row->SetNumberField(TEXT("container_kind"), static_cast<int32>(Item.Location.Kind));
		Row->SetNumberField(TEXT("slot"), Item.Location.Slot);
		Row->SetObjectField(TEXT("data"), Data);
		Items.Add(MakeShared<FJsonValueObject>(Row));
	}
	Root->SetArrayField(TEXT("items"), Items);

	FJsonArray Mails;
	for (const FPTMailMessage& Mail : Snapshot.Mails)
	{
		const TSharedRef<FJsonObject> Data = MakeShared<FJsonObject>();
		Data->SetStringField(TEXT("MailId"), GuidToText(Mail.MailId));
		Data->SetStringField(TEXT("Subject"), Mail.Subject.ToString());
		Data->SetNumberField(TEXT("Money"), static_cast<double>(Mail.Money));
		Data->SetStringField(TEXT("SentAt"), Mail.SentAt.ToIso8601());
		const TSharedRef<FJsonObject> Row = MakeShared<FJsonObject>();
		Row->SetStringField(TEXT("id"), GuidToText(Mail.MailId));
		Row->SetStringField(TEXT("subject_key"), Mail.Subject.ToString());
		Row->SetNumberField(TEXT("money"), static_cast<double>(Mail.Money));
		Row->SetObjectField(TEXT("data"), Data);
		Mails.Add(MakeShared<FJsonValueObject>(Row));
	}
	Root->SetArrayField(TEXT("mail"), Mails);

	FJsonArray Records;
	for (const FName Record : Snapshot.Records)
	{
		Records.Add(MakeShared<FJsonValueString>(Record.ToString()));
	}
	Root->SetArrayField(TEXT("records"), Records);

	FString Text;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text);
	FJsonSerializer::Serialize(Root, Writer);
	return Text;
}

bool PTCharacterSnapshot::FromLoadJson(const FString& Json, FPTCharacterSnapshot& Out)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid() || !FGuid::Parse(Root->GetStringField(TEXT("id")), Out.CharacterId))
	{
		return false;
	}
	Out = FPTCharacterSnapshot();
	FGuid::Parse(Root->GetStringField(TEXT("id")), Out.CharacterId);
	Out.Name = Root->GetStringField(TEXT("name"));
	Out.Version = Root->GetIntegerField(TEXT("version"));
	Out.StaffRole = Root->GetIntegerField(TEXT("staff_role"));
	Out.TrainerLevel = FMath::Max(Root->GetIntegerField(TEXT("trainer_level")), 1);
	Out.Money = static_cast<int64>(Root->GetNumberField(TEXT("money")));
	double StoredXp = 0.0; // a field the first saves did not have: it starts at 0 (no new format needed)
	Root->TryGetNumberField(TEXT("trainer_xp"), StoredXp);
	Out.TrainerXp = static_cast<int64>(StoredXp);
	Out.Region = Root->GetStringField(TEXT("region"));
	// Format 1 has no "format" field at all. A newer format than this build writes is refused: loading it would lose
	// what this build does not know, and the next save would write that loss back.
	Out.Format = 1;
	Root->TryGetNumberField(TEXT("format"), Out.Format);
	if (Out.Format > CurrentFormat || Out.Format < 1)
	{
		return false;
	}
	// The upgrade path, one step per format. 1 -> 2: mail and records did not exist; they start empty (nothing to convert).
	if (const TArray<TSharedPtr<FJsonValue>>* Mails = nullptr; Root->TryGetArrayField(TEXT("mail"), Mails))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Mails)
		{
			const TSharedPtr<FJsonObject> Data = Value->AsObject();
			FPTMailMessage Mail;
			FString Text;
			if (!Data.IsValid() || !Data->TryGetStringField(TEXT("MailId"), Text) || !FGuid::Parse(Text, Mail.MailId))
			{
				continue;
			}
			if (Data->TryGetStringField(TEXT("Subject"), Text))
			{
				Mail.Subject = FName(*Text);
			}
			double Money = 0.0;
			Data->TryGetNumberField(TEXT("Money"), Money);
			Mail.Money = static_cast<int64>(Money);
			if (Data->TryGetStringField(TEXT("SentAt"), Text))
			{
				FDateTime::ParseIso8601(*Text, Mail.SentAt);
			}
			Out.Mails.Add(Mail);
		}
	}
	if (const TArray<TSharedPtr<FJsonValue>>* Records = nullptr; Root->TryGetArrayField(TEXT("records"), Records))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Records)
		{
			if (Value.IsValid() && !Value->AsString().IsEmpty())
			{
				Out.Records.Add(FName(*Value->AsString()));
			}
		}
	}
	if (const TArray<TSharedPtr<FJsonValue>>* Pos = nullptr; Root->TryGetArrayField(TEXT("pos"), Pos) && Pos->Num() == 3)
	{
		Out.Position = FVector((*Pos)[0]->AsNumber(), (*Pos)[1]->AsNumber(), (*Pos)[2]->AsNumber());
	}
	// A character that never played has '{}' here: it keeps the default look, with the body picked at creation.
	if (const TSharedPtr<FJsonObject>* Appearance = nullptr; Root->TryGetObjectField(TEXT("appearance"), Appearance) && (*Appearance)->Values.Num() > 0)
	{
		Out.bHasAppearance = FJsonObjectConverter::JsonObjectToUStruct((*Appearance).ToSharedRef(), &Out.Appearance);
	}
	if (const TArray<TSharedPtr<FJsonValue>>* Dex = nullptr; Root->TryGetArrayField(TEXT("dex"), Dex))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Dex)
		{
			const TSharedPtr<FJsonObject> Row = Value->AsObject();
			if (Row.IsValid() && Row->GetIntegerField(TEXT("SpeciesId")) > 0)
			{
				FPTDexEntry& Entry = Out.Dex.AddDefaulted_GetRef();
				Entry.SpeciesId = static_cast<uint16>(Row->GetIntegerField(TEXT("SpeciesId")));
				Row->TryGetBoolField(TEXT("bCaught"), Entry.bCaught);
				Row->TryGetBoolField(TEXT("bCaughtShiny"), Entry.bCaughtShiny);
				Row->TryGetBoolField(TEXT("bRegistered"), Entry.bRegistered); // absent in older saves: not registered
			}
		}
	}
	if (const TSharedPtr<FJsonObject>* Flags = nullptr; Root->TryGetObjectField(TEXT("flags"), Flags))
	{
		for (const auto& Pair : (*Flags)->Values)
		{
			if (Pair.Value.IsValid() && Pair.Value->Type == EJson::Boolean && Pair.Value->AsBool())
			{
				Out.Flags.Add(FName(FString(Pair.Key)));
			}
			else if (Pair.Value.IsValid() && Pair.Value->Type == EJson::Number)
			{
				Out.Counters.Add(FName(FString(Pair.Key)), static_cast<int32>(Pair.Value->AsNumber()));
			}
		}
	}
	if (const TArray<TSharedPtr<FJsonValue>>* Creatures = nullptr; Root->TryGetArrayField(TEXT("creatures"), Creatures))
	{
		// The answer is ordered by place and slot.
		for (const TSharedPtr<FJsonValue>& Value : *Creatures)
		{
			const TSharedPtr<FJsonObject> Row = Value->AsObject();
			const TSharedPtr<FJsonObject>* Data = nullptr;
			FPTCreatureInstance Record;
			if (Row.IsValid() && Row->TryGetObjectField(TEXT("data"), Data) && FJsonObjectConverter::JsonObjectToUStruct((*Data).ToSharedRef(), &Record) && Record.IsValid())
			{
				int32 Growth = 0;
				(*Data)->TryGetNumberField(TEXT("growth"), Growth); // absent in older saves: no growth
				Record.GrowthStep = static_cast<uint8>(FMath::Clamp(Growth, 0, static_cast<int32>(MAX_uint8)));
				(Row->GetIntegerField(TEXT("place")) == 1 ? Out.Depot : Out.Team).Add(Record);
			}
		}
	}
	if (const TArray<TSharedPtr<FJsonValue>>* Items = nullptr; Root->TryGetArrayField(TEXT("items"), Items))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Items)
		{
			const TSharedPtr<FJsonObject> Data = Value->AsObject();
			FPTItemInstance Item;
			if (!Data.IsValid() || !FGuid::Parse(Data->GetStringField(TEXT("InstanceId")), Item.InstanceId))
			{
				continue;
			}
			Item.ItemId = Data->GetIntegerField(TEXT("ItemId"));
			Item.Count = Data->GetIntegerField(TEXT("Count"));
			Item.Binding = static_cast<EPTBinding>(Data->GetIntegerField(TEXT("Binding")));
			Item.Location.Kind = static_cast<EPTContainerKind>(FMath::Clamp(Data->GetIntegerField(TEXT("Kind")), 0, static_cast<int32>(EPTContainerKind::Mail)));
			FGuid::Parse(Data->GetStringField(TEXT("ParentId")), Item.Location.ParentId);
			Item.Location.Slot = Data->GetIntegerField(TEXT("Slot"));
			if (Item.IsValid())
			{
				Out.Items.Add(Item);
			}
		}
	}
	return true;
}
