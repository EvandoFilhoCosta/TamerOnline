// Copyright TamerOnline. All Rights Reserved.

#include "Economy/PTMarketService.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystems/GameInstanceSubsystem.h"

IPTMarketService* IPTMarketService::Find(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	if (!Instance)
	{
		return nullptr;
	}
	for (UGameInstanceSubsystem* Subsystem : Instance->GetSubsystemArrayCopy<UGameInstanceSubsystem>())
	{
		if (IPTMarketService* Service = Cast<IPTMarketService>(Subsystem); Service && Service->IsMarketOnline())
		{
			return Service;
		}
	}
	return nullptr;
}

namespace
{
	const TCHAR* const SellPrefix = TEXT("Market.Sell.");
	const TCHAR* const BuyPrefix = TEXT("Market.Buy.");
	const TCHAR* const GotPrefix = TEXT("Market.Got.");

	FString Digits(const FGuid& Id)
	{
		return Id.ToString(EGuidFormats::Digits);
	}

	/** The guid after Prefix in Name (up to the next '.'), or an invalid one. */
	FGuid GuidAfter(const FString& Name, const TCHAR* Prefix, FString* OutRest = nullptr)
	{
		FGuid Id;
		if (!Name.StartsWith(Prefix))
		{
			return Id;
		}
		FString Tail = Name.RightChop(FCString::Strlen(Prefix));
		FString Rest;
		if (int32 Dot = INDEX_NONE; Tail.FindChar(TEXT('.'), Dot))
		{
			Rest = Tail.RightChop(Dot + 1);
			Tail.LeftInline(Dot);
		}
		if (OutRest)
		{
			*OutRest = Rest;
		}
		FGuid::ParseExact(Tail, EGuidFormats::Digits, Id);
		return Id;
	}
}

FName PTMarketNotes::SellItem(const FGuid& Request)
{
	return FName(FString(SellPrefix) + Digits(Request) + TEXT(".Item"));
}

FName PTMarketNotes::SellCount(const FGuid& Request)
{
	return FName(FString(SellPrefix) + Digits(Request) + TEXT(".Count"));
}

FName PTMarketNotes::Buy(const FGuid& Request)
{
	return FName(FString(BuyPrefix) + Digits(Request));
}

FName PTMarketNotes::Got(const FGuid& Return)
{
	return FName(FString(GotPrefix) + Digits(Return));
}

bool PTMarketNotes::IsMarketNote(const FName& Name)
{
	return Name.ToString().StartsWith(TEXT("Market."));
}

TArray<PTMarketNotes::FEscrow> PTMarketNotes::Escrows(const TMap<FName, int32>& Notes)
{
	TArray<FEscrow> Out;
	for (const TPair<FName, int32>& Note : Notes)
	{
		const FString Name = Note.Key.ToString();
		FString Rest;
		if (const FGuid Sell = GuidAfter(Name, SellPrefix, &Rest); Sell.IsValid() && Rest == TEXT("Item"))
		{
			const int32* Count = Notes.Find(SellCount(Sell));
			FEscrow& Escrow = Out.AddDefaulted_GetRef();
			Escrow.Request = Sell;
			Escrow.ItemId = Note.Value;
			Escrow.Count = Count ? *Count : 0;
		}
		else if (const FGuid Bought = GuidAfter(Name, BuyPrefix); Bought.IsValid())
		{
			FEscrow& Escrow = Out.AddDefaulted_GetRef();
			Escrow.Request = Bought;
			Escrow.bBuy = true;
			Escrow.Money = Note.Value;
		}
	}
	// The same order every time (a map keeps no order a test could rely on).
	Out.Sort([](const FEscrow& A, const FEscrow& B) { return A.Request < B.Request; });
	return Out;
}

void PTMarketNotes::Forget(TMap<FName, int32>& Notes, const FEscrow& Escrow)
{
	if (Escrow.bBuy)
	{
		Notes.Remove(Buy(Escrow.Request));
		return;
	}
	Notes.Remove(SellItem(Escrow.Request));
	Notes.Remove(SellCount(Escrow.Request));
}

PTMarketNotes::FDeliveryPlan PTMarketNotes::PlanDelivery(const TArray<FPTMarketReturnRow>& Pending, const TMap<FName, int32>& Notes, int32 SaveVersion)
{
	FDeliveryPlan Plan;
	for (const FPTMarketReturnRow& Row : Pending)
	{
		const int32* GrantedAt = Notes.Find(Got(Row.Id));
		if (!GrantedAt)
		{
			Plan.Grant.Add(Row);
		}
		else if (SaveVersion > *GrantedAt)
		{
			// A save written after the grant has landed: the record may now forget the row.
			Plan.Ack.Add(Row.Id);
		}
	}
	return Plan;
}

void PTMarketNotes::ForgetDelivered(TMap<FName, int32>& Notes, const TArray<FGuid>& Acked, const TArray<FPTMarketReturnRow>& StillPending)
{
	for (const FGuid& Id : Acked)
	{
		Notes.Remove(Got(Id));
	}
	TArray<FName> Stale;
	for (const TPair<FName, int32>& Note : Notes)
	{
		const FGuid Row = GuidAfter(Note.Key.ToString(), GotPrefix);
		if (Row.IsValid() && !StillPending.ContainsByPredicate([&Row](const FPTMarketReturnRow& Each) { return Each.Id == Row; }))
		{
			Stale.Add(Note.Key);
		}
	}
	for (const FName& Name : Stale)
	{
		Notes.Remove(Name);
	}
}

EPTMarketNotice PTMarketNotes::RefusalOf(const FString& Error)
{
	if (Error.Contains(TEXT("listing_limit")))
	{
		return EPTMarketNotice::TooManyLines;
	}
	if (Error.Contains(TEXT("price_too_high")) || Error.Contains(TEXT("invalid_listing")))
	{
		return EPTMarketNotice::BadPrice;
	}
	if (Error.Contains(TEXT("own_listing")))
	{
		return EPTMarketNotice::OwnLine;
	}
	if (Error.Contains(TEXT("not_seller")))
	{
		return EPTMarketNotice::NotSeller;
	}
	// listing_not_found, listing_not_open, price_changed, request_mismatch, character_not_found...
	return EPTMarketNotice::NotFound;
}
