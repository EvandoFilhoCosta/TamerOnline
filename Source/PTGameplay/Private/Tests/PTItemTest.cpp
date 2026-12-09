// Copyright TamerOnline. All Rights Reserved.

#include "Items/PTInventoryComponent.h"
#include "Items/PTInventoryLogic.h"
#include "Items/PTItemCatalog.h"
#include "Items/PTItemTypes.h"
#include "Items/PTItemUse.h"
#include "Creatures/PTCreatureInstance.h"
#include "Attributes/PTManaSet.h"
#include "Attributes/PTVitalSet.h"
#include "AbilitySystemComponent.h"
#include "Items/PTWalletComponent.h"
#include "Misc/AutomationTest.h"
#include "Net/UnrealNetwork.h"
#include "PTTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PTItemTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext
		| EAutomationTestFlags::ServerContext | EAutomationTestFlags::EngineFilter;

	constexpr int32 Potion = 1;       // stacks to 20
	constexpr int32 Relic = 2;        // unique, bound to the character
	constexpr int32 SmallPack = 3;    // a backpack of 7
	constexpr int32 LargePack = 4;    // a backpack of 20

	/** Test definitions (no asset needed). */
	const TArray<FPTItemDefinition>& Definitions()
	{
		static TArray<FPTItemDefinition> Defs = []()
		{
			TArray<FPTItemDefinition> Made;
			const auto Add = [&Made](int32 Id, const TCHAR* Key, EPTItemCategory Category, int32 MaxStack, int32 Slots, EPTBinding Binding)
			{
				FPTItemDefinition& Def = Made.AddDefaulted_GetRef();
				Def.ItemId = Id;
				Def.Key = Key;
				Def.Category = Category;
				Def.MaxStack = MaxStack;
				Def.BackpackSlots = Slots;
				Def.Binding = Binding;
			};
			Add(Potion, TEXT("Potion"), EPTItemCategory::Consumable, 20, 0, EPTBinding::Free);
			Add(Relic, TEXT("Relic"), EPTItemCategory::KeyItem, 1, 0, EPTBinding::Character);
			Add(SmallPack, TEXT("SmallPack"), EPTItemCategory::Backpack, 1, 7, EPTBinding::Free);
			Add(LargePack, TEXT("LargePack"), EPTItemCategory::Backpack, 1, 20, EPTBinding::Free);
			return Made;
		}();
		return Defs;
	}

	FPTInventoryRules MakeRules(int32 BagSlots = 4, int32 DepotSlots = 3)
	{
		FPTInventoryRules Rules;
		Rules.BagSlots = BagSlots;
		Rules.DepotSlots = DepotSlots;
		Rules.FindItem = [](int32 ItemId) { return Definitions().FindByPredicate([ItemId](const FPTItemDefinition& Def) { return Def.ItemId == ItemId; }); };
		return Rules;
	}

	const FPTItemLocation Bag(EPTContainerKind::Bag);
	const FPTItemLocation Depot(EPTContainerKind::Depot);

	FPTItemLocation In(const FGuid& Backpack, int32 Slot = INDEX_NONE)
	{
		return FPTItemLocation(EPTContainerKind::Backpack, Slot, Backpack);
	}

	const FPTItemInstance* FirstOf(const TArray<FPTItemInstance>& Items, int32 ItemId)
	{
		return Items.FindByPredicate([ItemId](const FPTItemInstance& Item) { return Item.ItemId == ItemId; });
	}
}

