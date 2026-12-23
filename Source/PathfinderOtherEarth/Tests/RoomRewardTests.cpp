// RoomRewardTests.cpp
// Automated checks for the chest and Miser's Tooth rules. In the editor: Tools → Test Automation → Pathfinder.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Accessory/AccessoryEffect_MisersTooth.h"
#include "Blueprint/UserWidget.h"
#include "Engine/StaticMesh.h"
#include "Loot/PathfinderLootStatics.h"
#include "Loot/RoomRewardPlanner.h"
#include "Loot/RoomRewardSettings.h"
#include "Sound/SoundBase.h"

namespace
{
	constexpr EAutomationTestFlags RewardTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRewardChestRollTest, "Pathfinder.Rewards.ChestRolls", RewardTestFlags)
bool FRewardChestRollTest::RunTest(const FString& Parameters)
{
	const TMap<EChestType, float> Weights = { { EChestType::Choice, 20.f }, { EChestType::Basic, 60.f }, { EChestType::Enchanted, 20.f } };
	constexpr int32 Rooms = 20000;

	FRandomStream Stream(7);
	int32 Second = 0, Same = 0, WrongCount = 0;
	TMap<EChestType, int32> First;
	for (int32 Room = 0; Room < Rooms; ++Room)
	{
		const TArray<EChestType> Chests = FRoomRewardPlanner::RollChests(Stream, Weights, 1.f, 0.35f, 4);
		if (Chests.Num() < 1 || Chests.Num() > 2)
		{
			++WrongCount;
			continue;
		}
		++First.FindOrAdd(Chests[0]);
		Second += Chests.Num() == 2;
		Same += Chests.Num() == 2 && Chests[0] == Chests[1];
	}
	TestEqual(TEXT("always one or two chests"), WrongCount, 0);
	TestEqual(TEXT("never two of the same type"), Same, 0);
	TestTrue(TEXT("about 35% have a second chest"), FMath::IsNearlyEqual(Second / float(Rooms), 0.35f, 0.02f));
	TestTrue(TEXT("about 60% Basic"), FMath::IsNearlyEqual(First[EChestType::Basic] / float(Rooms), 0.6f, 0.02f));
	TestTrue(TEXT("about 20% Choice"), FMath::IsNearlyEqual(First[EChestType::Choice] / float(Rooms), 0.2f, 0.02f));

	TestEqual(TEXT("no spots, no chests"), FRoomRewardPlanner::RollChests(Stream, Weights, 1.f, 1.f, 0).Num(), 0);
	TestEqual(TEXT("one spot, one chest"), FRoomRewardPlanner::RollChests(Stream, Weights, 1.f, 1.f, 1).Num(), 1);
	TestEqual(TEXT("room chance 0, no chests"), FRoomRewardPlanner::RollChests(Stream, Weights, 0.f, 1.f, 4).Num(), 0);
	TestEqual(TEXT("one type, one chest"), FRoomRewardPlanner::RollChests(Stream, { { EChestType::Basic, 1.f } }, 1.f, 1.f, 4).Num(), 1);

	// A type with weight 0 never appears, not even as the second chest.
	for (int32 Try = 0; Try < 500; ++Try)
	{
		if (FRoomRewardPlanner::RollChests(Stream, { { EChestType::Basic, 1.f }, { EChestType::Choice, 0.f } }, 1.f, 1.f, 4).Contains(EChestType::Choice))
		{
			AddError(TEXT("a type with weight 0 was picked"));
			break;
		}
	}

	// The same seed gives the same room.
	FRandomStream A(99), B(99);
	TestTrue(TEXT("same seed, same chests"), FRoomRewardPlanner::RollChests(A, Weights, 1.f, 0.35f, 4) == FRoomRewardPlanner::RollChests(B, Weights, 1.f, 0.35f, 4));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRewardSpotTest, "Pathfinder.Rewards.Spots", RewardTestFlags)
