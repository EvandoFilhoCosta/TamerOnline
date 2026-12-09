// Copyright TamerOnline. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PTTestTypes.generated.h"

/** One checked fact: what was expected, what was seen. Bot 0 is the server. */
USTRUCT()
struct FPTTestCheckResult
{
	GENERATED_BODY()

	UPROPERTY()
	FString Step;

	UPROPERTY()
	int32 Bot = 0;

	UPROPERTY()
	FString Check;

	UPROPERTY()
	bool bPassed = false;

	UPROPERTY()
	FString Expected;

	UPROPERTY()
	FString Actual;

	/** The PTTEST log line: the report script and a human read the same text. */
	FString ToLogLine() const;
};

/**
 * The M1 acceptance scenario, in order (docs/m1-checkpoint.md §1). The server walks the steps; every bot runs its
 * part of each step and reports its checks back. Names are what the report and StepTimeouts use.
 */
namespace PTM1
{
	enum class EStep : int32
	{
		None = 0,
		PickBody,
		SecondPick,
		Relevance,
		WalkClean,
		Walk,
		Buff,
		EmoteMash,
		EmoteCancel,
		BodyPartAdd,
		BodyPartInvalid,
		BodyPartRemove,
		ViewGesture,
		Dye,
		Wear,
		Unwear,
		SetBody,
		Look,
		Damage,
		Death,
		Sign,
		ChestOnce,
		ChestOther,
		ChestFar,
		InteractMash,
		InteractFarthest,
		StaffGate,
		DebugRateLimit,
		// M2: creatures.
		Team,
		Target,
		Partner,
		Moves,
		Wild,
		Swap,
		// M3: items and containers.
		Items,
		ItemsFlow,
		// M4: the combat and capture loop.
		Loot,
		UseItem,
		Status,
		Capture,
		Shapes,
		Evolve,
		MoveUpgrade,
		Dex,
		CreatureDepot,
		Panels,
		PartnerOrders,
		Contested,
		// Night item 46: the keys after the moves use quick items 3 and 4; IA_CycleBall changes the ball thrown.
		QuickItems,
		// Night item 30: a field obstacle clears only for a team with the capability.
		Obstacles,
		// Night items 1 and 17: deep water and Surf; the choice chest; the mirror (pieces of Tools/unreal/m10_dev_field_pieces.py).
		Surf,
		ChoiceChest,
		Mirror,
		// Night item 2: riding and flying.
		Mount,
		// Night items 3 and 4: fishing and the headbutt tree (Tools/unreal/m10_dev_field_pieces.py).
		Fishing,
		Headbutt,
		// ADR-035 decision 10: respawn citizenship.
		Citizenship,
		// Social: a party of two and what it shares.
		Party,
		TradeCreatures,
		// Night item 39: the megaphones (ui.md 2.8).
		Megaphone,
		// Night item 7: the Market between two bots.
		Market,
		// Night item 14: the guild's chat between two bots.
		GuildChat,
		MailScreen,
		RankingScreen,
		GuildFinderScreen,
		GuildScreen,
		MailExchange,
		// The owner's answer of 20/10: an Ancient's helpers get its title and rewards (two bots).
		AncientReward,
		// M8: quests and achievements.
		Quests,
		SeasonPass,
		// Opt-in (the performance capture, checkpoint §2): run only when -PTSteps lists them.
		PerfLow,
		PerfEpic,
		// Opt-in: the same capture during a fight (every bot's partner against wild creatures): the band per player in combat.
		PerfCombat,
		MemReport,
		// Opt-in: local screenshots through the game camera of things only eyes can judge (never committed: creatures).
		Shots,
		Done,
	};