/** M3 (F3): stacks are counts, unique items keep their identity, a full container takes what fits and no more. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTItemAddTest, "PT.Gameplay.Items.Add", PTItemTest::Flags)

bool FPTItemAddTest::RunTest(const FString& Parameters)
{
	using namespace PTItemTest;
	const FPTInventoryRules Rules = MakeRules();
	TArray<FPTItemInstance> Items;
	FString Why;

	TestEqual(TEXT("25 potions fit (a stack of 20 and one of 5)"), PTInventory::AddToBag(Items, Potion, 25, EPTBinding::Free, Rules), 25);
	TestEqual(TEXT("...in two slots"), Items.Num(), 2);
	TestEqual(TEXT("10 more top up the second stack"), PTInventory::AddToBag(Items, Potion, 10, EPTBinding::Free, Rules), 10);
	TestEqual(TEXT("...still two slots"), Items.Num(), 2);
	TestEqual(TEXT("35 potions in all"), PTInventory::CountOf(Items, Potion), 35);

	TestEqual(TEXT("Two relics: both placed"), PTInventory::AddToBag(Items, Relic, 2, EPTBinding::Character, Rules), 2);
	TestEqual(TEXT("...each its own instance (the bag is now full: 4 slots)"), Items.Num(), 4);
	const TArray<FPTItemInstance> Relics = Items.FilterByPredicate([](const FPTItemInstance& Item) { return Item.ItemId == Relic; });
	TestTrue(TEXT("...with different ids"), Relics.Num() == 2 && Relics[0].InstanceId != Relics[1].InstanceId && Relics[0].Count == 1);

	TestEqual(TEXT("A third relic doesn't fit: nothing placed"), PTInventory::AddToBag(Items, Relic, 1, EPTBinding::Character, Rules), 0);
	TestEqual(TEXT("10 potions: only the 5 that top up the stack"), PTInventory::AddToBag(Items, Potion, 10, EPTBinding::Free, Rules), 5);
	TestEqual(TEXT("No potion was lost or invented"), PTInventory::CountOf(Items, Potion), 40);
	TestEqual(TEXT("An unknown item is refused"), PTInventory::AddToBag(Items, 999, 1, EPTBinding::Free, Rules), 0);
	TestEqual(TEXT("A different binding doesn't merge into the stacks"), PTInventory::RoomFor(Items, Potion, EPTBinding::Character, Bag, Rules), 0);
	TestTrue(*FString::Printf(TEXT("The invariants hold (%s)"), *Why), PTInventory::CheckInvariants(Items, Rules, &Why));
	return true;
}

/** M3 (F3): moving is one validated operation; a refused move changes nothing; merge and split keep the totals. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTItemMoveTest, "PT.Gameplay.Items.Move", PTItemTest::Flags)

bool FPTItemMoveTest::RunTest(const FString& Parameters)
{
	using namespace PTItemTest;
	const FPTInventoryRules Rules = MakeRules();
	TArray<FPTItemInstance> Items;
	FString Why;
	PTInventory::AddToBag(Items, Potion, 30, EPTBinding::Free, Rules); // slot 0: 20, slot 1: 10
	PTInventory::AddToBag(Items, Relic, 1, EPTBinding::Character, Rules); // slot 2
	const FGuid Full = PTInventory::FindAt(Items, FPTItemLocation(EPTContainerKind::Bag, 0))->InstanceId;
	const FGuid Half = PTInventory::FindAt(Items, FPTItemLocation(EPTContainerKind::Bag, 1))->InstanceId;
	const FGuid RelicId = FirstOf(Items, Relic)->InstanceId;

	// The whole instance to another container: the same id, one place.
	TestTrue(TEXT("The relic goes to the depot"), PTInventory::Move(Items, RelicId, Depot, 0, Rules) == EPTItemResult::Ok);
	TestTrue(TEXT("...with the same id, and only there"), PTInventory::Find(Items, RelicId)->Location.Kind == EPTContainerKind::Depot
		&& Items.FilterByPredicate([](const FPTItemInstance& Item) { return Item.ItemId == Relic; }).Num() == 1);

	// Refusals leave everything as it was.
	const TArray<FPTItemInstance> Before = Items;
	TestTrue(TEXT("An unknown instance"), PTInventory::Move(Items, FGuid::NewGuid(), Depot, 0, Rules) == EPTItemResult::NoSuchInstance);
	TestTrue(TEXT("More than the stack has"), PTInventory::Move(Items, Half, Depot, 11, Rules) == EPTItemResult::InvalidCount);
	TestTrue(TEXT("A negative count"), PTInventory::Move(Items, Half, Depot, -1, Rules) == EPTItemResult::InvalidCount);
	TestTrue(TEXT("A slot outside the container"), PTInventory::Move(Items, Half, FPTItemLocation(EPTContainerKind::Depot, 3), 0, Rules) == EPTItemResult::SlotOutOfRange);
	TestTrue(TEXT("A slot taken by another item"), PTInventory::Move(Items, Half, FPTItemLocation(EPTContainerKind::Depot, 0), 0, Rules) == EPTItemResult::SlotOccupied);
	TestTrue(TEXT("A backpack that doesn't exist"), PTInventory::Move(Items, Half, In(FGuid::NewGuid()), 0, Rules) == EPTItemResult::NoSuchContainer);
	TestTrue(TEXT("The same slot"), PTInventory::Move(Items, Half, FPTItemLocation(EPTContainerKind::Bag, 1), 0, Rules) == EPTItemResult::NothingToDo);
	TestTrue(TEXT("A full stack onto a full... the 20 has no room for the 10"), PTInventory::Move(Items, Half, FPTItemLocation(EPTContainerKind::Bag, 0), 0, Rules) == EPTItemResult::SlotOccupied);
	TestTrue(TEXT("Nothing changed"), Items.Num() == Before.Num() && PTInventory::CountOf(Items, Potion) == 30
		&& PTInventory::Find(Items, Half)->Location.Slot == 1 && PTInventory::Find(Items, Half)->Count == 10);

	// Split: part of a stack to a free slot is a new stack with a new id.
	TestTrue(TEXT("5 of the 20 to the depot"), PTInventory::Move(Items, Full, Depot, 5, Rules) == EPTItemResult::Ok);
	const FPTItemInstance* Split = PTInventory::FindAt(Items, FPTItemLocation(EPTContainerKind::Depot, 1));
	TestTrue(TEXT("...a new stack of 5 with its own id; 15 stay"), Split && Split->Count == 5 && Split->InstanceId != Full && PTInventory::Find(Items, Full)->Count == 15);
	// Merge: onto a stack of the same item, what fits; the rest stays.
	TestTrue(TEXT("The 10 onto the 15: 5 fit"), PTInventory::Move(Items, Half, FPTItemLocation(EPTContainerKind::Bag, 0), 0, Rules) == EPTItemResult::Ok);
	TestTrue(TEXT("...20 and 5"), PTInventory::Find(Items, Full)->Count == 20 && PTInventory::Find(Items, Half)->Count == 5);
	TestTrue(TEXT("The 5 in the depot onto the 5 in the bag (first place that fits): one stack of 10"),
		PTInventory::Move(Items, Split->InstanceId, Bag, 0, Rules) == EPTItemResult::Ok && PTInventory::Find(Items, Half)->Count == 10);
	TestEqual(TEXT("Still 30 potions"), PTInventory::CountOf(Items, Potion), 30);

	// A full container refuses; the item stays where it was.
	PTInventory::AddToContainer(Items, Relic, 2, EPTBinding::Character, Depot, Rules); // the depot (3 slots) is full now
	TestTrue(TEXT("The depot is full"), PTInventory::Move(Items, Half, Depot, 0, Rules) == EPTItemResult::ContainerFull);
	TestTrue(TEXT("...the stack is still in the bag"), PTInventory::Find(Items, Half)->Location.Kind == EPTContainerKind::Bag);

	// Remove: part, then all.
	TestTrue(TEXT("Use 3 potions"), PTInventory::Remove(Items, Half, 3, Rules) == EPTItemResult::Ok && PTInventory::Find(Items, Half)->Count == 7);
	TestTrue(TEXT("Use the rest"), PTInventory::Remove(Items, Half, 0, Rules) == EPTItemResult::Ok && !PTInventory::Find(Items, Half));
	TestTrue(TEXT("More than there is"), PTInventory::Remove(Items, Full, 21, Rules) == EPTItemResult::InvalidCount);
	TestTrue(*FString::Printf(TEXT("The invariants hold (%s)"), *Why), PTInventory::CheckInvariants(Items, Rules, &Why));
	return true;
}

/** M3 (Vol. 3 ch. 7): backpacks in the bag, one level only; no nesting, no cycles; a filled backpack stays in the bag. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTItemBackpackTest, "PT.Gameplay.Items.Backpacks", PTItemTest::Flags)

bool FPTItemBackpackTest::RunTest(const FString& Parameters)
{
	using namespace PTItemTest;
	const FPTInventoryRules Rules = MakeRules(/*BagSlots*/ 3);
	TArray<FPTItemInstance> Items;
	FString Why;
	PTInventory::AddToBag(Items, SmallPack, 1, EPTBinding::Free, Rules); // slot 0
	PTInventory::AddToBag(Items, LargePack, 1, EPTBinding::Free, Rules); // slot 1
	const FGuid Small = FirstOf(Items, SmallPack)->InstanceId;
	const FGuid Large = FirstOf(Items, LargePack)->InstanceId;
	TestEqual(TEXT("A small backpack holds 7"), PTInventory::GetCapacity(Items, In(Small), Rules), 7);
	TestEqual(TEXT("A large one holds 20"), PTInventory::GetCapacity(Items, In(Large), Rules), 20);

	// New items: the bag first (one slot left), then the backpacks in slot order.
	TestEqual(TEXT("9 relics: 1 in the bag, 7 in the small backpack, 1 in the large one"), PTInventory::AddToBag(Items, Relic, 9, EPTBinding::Character, Rules), 9);
	TestEqual(TEXT("...the small backpack is full"), PTInventory::CountIn(Items, In(Small)), 7);
	TestEqual(TEXT("...one in the large"), PTInventory::CountIn(Items, In(Large)), 1);

	// One level only.
	TestTrue(TEXT("A backpack into a backpack is refused"), PTInventory::Move(Items, Small, In(Large), 0, Rules) == EPTItemResult::NestingNotAllowed);
	TestTrue(TEXT("...into itself too (no cycle)"), PTInventory::Move(Items, Large, In(Large), 0, Rules) == EPTItemResult::NestingNotAllowed);
	TestEqual(TEXT("A new backpack never lands in a backpack either (the bag is full)"), PTInventory::AddToBag(Items, SmallPack, 1, EPTBinding::Free, Rules), 0);

	// A filled backpack stays in the bag; emptied, it can go.
	TestTrue(TEXT("A filled backpack doesn't go to the depot"), PTInventory::Move(Items, Large, Depot, 0, Rules) == EPTItemResult::BackpackNotEmpty);
	TestTrue(TEXT("...nor can it be destroyed"), PTInventory::Remove(Items, Large, 0, Rules) == EPTItemResult::BackpackNotEmpty);
	TestTrue(TEXT("Inside the bag it moves like any item (that slot is taken)"), PTInventory::Move(Items, Small, FPTItemLocation(EPTContainerKind::Bag, 2), 0, Rules) == EPTItemResult::SlotOccupied);
	const FPTItemInstance* InLarge = Items.FindByPredicate([&Large](const FPTItemInstance& Item) { return Item.Location.ParentId == Large; });
	TestTrue(TEXT("Take the relic out of the large backpack (to the depot)"), InLarge && PTInventory::Move(Items, InLarge->InstanceId, Depot, 0, Rules) == EPTItemResult::Ok);
	TestTrue(TEXT("Now the empty backpack goes to the depot"), PTInventory::Move(Items, Large, Depot, 0, Rules) == EPTItemResult::Ok);
	TestEqual(TEXT("In the depot it holds nothing"), PTInventory::GetCapacity(Items, In(Large), Rules), 0);
	TestTrue(TEXT("...so nothing can be put into it there"), PTInventory::Move(Items, FirstOf(Items, Relic)->InstanceId, In(Large), 0, Rules) == EPTItemResult::NoSuchContainer);
	TestEqual(TEXT("No relic was lost or invented"), PTInventory::CountOf(Items, Relic), 9);
	TestTrue(*FString::Printf(TEXT("The invariants hold (%s)"), *Why), PTInventory::CheckInvariants(Items, Rules, &Why));

	// The invariant check itself notices a forged state.
	TArray<FPTItemInstance> Forged = Items;
	Forged.Add(FPTItemInstance(Items[0]));
	TestFalse(TEXT("A duplicated instance is caught"), PTInventory::CheckInvariants(Forged, Rules));
	Forged = Items;
	Forged.FindByPredicate([&Small](const FPTItemInstance& Item) { return Item.InstanceId == Small; })->Location = In(Large);
	TestFalse(TEXT("A backpack forged into a backpack is caught"), PTInventory::CheckInvariants(Forged, Rules));
	return true;
}