bool FRewardSpotTest::RunTest(const FString& Parameters)
{
	FRandomStream Stream(3);
	int32 Used[4] = {};
	for (int32 Try = 0; Try < 4000; ++Try)
	{
		const TArray<int32> Spots = FRoomRewardPlanner::PickSpots(Stream, 4, 2);
		if (Spots.Num() != 2 || Spots[0] == Spots[1] || !FMath::IsWithin(Spots[0], 0, 4) || !FMath::IsWithin(Spots[1], 0, 4))
		{
			AddError(TEXT("two different spots expected"));
			return false;
		}
		++Used[Spots[0]];
		++Used[Spots[1]];
	}
	for (const int32 Count : Used)
	{
		TestTrue(TEXT("every spot is used about equally often"), FMath::IsNearlyEqual(Count / 4000.f, 0.5f, 0.05f));
	}
	TestEqual(TEXT("never more than there are"), FRoomRewardPlanner::PickSpots(Stream, 1, 2).Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRewardTableTest, "Pathfinder.Rewards.Tables", RewardTestFlags)
bool FRewardTableTest::RunTest(const FString& Parameters)
{
	const UPathfinderRoomRewardSettings* Settings = UPathfinderRoomRewardSettings::Get();
	for (const EChestType Type : TEnumRange<EChestType>())
	{
		TestNotNull(FString::Printf(TEXT("DT_ChestsCPP has %s"), *UPathfinderRoomRewardSettings::GetChestRowName(Type).ToString()), Settings->FindChest(Type));
	}
	const UDataTable* Rooms = Settings->RoomRewardTable.LoadSynchronous();
	TestTrue(TEXT("DT_RoomRewardsCPP has Default"), Rooms && Rooms->GetRowMap().Contains(TEXT("Default")));

	// What each rarity row promises, whatever its exact weights are.
	const UDataTable* Rarities = Settings->RarityTable.LoadSynchronous();
	if (!TestNotNull(TEXT("rarity table"), Rarities))
	{
		return true;
	}
	TestTrue(TEXT("has Blood"), Rarities->GetRowMap().Contains(TEXT("Blood")));
	TestTrue(TEXT("has Blood_LowHealth"), Rarities->GetRowMap().Contains(TEXT("Blood_LowHealth")));
	for (int32 Try = 0; Try < 500; ++Try)
	{
		if (UPathfinderLootStatics::RollRarityRow(TEXT("Blood"), Rarities) < EItemRarity::Rare
			|| UPathfinderLootStatics::RollRarityRow(TEXT("Blood_LowHealth"), Rarities) < EItemRarity::Unique)
		{
			AddError(TEXT("Blood must give Rare or better, and Unique or better at low health"));
			break;
		}
	}

	TestNotNull(TEXT("accessory popup"), Settings->AccessoryPopupClass.LoadSynchronous());
	TestNotNull(TEXT("placeholder chest"), Settings->PlaceholderBase.LoadSynchronous());
	TestNotNull(TEXT("placeholder lid"), Settings->PlaceholderLid.LoadSynchronous());
	TestNotNull(TEXT("chest sound"), Settings->ChestOpenSound.LoadSynchronous());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMisersToothTest, "Pathfinder.Rewards.MisersTooth", RewardTestFlags)
bool FMisersToothTest::RunTest(const FString& Parameters)
{
	auto Bonus = [](int32 Gold) { return UAccessoryEffect_MisersTooth::ComputeBonus(Gold, 0.02f, 0.3f); };
	TestEqual(TEXT("no gold"), Bonus(0), 0.f);
	TestEqual(TEXT("99 gold is not a step yet"), Bonus(99), 0.f);
	TestEqual(TEXT("100 gold = 2%"), Bonus(100), 0.02f);
	TestEqual(TEXT("550 gold = 10%"), Bonus(550), 0.1f);
	TestEqual(TEXT("capped at 30%"), Bonus(5000), 0.3f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