	inline const TCHAR* StepName(EStep Step)
	{
		switch (Step)
		{
		case EStep::None: return TEXT("None");
		case EStep::PickBody: return TEXT("1.1 PickBody");
		case EStep::SecondPick: return TEXT("1.1 SecondPick");
		case EStep::Relevance: return TEXT("1.1 Relevance");
		case EStep::WalkClean: return TEXT("1.2 WalkClean");
		case EStep::Walk: return TEXT("1.2 Walk");
		case EStep::Buff: return TEXT("1.2 Buff");
		case EStep::EmoteMash: return TEXT("1.4 EmoteMash");
		case EStep::EmoteCancel: return TEXT("1.4 EmoteCancel");
		case EStep::BodyPartAdd: return TEXT("1.5 BodyPartAdd");
		case EStep::BodyPartInvalid: return TEXT("1.5 BodyPartInvalid");
		case EStep::BodyPartRemove: return TEXT("1.5 BodyPartRemove");
		case EStep::ViewGesture: return TEXT("1.5 ViewGesture");
		case EStep::Dye: return TEXT("1.5 Dye");
		case EStep::Wear: return TEXT("1.5 Wear");
		case EStep::Unwear: return TEXT("1.5 Unwear");
		case EStep::SetBody: return TEXT("1.5 SetBody");
		case EStep::Look: return TEXT("1.5 Look");
		case EStep::Damage: return TEXT("1.6 Damage");
		case EStep::Death: return TEXT("1.6 Death");
		case EStep::Sign: return TEXT("1.7 Sign");
		case EStep::ChestOnce: return TEXT("1.7 ChestOnce");
		case EStep::ChestOther: return TEXT("1.7 ChestOther");
		case EStep::ChestFar: return TEXT("1.7 ChestFar");
		case EStep::InteractMash: return TEXT("1.8 InteractMash");
		case EStep::InteractFarthest: return TEXT("1.7 InteractFarthest");
		case EStep::StaffGate: return TEXT("1.8 StaffGate");
		case EStep::DebugRateLimit: return TEXT("1.8 DebugRateLimit");
		case EStep::Team: return TEXT("2.1 Team");
		case EStep::Target: return TEXT("2.3 Target");
		case EStep::Partner: return TEXT("2.4 Partner");
		case EStep::Moves: return TEXT("2.5 Moves");
		case EStep::Wild: return TEXT("2.6 Wild");
		case EStep::Swap: return TEXT("2.7 Swap");
		case EStep::Items: return TEXT("3.1 Items");
		case EStep::ItemsFlow: return TEXT("3.2 ItemsFlow");
		case EStep::Loot: return TEXT("4.1 Loot");
		case EStep::UseItem: return TEXT("4.2 UseItem");
		case EStep::Status: return TEXT("4.3 Status");
		case EStep::Capture: return TEXT("4.4 Capture");
		case EStep::Shapes: return TEXT("4.5 Shapes");
		case EStep::Evolve: return TEXT("4.6 Evolve");
		case EStep::MoveUpgrade: return TEXT("4.7 MoveUpgrade");
		case EStep::Dex: return TEXT("4.8 Dex");
		case EStep::CreatureDepot: return TEXT("4.9 CreatureDepot");
		case EStep::Panels: return TEXT("4.10 Panels");
		case EStep::PartnerOrders: return TEXT("4.11 PartnerOrders");
		case EStep::Contested: return TEXT("4.12 Contested");
		case EStep::QuickItems: return TEXT("4.13 QuickItems");
		case EStep::Obstacles: return TEXT("4.14 Obstacles");
		case EStep::Surf: return TEXT("4.15 Surf");
		case EStep::ChoiceChest: return TEXT("4.16 ChoiceChest");
		case EStep::Mirror: return TEXT("4.17 Mirror");
		case EStep::Mount: return TEXT("4.18 Mount");
		case EStep::Fishing: return TEXT("4.19 Fishing");
		case EStep::Headbutt: return TEXT("4.20 Headbutt");
		case EStep::Citizenship: return TEXT("4.21 Citizenship");
		case EStep::Party: return TEXT("6.1 Party");
		case EStep::TradeCreatures: return TEXT("6.2 TradeCreatures");
		case EStep::Megaphone: return TEXT("6.3 Megaphone");
		case EStep::Market: return TEXT("6.4 Market");
		case EStep::GuildChat: return TEXT("6.5 GuildChat");
		case EStep::MailScreen: return TEXT("6.7 MailScreen");
		case EStep::RankingScreen: return TEXT("6.8 RankingScreen");
		case EStep::GuildFinderScreen: return TEXT("6.9 GuildFinderScreen");
		case EStep::GuildScreen: return TEXT("6.10 GuildScreen");
		case EStep::MailExchange: return TEXT("6.11 MailExchange");
		case EStep::AncientReward: return TEXT("6.6 AncientReward");
		case EStep::Quests: return TEXT("8.1 Quests");
		case EStep::SeasonPass: return TEXT("12.2 SeasonPass");
		case EStep::PerfLow: return TEXT("2.2 PerfLow");
		case EStep::PerfEpic: return TEXT("2.2 PerfEpic");
		case EStep::PerfCombat: return TEXT("2.2 PerfCombat");
		case EStep::MemReport: return TEXT("2.2 MemReport");
		case EStep::Shots: return TEXT("9.0 Shots");
		case EStep::Done: return TEXT("Done");
		}
		return TEXT("?");
	}

	/** The step-timeout key (no section number): "PickBody", "Death", ... */
	inline FName StepKey(EStep Step)
	{
		FString Name = StepName(Step);
		int32 Space = INDEX_NONE;
		if (Name.FindChar(TEXT(' '), Space))
		{
			Name.RightChopInline(Space + 1);
		}
		return FName(*Name);
	}

	/** The most bots a scenario runs (array sizes). The bots in this run: ActiveBots(). */
	constexpr int32 NumBots = 3;

	/** Bots in this run: -PTBots=1..3 (diagnostic runs), default all. Same value on the server and every bot. */
	inline int32 ActiveBots()
	{
		static const int32 Count = []()
		{
			int32 Value = NumBots;
			FParse::Value(FCommandLine::Get(), TEXT("PTBots="), Value);
			return FMath::Clamp(Value, 1, NumBots);
		}();
		return Count;
	}

	/** The performance steps run only when asked for by name; every other step runs by default. */
	inline bool IsOptInStep(EStep Step)
	{
		return Step >= EStep::PerfLow && Step < EStep::Done;
	}

	/** Steps in this run: -PTSteps=PickBody+Walk+Buff (step keys), default all but the opt-in ones. */
	inline bool IsStepEnabled(EStep Step)
	{
		static const TArray<FName> Only = []()
		{
			TArray<FName> Keys;
			FString List;
			if (FParse::Value(FCommandLine::Get(), TEXT("PTSteps="), List))
			{
				TArray<FString> Parts;
				List.ParseIntoArray(Parts, TEXT("+"));
				for (const FString& Part : Parts)
				{
					Keys.Add(FName(*Part.TrimStartAndEnd()));
				}
			}
			return Keys;
		}();
		if (Step == EStep::Done)
		{
			return true;
		}
		return Only.IsEmpty() ? !IsOptInStep(Step) : Only.Contains(StepKey(Step));
	}

	/** The first enabled step after Step (Done at the end). */
	inline EStep NextStep(EStep Step)
	{
		EStep Next = static_cast<EStep>(static_cast<int32>(Step) + 1);
		while (!IsStepEnabled(Next))
		{
			Next = static_cast<EStep>(static_cast<int32>(Next) + 1);
		}
		return Next;
	}
}