/** M3: the component is private data (owner only) and applies the same rules on the server. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTItemComponentTest, "PT.Gameplay.Items.Component", PTItemTest::Flags)

bool FPTItemComponentTest::RunTest(const FString& Parameters)
{
	using namespace PTItemTest;
	UPTInventoryComponent::StaticClass()->SetUpRuntimeReplicationData();
	TArray<FLifetimeProperty> Lifetime;
	GetDefault<UPTInventoryComponent>()->GetLifetimeReplicatedProps(Lifetime);
	const FProperty* Property = UPTInventoryComponent::StaticClass()->FindPropertyByName(TEXT("Inventory"));
	const FLifetimeProperty* Found = Property ? Lifetime.FindByPredicate([Property](const FLifetimeProperty& P) { return P.RepIndex == Property->RepIndex; }) : nullptr;
	if (TestNotNull(TEXT("The items replicate"), Found))
	{
		TestEqual(TEXT("...to the owner only"), static_cast<int32>(Found->Condition), static_cast<int32>(COND_OwnerOnly));
	}

	FPTTestWorld TestWorld;
	AActor* Owner = TestWorld.World->SpawnActor<AActor>();
	UPTInventoryComponent* Inventory = NewObject<UPTInventoryComponent>(Owner);
	Inventory->RegisterComponent();
	Inventory->SetRulesOverride(MakeRules());
	int32 Changes = 0;
	Inventory->OnInventoryChanged.AddLambda([&Changes]() { ++Changes; });

	TestEqual(TEXT("Potions arrive"), Inventory->AddToBag(Potion, 12), 12);
	TestEqual(TEXT("A relic arrives with its definition's binding"), Inventory->AddToBag(Relic, 1), 1);
	const FPTItemInstance* RelicItem = FirstOf(Inventory->GetItems(), Relic);
	TestTrue(TEXT("...bound to the character"), RelicItem && RelicItem->Binding == EPTBinding::Character);
	TestTrue(TEXT("It moves to the depot"), RelicItem && Inventory->MoveItem(RelicItem->InstanceId, Depot) == EPTItemResult::Ok);
	TestTrue(TEXT("A refused move reports why"), Inventory->MoveItem(FGuid::NewGuid(), Depot) == EPTItemResult::NoSuchInstance);
	TestEqual(TEXT("Three changes were announced (the refusal is not one)"), Changes, 3);
	TestEqual(TEXT("An unknown item adds nothing"), Inventory->AddToBag(999, 1), 0);
	return true;
}

/** M3 (F2): money is a 64-bit balance; adding never overflows, spending never goes below zero. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTItemWalletTest, "PT.Gameplay.Items.Wallet", PTItemTest::Flags)

bool FPTItemWalletTest::RunTest(const FString& Parameters)
{
	const int64 Max = 9000000000000000;
	TestTrue(TEXT("A normal amount"), PTWallet::CanAdd(0, 1500, Max));
	TestTrue(TEXT("More than 32 bits hold"), PTWallet::CanAdd(5000000000, 5000000000, Max));
	TestTrue(TEXT("Exactly up to the cap"), PTWallet::CanAdd(Max - 10, 10, Max));
	TestFalse(TEXT("Past the cap"), PTWallet::CanAdd(Max - 10, 11, Max));
	TestFalse(TEXT("An amount that would overflow int64"), PTWallet::CanAdd(10, MAX_int64, Max));
	TestFalse(TEXT("Zero"), PTWallet::CanAdd(0, 0, Max));
	TestFalse(TEXT("Negative"), PTWallet::CanAdd(100, -5, Max));
	TestTrue(TEXT("Spend what you have"), PTWallet::CanSpend(100, 100));
	TestFalse(TEXT("Spend more than you have"), PTWallet::CanSpend(100, 101));
	TestFalse(TEXT("Spend a negative amount"), PTWallet::CanSpend(100, -1));

	UPTWalletComponent::StaticClass()->SetUpRuntimeReplicationData();
	TArray<FLifetimeProperty> Lifetime;
	GetDefault<UPTWalletComponent>()->GetLifetimeReplicatedProps(Lifetime);
	const FProperty* Property = UPTWalletComponent::StaticClass()->FindPropertyByName(TEXT("Balance"));
	const FLifetimeProperty* Found = Property ? Lifetime.FindByPredicate([Property](const FLifetimeProperty& P) { return P.RepIndex == Property->RepIndex; }) : nullptr;
	if (TestNotNull(TEXT("The balance replicates"), Found))
	{
		TestEqual(TEXT("...to the owner only"), static_cast<int32>(Found->Condition), static_cast<int32>(COND_OwnerOnly));
	}

	FPTTestWorld TestWorld;
	AActor* Owner = TestWorld.World->SpawnActor<AActor>();
	UPTWalletComponent* Wallet = NewObject<UPTWalletComponent>(Owner);
	Wallet->RegisterComponent();
	TestTrue(TEXT("Money in"), Wallet->Add(1500, TEXT("test")));
	TestFalse(TEXT("A refused add changes nothing"), Wallet->Add(-5, TEXT("test")));
	TestFalse(TEXT("A refused spend changes nothing"), Wallet->Spend(2000, TEXT("test")));
	TestTrue(TEXT("Money out"), Wallet->Spend(500, TEXT("test")));
	TestEqual(TEXT("The balance"), Wallet->GetBalance(), static_cast<int64>(1000));
	return true;
}

/** M3 (F4): a reward that doesn't fit goes to a system mail; claiming takes what fits; nothing is ever lost. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTItemMailTest, "PT.Gameplay.Items.MailOverflow", PTItemTest::Flags)

bool FPTItemMailTest::RunTest(const FString& Parameters)
{
	using namespace PTItemTest;
	FPTTestWorld TestWorld;
	AActor* Owner = TestWorld.World->SpawnActor<AActor>();
	UPTInventoryComponent* Inventory = NewObject<UPTInventoryComponent>(Owner);
	Inventory->RegisterComponent();
	UPTWalletComponent* Wallet = NewObject<UPTWalletComponent>(Owner);
	Wallet->RegisterComponent();
	const FPTInventoryRules Rules = MakeRules(/*BagSlots*/ 2, /*DepotSlots*/ 3);
	Inventory->SetRulesOverride(Rules);
	FString Why;
	const auto InMail = [Inventory](const FGuid& MailId) { return PTInventory::CountIn(Inventory->GetItems(), FPTItemLocation(EPTContainerKind::Mail, INDEX_NONE, MailId)); };

	// The bag holds 2 relics; 3 more wait in a mail.
	int32 Mailed = 0;
	TestEqual(TEXT("5 relics granted: 2 fit in the bag"), Inventory->GrantItem(Relic, 5, TEXT("test"), &Mailed), 2);
	TestEqual(TEXT("...3 went to the mail"), Mailed, 3);
	TestEqual(TEXT("...none was lost"), Inventory->CountOf(Relic), 5);
	TestEqual(TEXT("One mail"), Inventory->GetMails().Num(), 1);
	const FGuid MailId = Inventory->GetMails().IsEmpty() ? FGuid() : Inventory->GetMails()[0].MailId;
	TestEqual(TEXT("...holding the 3"), InMail(MailId), 3);
	TestTrue(*FString::Printf(TEXT("The invariants hold with items in a mail (%s)"), *Why), PTInventory::CheckInvariants(Inventory->GetItems(), Rules, &Why));

	// A full bag: the claim takes nothing and the mail stays.
	TestTrue(TEXT("Claiming with a full bag: an honest no"), Inventory->ClaimMail(MailId, Wallet) == EPTItemResult::ContainerFull);
	TestEqual(TEXT("...the mail still holds the 3"), InMail(MailId), 3);
	TestTrue(TEXT("An unknown mail"), Inventory->ClaimMail(FGuid::NewGuid(), Wallet) == EPTItemResult::NoSuchContainer);

	// Room for one: the claim takes one, two stay.
	const FPTItemInstance* InBag = Inventory->GetItems().FindByPredicate([](const FPTItemInstance& Item) { return Item.Location.Kind == EPTContainerKind::Bag; });
	TestTrue(TEXT("One relic to the depot"), InBag && Inventory->MoveItem(InBag->InstanceId, Depot) == EPTItemResult::Ok);
	TestTrue(TEXT("Claiming with one free slot: still not everything"), Inventory->ClaimMail(MailId, Wallet) == EPTItemResult::ContainerFull);
	TestEqual(TEXT("...one was taken, two stay"), InMail(MailId), 2);

	// Room for all: the mail empties and disappears.
	for (int32 Round = 0; Round < 2; ++Round)
	{
		const FPTItemInstance* Next = Inventory->GetItems().FindByPredicate([](const FPTItemInstance& Item) { return Item.Location.Kind == EPTContainerKind::Bag; });
		TestTrue(TEXT("Another relic to the depot"), Next && Inventory->MoveItem(Next->InstanceId, Depot) == EPTItemResult::Ok);
	}
	TestTrue(TEXT("Claiming with room: everything taken"), Inventory->ClaimMail(MailId, Wallet) == EPTItemResult::Ok);
	TestEqual(TEXT("...the mail is gone"), Inventory->GetMails().Num(), 0);
	TestEqual(TEXT("Still exactly 5 relics"), Inventory->CountOf(Relic), 5);

	// A reward by mail with money and a stack: the money goes to the wallet, the stack merges into the bag's.
	Inventory->SetRulesOverride(MakeRules(/*BagSlots*/ 4));
	Inventory->AddToBag(Potion, 15);
	const FGuid Reward = Inventory->SendSystemMail(TEXT("Reward"), { FPTItemGrant(Potion, 10) }, 250);
	TestTrue(TEXT("A reward mail exists"), Reward.IsValid() && Inventory->FindMail(Reward) && Inventory->FindMail(Reward)->Money == 250);
	TestTrue(TEXT("Claimed"), Inventory->ClaimMail(Reward, Wallet) == EPTItemResult::Ok);
	TestEqual(TEXT("The money is in the wallet"), Wallet->GetBalance(), static_cast<int64>(250));
	TestEqual(TEXT("25 potions, merged (20 + 5)"), Inventory->CountOf(Potion), 25);
	TestFalse(TEXT("An empty mail is not sent"), Inventory->SendSystemMail(TEXT("Reward"), {}, 0).IsValid());
	TestFalse(TEXT("A mail of an unknown item is not sent"), Inventory->SendSystemMail(TEXT("Reward"), { FPTItemGrant(999, 1) }, 0).IsValid());
	TestTrue(*FString::Printf(TEXT("The invariants hold at the end (%s)"), *Why), PTInventory::CheckInvariants(Inventory->GetItems(), Inventory->MakeRules(), &Why));
	return true;
}

/** M3 (F3): the binding rule: who an item may go to, a binding only gets stricter, bound stacks keep apart. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTItemBindingTest, "PT.Gameplay.Items.Binding", PTItemTest::Flags)

bool FPTItemBindingTest::RunTest(const FString& Parameters)
{
	using namespace PTItemTest;
	TestTrue(TEXT("Free: to another account"), PTItems::CanTransfer(EPTBinding::Free, EPTItemRecipient::OtherAccount));
	TestTrue(TEXT("Account: to another character of the account"), PTItems::CanTransfer(EPTBinding::Account, EPTItemRecipient::SameAccount));
	TestFalse(TEXT("Account: never to another account"), PTItems::CanTransfer(EPTBinding::Account, EPTItemRecipient::OtherAccount));
	TestTrue(TEXT("Character: its own containers"), PTItems::CanTransfer(EPTBinding::Character, EPTItemRecipient::SameCharacter));
	TestFalse(TEXT("Character: not even the account"), PTItems::CanTransfer(EPTBinding::Character, EPTItemRecipient::SameAccount));
	TestFalse(TEXT("Character: never another account"), PTItems::CanTransfer(EPTBinding::Character, EPTItemRecipient::OtherAccount));
	TestTrue(TEXT("Free -> Account"), PTItems::CanRebind(EPTBinding::Free, EPTBinding::Account));
	FPTItemDefinition Thrown;
	Thrown.Category = EPTItemCategory::Material;
	TestTrue(TEXT("A material may be thrown away"), PTItems::CanDiscard(Thrown));
	Thrown.Category = EPTItemCategory::KeyItem;
	TestFalse(TEXT("A key item is never thrown away"), PTItems::CanDiscard(Thrown));
	TestTrue(TEXT("Account -> Character"), PTItems::CanRebind(EPTBinding::Account, EPTBinding::Character));
	TestFalse(TEXT("Character -> Account (looser)"), PTItems::CanRebind(EPTBinding::Character, EPTBinding::Account));
	TestFalse(TEXT("Account -> Free (looser)"), PTItems::CanRebind(EPTBinding::Account, EPTBinding::Free));

	FPTTestWorld TestWorld;
	AActor* Owner = TestWorld.World->SpawnActor<AActor>();
	UPTInventoryComponent* Inventory = NewObject<UPTInventoryComponent>(Owner);
	Inventory->RegisterComponent();
	Inventory->SetRulesOverride(MakeRules(/*BagSlots*/ 3));
	TestEqual(TEXT("10 free potions"), Inventory->GrantItem(Potion, 10, TEXT("test")), 10);
	TestEqual(TEXT("5 potions bound to the character (a quest reward)"), Inventory->GrantItemBound(Potion, 5, EPTBinding::Character, TEXT("test")), 5);
	TestEqual(TEXT("...in a stack of their own"), Inventory->GetItems().Num(), 2);
	TestEqual(TEXT("A relic can't be granted looser than its definition (Character)"), Inventory->GrantItemBound(Relic, 1, EPTBinding::Free, TEXT("test")), 0);
	const FPTItemInstance* Free = Inventory->GetItems().FindByPredicate([](const FPTItemInstance& Item) { return Item.Binding == EPTBinding::Free; });
	const FPTItemInstance* Bound = Inventory->GetItems().FindByPredicate([](const FPTItemInstance& Item) { return Item.Binding == EPTBinding::Character; });
	if (!TestNotNull(TEXT("The free stack"), Free) || !TestNotNull(TEXT("The bound stack"), Bound))
	{
		return false;
	}
	const FGuid FreeId = Free->InstanceId;
	const FGuid BoundId = Bound->InstanceId;
	TestTrue(TEXT("A bound stack doesn't merge into a free one"), Inventory->MoveItem(BoundId, FPTItemLocation(EPTContainerKind::Bag, Inventory->FindItem(FreeId)->Location.Slot)) == EPTItemResult::SlotOccupied);
	TestTrue(TEXT("Loosening a binding is refused"), Inventory->BindItem(BoundId, EPTBinding::Free) == EPTItemResult::BindingForbids);
	TestTrue(TEXT("Binding the free stack to the character"), Inventory->BindItem(FreeId, EPTBinding::Character) == EPTItemResult::Ok);
	TestTrue(TEXT("...now the two stacks merge (5 + 10 = 15)"), Inventory->MoveItem(BoundId, FPTItemLocation(EPTContainerKind::Bag, Inventory->FindItem(FreeId)->Location.Slot)) == EPTItemResult::Ok
		&& Inventory->GetItems().Num() == 1 && Inventory->CountOf(Potion) == 15);
	// Overflow keeps the binding asked for.
	int32 Mailed = 0;
	Inventory->GrantItemBound(Potion, 100, EPTBinding::Account, TEXT("test"), &Mailed);
	const FPTItemInstance* InMail = Inventory->GetItems().FindByPredicate([](const FPTItemInstance& Item) { return Item.Location.Kind == EPTContainerKind::Mail; });
	TestTrue(TEXT("What overflowed to the mail is account-bound too"), Mailed > 0 && InMail && InMail->Binding == EPTBinding::Account);
	return true;
}

/** M4: using an item on the active creature: the rule, and the effect through a project GameplayEffect. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTItemUseTest, "PT.Gameplay.Items.Use", PTItemTest::Flags)

bool FPTItemUseTest::RunTest(const FString& Parameters)
{
	FPTItemDefinition Potion;
	Potion.ItemId = 1;
	Potion.Use = EPTItemUse::RestoreHealth;
	Potion.UseAmount = 40.f;
	FPTItemDefinition Ether = Potion;
	Ether.Use = EPTItemUse::RestoreMana;
	Ether.UseAmount = 30.f;
	FPTItemDefinition Scale;
	Scale.ItemId = 50;

	FPTItemUseContext Hurt;
	Hurt.bHasTarget = true;
	Hurt.Health = 20.f;
	Hurt.MaxHealth = 80.f;
	Hurt.Mana = 40.f;
	Hurt.MaxMana = 40.f;
	Hurt.SecondsSinceLastUse = 10.0;
	Hurt.Cooldown = 1.f;
	TestTrue(TEXT("A potion on a hurt creature"), PTItemUse::Check(Potion, Hurt) == EPTItemResult::Ok);
	TestTrue(TEXT("An ether with full mana: no effect"), PTItemUse::Check(Ether, Hurt) == EPTItemResult::NoEffect);
	TestTrue(TEXT("An item with no use: not usable"), PTItemUse::Check(Scale, Hurt) == EPTItemResult::NotUsable);
	FPTItemUseContext Context = Hurt;
	Context.bHasTarget = false;
	TestTrue(TEXT("No creature out"), PTItemUse::Check(Potion, Context) == EPTItemResult::NoTarget);
	Context = Hurt;
	Context.bTargetDead = true;
	TestTrue(TEXT("A fainted creature: a potion doesn't revive"), PTItemUse::Check(Potion, Context) == EPTItemResult::NoTarget);
	Context = Hurt;
	Context.SecondsSinceLastUse = 0.4;
	TestTrue(TEXT("Too soon after the last use"), PTItemUse::Check(Potion, Context) == EPTItemResult::OnCooldown);
	Context = Hurt;
	Context.Health = 80.f;
	TestTrue(TEXT("Full health: no effect"), PTItemUse::Check(Potion, Context) == EPTItemResult::NoEffect);

	// Night item 31: a revive wakes the team's first fainted creature in its ball, with a share of its health.
	FPTItemDefinition Revive = Potion;
	Revive.Use = EPTItemUse::Revive;
	Revive.UseAmount = 50.f;
	TestTrue(TEXT("A revive with a fainted creature in a ball"), PTItemUse::Check(Revive, Hurt) == EPTItemResult::Ok);
	Context = Hurt;
	Context.bHasTarget = false;
	TestTrue(TEXT("...with nobody fainted: no effect"), PTItemUse::Check(Revive, Context) == EPTItemResult::NoEffect);
	Context = Hurt;
	Context.SecondsSinceLastUse = 0.4;
	TestTrue(TEXT("...and it waits for the item cooldown"), PTItemUse::Check(Revive, Context) == EPTItemResult::OnCooldown);
	TArray<FPTCreatureInstance> Team;
	Team.SetNum(3);
	for (FPTCreatureInstance& Member : Team)
	{
		Member.InstanceId = FGuid::NewGuid();
		Member.CurrentHP = 50.f;
	}
	TestEqual(TEXT("Nobody fainted: no creature to revive"), PTItemUse::PickRevive(Team, FGuid()), static_cast<int32>(INDEX_NONE));
	Team[0].CurrentHP = 0.f;
	Team[2].CurrentHP = 0.f;
	TestEqual(TEXT("The first fainted one"), PTItemUse::PickRevive(Team, FGuid()), 0);
	TestEqual(TEXT("...but never the one out (its body comes back by itself)"), PTItemUse::PickRevive(Team, Team[0].InstanceId), 2);
	TestEqual(TEXT("Half of 300 health"), PTItemUse::ReviveHealth(300.f, 50.f), 150.f);
	TestEqual(TEXT("At least one point of health"), PTItemUse::ReviveHealth(1.f, 1.f), 1.f);

	FPTTestWorld TestWorld;
	UAbilitySystemComponent* ASC = TestWorld.SpawnAbilityActor();
	ASC->SetNumericAttributeBase(UPTVitalSet::GetMaxHealthAttribute(), 80.f);
	ASC->SetNumericAttributeBase(UPTVitalSet::GetHealthAttribute(), 20.f);
	ASC->SetNumericAttributeBase(UPTManaSet::GetMaxManaAttribute(), 40.f);
	ASC->SetNumericAttributeBase(UPTManaSet::GetManaAttribute(), 5.f);
	TestTrue(TEXT("The potion's effect applies"), PTItemUse::Apply(*ASC, Potion));
	TestEqual(TEXT("Health +40"), ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 60.f);
	TestEqual(TEXT("...and the mana is untouched"), ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()), 5.f);
	PTItemUse::Apply(*ASC, Potion);
	TestEqual(TEXT("A second potion stops at the maximum"), ASC->GetNumericAttribute(UPTVitalSet::GetHealthAttribute()), 80.f);
	TestTrue(TEXT("The ether's effect applies"), PTItemUse::Apply(*ASC, Ether));
	TestEqual(TEXT("Mana +30"), ASC->GetNumericAttribute(UPTManaSet::GetManaAttribute()), 35.f);
	return true;
}

#endif
