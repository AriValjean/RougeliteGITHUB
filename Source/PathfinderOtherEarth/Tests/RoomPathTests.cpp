// RoomPathTests.cpp
// Plays thousands of simulated runs and checks the path rules (Claude Doc "Run rules: rooms, encounters, rewards and progression").
// In the editor: Tools → Test Automation → Pathfinder.
//   Pathfinder.RoomPath.Forest   the rules, with the Forest rooms as planned
//   Pathfinder.RoomPath.Early    chances, the cave exit map, and stages with few rooms
//   Pathfinder.RoomPath.Tables   the real DT_RoomsCPP and DT_StagesCPP, and that every room in the pool has portals

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/DataTable.h"
#include "Engine/Level.h"
#include "RoomFlow/RoomFlowSettings.h"
#include "RoomFlow/RoomPathPlanner.h"

namespace
{
	constexpr EAutomationTestFlags PathTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** How the simulated player picks an exit. */
	enum class EPlayer : uint8 { Random, Fights, Cave, CaveAndElite, Specials };

	TArray<FRoomPathRoom> MakeForest(bool bWithCaveExitMap)
	{
		using enum ERoomType;
		using enum ERoomArea;
		TArray<FRoomPathRoom> Rooms = { { "Start", Start, Surface }, { "Shop", Shop, Surface }, { "Boss", Boss, Surface },
			{ "Entrance", Combat, CaveEntrance, 1.f, 0 },
			{ "Cave1", Combat, Cave }, { "Cave2", Combat, Cave }, { "Cave3", Combat, Cave }, { "CaveShop", Shop, Cave }, { "CaveElite", Elite, Cave },
			{ "Fight1", Combat, Surface }, { "Fight2", Combat, Surface }, { "Fight3", Combat, Surface }, { "Fight4", Combat, Surface }, { "Fight5", Combat, Surface },
			{ "Elite1", Elite, Surface }, { "Elite2", Elite, Surface }, { "Elite3", Elite, Surface }, { "SwitchedOff", Combat, Surface, 0.f } };
		if (bWithCaveExitMap)
		{
			Rooms.Add({ "OutOfCave", Combat, CaveExit });
		}
		return Rooms;
	}

	FStageRow MakeForestRules()
	{
		FStageRow Rules;
		Rules.MinRoomsBeforeBoss = 6;
		return Rules;
	}

	struct FRunResult
	{
		FString Route;
		int32 RoomsBeforeBoss = 0;
		int32 Repeats = 0;
		bool bCave = false;
		bool bEntranceInTime = false;
		bool bCaveOpen = false;
		int32 CaveFights = 0;
		int32 MostExits = 0;
		bool bEliteOffered = false;
	};

	/** Plays one stage from the start room to the boss. Returns the first broken rule, or an empty text. */
	FString PlayStage(const TArray<FRoomPathRoom>& Rooms, const FStageRow& Rules, int32 Seed, EPlayer Player, FRunResult& Result)
	{
		FRandomStream Stream(Seed);
		FRandomStream Choice(Seed * 7 + 13); // the player's own dice, so they don't disturb the run's
		FRoomPathState State;
		auto FindRoom = [&](FName Id) { return Rooms.FindByPredicate([Id](const FRoomPathRoom& Room) { return Room.Id == Id; }); };
		const bool bStageHasShop = Rooms.ContainsByPredicate([](const FRoomPathRoom& R) { return R.Type == ERoomType::Shop && R.Area == ERoomArea::Surface && R.Weight > 0.f; });
		const bool bHasExitMap = Rooms.ContainsByPredicate([](const FRoomPathRoom& R) { return R.Area == ERoomArea::CaveExit && R.Weight > 0.f; });

		FPortalOption Via;
		Via.RoomId = RoomPathPlanner::PickStartRoom(Rooms, Stream);
		const FRoomPathRoom* Room = FindRoom(Via.RoomId);
		if (!Room) { return TEXT("no start room"); }

		TSet<FName> Seen;
		const FRoomPathRoom* Before = nullptr;
		bool bInCave = false;
		int32 SinceCave = INDEX_NONE; // fights and elites after the cave exit room
		bool bWasShopForBoss = false;

		for (int32 Step = 0; Step < 40; ++Step)
		{
			// ---- Arrive ----
			Result.Route += (Step ? TEXT(" > ") : TEXT("")) + Room->Id.ToString();
			if (Room->Weight <= 0.f) { return TEXT("a room with Weight 0"); }
			if (Room->Area == ERoomArea::Cave)
			{
				if (!bInCave && !(Before->Area == ERoomArea::CaveEntrance && Via.bEntersCave)) { return TEXT("a cave room outside the cave"); }
				if (!bInCave && Result.bCave) { return TEXT("a second cave visit"); }
				bInCave = Result.bCave = true;
				Result.CaveFights += Room->Type == ERoomType::Combat ? 1 : 0;
			}
			else if (bInCave)
			{
				if (!Via.bLeavesCave) { return TEXT("left the cave without the way out"); }
				if (Room->Type != ERoomType::Combat) { return TEXT("the room after the cave isn't a fight"); }
				if (bHasExitMap && Room->Area != ERoomArea::CaveExit) { return TEXT("the way out doesn't lead to the cave exit room"); }
				bInCave = false;
				SinceCave = 0;
			}
			else
			{
				if (Room->Area == ERoomArea::CaveExit) { return TEXT("the cave exit room without a cave"); }
				SinceCave += SinceCave != INDEX_NONE && RoomPathPlanner::IsOncePerRun(Room->Type) ? 1 : 0;
			}
			if (Room->Type == ERoomType::Boss)
			{
				if (bStageHasShop && !bWasShopForBoss) { return TEXT("the boss doesn't come from a shop"); }
				if (Result.RoomsBeforeBoss < Rules.MinRoomsBeforeBoss) { return TEXT("the boss comes too early"); }
				if (SinceCave != INDEX_NONE && SinceCave < Rules.RoomsAfterCave) { return TEXT("the boss comes too soon after the cave"); }
				return FString();
			}
			if (RoomPathPlanner::IsOncePerRun(Room->Type))
			{
				Result.Repeats += Seen.Contains(Room->Id) ? 1 : 0;
				Seen.Add(Room->Id);
			}

			const int32 ClearedBefore = State.RoomsCleared;
			RoomPathPlanner::EnterRoom(State, *Room, Via, Rules, Rooms, Stream);
			if (Room->Area == ERoomArea::CaveEntrance)
			{
				Result.bEntranceInTime = ClearedBefore < Rules.CaveEntranceMaxRoom;
				Result.bCaveOpen = State.bCaveOpen;
				if (State.bCaveOpen && !Result.bEntranceInTime) { return TEXT("the cave mouth is open too late in the stage"); }
			}

			// ---- Clear ----
			// As in the maps: 2 or 3 exits, 1 in start and cave elite rooms. The same room always has the same exits.
			const int32 NumExits = Room->Type == ERoomType::Start || (Room->Type == ERoomType::Elite && bInCave) ? 1
				: Room->Area == ERoomArea::CaveEntrance ? 3 : bInCave ? 2 : 2 + GetTypeHash(Room->Id.ToString()) % 2;
			TArray<int32> Portals;
			for (int32 Index = 0; Index < NumExits; ++Index) { Portals.Add(Index); }
			const bool bBossShop = State.bBossShop;
			RoomPathPlanner::ClearRoom(State);
			Result.RoomsBeforeBoss += Room->Type != ERoomType::Start && !bBossShop ? 1 : 0;
			const TArray<FPortalOption> Options = RoomPathPlanner::RollExits(State, Rules, Rooms, Portals, Stream);

			// ---- Exits ----
			if (Options.IsEmpty()) { return TEXT("no exit"); }
			Result.MostExits = FMath::Max(Result.MostExits, Options.Num());
			TSet<FName> Targets;
			TSet<int32> Indexes;
			int32 Shops = 0, Elites = 0, Fights = 0;
			const FPortalOption* BossExit = nullptr;
			for (const FPortalOption& Option : Options)
			{
				if (!Portals.Contains(Option.PortalIndex)) { return TEXT("an exit the room doesn't have"); }
				Targets.Add(Option.RoomId);
				Indexes.Add(Option.PortalIndex);
				Shops += Option.RoomType == ERoomType::Shop;
				Elites += Option.RoomType == ERoomType::Elite;
				Fights += Option.RoomType == ERoomType::Combat && !Option.bEntersCave;
				BossExit = Option.RoomType == ERoomType::Boss ? &Option : BossExit;
				if (Option.bEntersCave && Option.PortalIndex != Room->CavePortalIndex) { return TEXT("the cave behind the wrong exit"); }
			}
			if (Targets.Num() != Options.Num() || Indexes.Num() != Options.Num()) { return TEXT("two exits are the same"); }
			if (Shops > 1 || Elites > 1) { return TEXT("two shops or two elites at once"); }
			if (BossExit && Options.Num() > 1) { return TEXT("the boss isn't the only exit"); }
			if (bBossShop && !BossExit) { return TEXT("the shop before the boss doesn't lead to the boss"); }
			if (Fights == 0 && !BossExit && !Options[0].bBossShop) { return TEXT("no fight to choose"); }
			if (Room->Area == ERoomArea::CaveEntrance)
			{
				if (State.bCaveOpen != Options.ContainsByPredicate([](const FPortalOption& O) { return O.bEntersCave; })) { return TEXT("the cave mouth doesn't match"); }
			}
			if (Elites && Room->Type == ERoomType::Elite) { return TEXT("two elites in a row"); }
			if (Room->Type == ERoomType::Start && (Options.Num() != 1 || Fights != 1)) { return TEXT("the start room must lead to one fight"); }
			Result.bEliteOffered |= Elites > 0;
			bWasShopForBoss = Room->Type == ERoomType::Shop;

			// ---- Walk on ----
			const FPortalOption* Next = &Options[Choice.RandHelper(Options.Num())];
			for (const FPortalOption& Option : Options)
			{
				const bool bSpecial = Option.RoomType == ERoomType::Elite || Option.RoomType == ERoomType::Shop;
				if ((Player == EPlayer::Fights && Option.RoomType == ERoomType::Combat && !Option.bEntersCave)
					|| (Player == EPlayer::Specials && bSpecial)
					|| ((Player == EPlayer::Cave || Player == EPlayer::CaveAndElite) && Option.bEntersCave)
					|| (Player == EPlayer::CaveAndElite && bInCave && bSpecial))
				{
					Next = &Option;
					break;
				}
			}
			Via = *Next;
			Before = Room;
			Room = FindRoom(Via.RoomId);
			if (!Room) { return TEXT("a room that doesn't exist"); }
		}
		return TEXT("the boss never came");
	}

	/** Plays many runs with every kind of player. False after the first broken rule, with the route. */
	bool PlayMany(FAutomationTestBase& Test, const TCHAR* Name, const TArray<FRoomPathRoom>& Rooms, const FStageRow& Rules, int32 RunsEach,
		TFunctionRef<void(const FRunResult&, EPlayer)> Each)
	{
		for (const EPlayer Player : { EPlayer::Random, EPlayer::Fights, EPlayer::Cave, EPlayer::CaveAndElite, EPlayer::Specials })
		{
			for (int32 Seed = 1; Seed <= RunsEach; ++Seed)
			{
				FRunResult Result;
				const FString Broken = PlayStage(Rooms, Rules, Seed, Player, Result);
				if (!Broken.IsEmpty())
				{
					Test.AddError(FString::Printf(TEXT("%s, seed %d, player %d: %s. Route: %s"), Name, Seed, static_cast<int32>(Player), *Broken, *Result.Route));
					return false;
				}
				Each(Result, Player);
			}
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoomPathForestTest, "Pathfinder.RoomPath.Forest", PathTestFlags)
bool FRoomPathForestTest::RunTest(const FString& Parameters)
{
	const FStageRow Rules = MakeForestRules();
	for (const bool bExitMap : { false, true })
	{
		int32 Runs = 0, Caves = 0, InTime = 0, Open = 0, Repeats = 0, NoElite = 0, Longest = 0, Shortest = 99, MostExits = 0, WrongLength = 0, WrongFights = 0;
		FString LongestRoute;
		if (!PlayMany(*this, bExitMap ? TEXT("with the cave exit map") : TEXT("without it"), MakeForest(bExitMap), Rules, 4000, [&](const FRunResult& R, EPlayer)
		{
			++Runs;
			Caves += R.bCave;
			InTime += R.bEntranceInTime;
			Open += R.bEntranceInTime && R.bCaveOpen;
			Repeats += R.Repeats;
			NoElite += !R.bEliteOffered;
			WrongLength += !R.bCave && R.RoomsBeforeBoss != 6;
			WrongFights += R.bCave && R.CaveFights != 3;
			Shortest = FMath::Min(Shortest, R.RoomsBeforeBoss);
			MostExits = FMath::Max(MostExits, R.MostExits);
			if (R.RoomsBeforeBoss > Longest) { Longest = R.RoomsBeforeBoss; LongestRoute = R.Route; }
		}))
		{
			return false;
		}
		TestEqual(TEXT("no fight or elite repeats"), Repeats, 0);
		TestEqual(TEXT("every run offers an elite"), NoElite, 0);
		TestEqual(TEXT("without a cave: exactly 6 rooms"), WrongLength, 0);
		TestEqual(TEXT("in the cave: exactly 3 fights"), WrongFights, 0);
		TestEqual(TEXT("up to 3 exits"), MostExits, 3);
		TestTrue(TEXT("the cave mouth opens about half the time"), FMath::IsNearlyEqual(static_cast<float>(Open) / InTime, 0.5f, 0.02f));
		TestTrue(TEXT("a cave run stays under 12 rooms"), Longest <= 11);
		TestTrue(TEXT("some runs visit the cave"), Caves > 1000);
		AddInfo(FString::Printf(TEXT("PATHS %s: %d runs, %d visit the cave, entrance met in time in %d, open in %d. Rooms before the boss: %d to %d. Longest: %s"),
			bExitMap ? TEXT("(cave exit map)") : TEXT("(no cave exit map)"), Runs, Caves, InTime, Open, Shortest, Longest, *LongestRoute));
	}

	FRunResult A, B;
	PlayStage(MakeForest(true), Rules, 77, EPlayer::Random, A);
	PlayStage(MakeForest(true), Rules, 77, EPlayer::Random, B);
	TestEqual(TEXT("the same seed gives the same run"), A.Route, B.Route);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoomPathEarlyTest, "Pathfinder.RoomPath.Early", PathTestFlags)
bool FRoomPathEarlyTest::RunTest(const FString& Parameters)
{
	int32 Caves = 0;
	auto Count = [&](const FRunResult& R, EPlayer) { Caves += R.bCave; };

	FStageRow Never = MakeForestRules();
	Never.CaveOpenChance = 0.f;
	PlayMany(*this, TEXT("cave chance 0"), MakeForest(true), Never, 300, Count);
	TestEqual(TEXT("chance 0 = never a cave"), Caves, 0);

	int32 Closed = 0;
	FStageRow Always = MakeForestRules();
	Always.CaveOpenChance = 1.f;
	PlayMany(*this, TEXT("cave chance 1"), MakeForest(true), Always, 300, [&](const FRunResult& R, EPlayer) { Closed += R.bEntranceInTime && !R.bCaveOpen; });
	TestEqual(TEXT("chance 1 = always open"), Closed, 0);

	// A small stage without a cave, elites or enough rooms (like Pantheon today): rooms may repeat, but the run never gets stuck.
	FStageRow Small;
	Small.MinRoomsBeforeBoss = 6;
	using enum ERoomType;
	const TArray<FRoomPathRoom> Few = { { "Start", Start }, { "A", Combat }, { "B", Combat }, { "Shop", Shop }, { "Boss", Boss } };
	PlayMany(*this, TEXT("few rooms"), Few, Small, 300, [](const FRunResult&, EPlayer) {});
	const TArray<FRoomPathRoom> NoShop = { { "Start", Start }, { "A", Combat }, { "B", Combat }, { "Boss", Boss } };
	PlayMany(*this, TEXT("no shop"), NoShop, Small, 100, [](const FRunResult&, EPlayer) {});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoomPathTablesTest, "Pathfinder.RoomPath.Tables", PathTestFlags)
bool FRoomPathTablesTest::RunTest(const FString& Parameters)
{
	const UPathfinderRoomFlowSettings* Settings = GetDefault<UPathfinderRoomFlowSettings>();
	const UDataTable* RoomsTable = Settings->RoomsTable.LoadSynchronous();
	const UDataTable* StagesTable = Settings->StagesTable.LoadSynchronous();
	if (!TestNotNull(TEXT("DT_RoomsCPP"), RoomsTable) || !TestNotNull(TEXT("DT_StagesCPP"), StagesTable))
	{
		return false;
	}

	// Every room a run can pick has a map with a portal and a room director in it.
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	const FName PortalBlueprint = TEXT("/Game/items/Portal/BP_BasePortal"), DirectorBlueprint = TEXT("/Game/Systems/RoomFlowSystem/BP_RoomDirector");
	RoomsTable->ForeachRow<FRoomRow>(TEXT("RoomPathTables"), [&](const FName& Key, const FRoomRow& Row)
	{
		if (Row.Weight <= 0.f) { return; }
		const FString Map = Row.Level.GetLongPackageName();
		TArray<FName> Uses;
		if (!Registry.GetDependencies(FName(*Map), Uses))
		{
			AddError(FString::Printf(TEXT("%s: map '%s' doesn't exist"), *Key.ToString(), *Map));
			return;
		}
		// Maps with One File Per Actor keep their actors in separate files.
		TArray<FAssetData> Actors;
		for (const FString& Folder : ULevel::GetExternalActorsPaths(Map))
		{
			Registry.ScanPathsSynchronous({ Folder });
			Registry.GetAssetsByPath(FName(*Folder), Actors, true, true);
		}
		for (const FAssetData& Actor : Actors) { Registry.GetDependencies(Actor.PackageName, Uses); }
		if (!Uses.Contains(PortalBlueprint)) { AddError(FString::Printf(TEXT("%s: %s has no portal, so a run gets stuck there. Add exits or set Weight to 0."), *Key.ToString(), *Map)); }
		if (!Uses.Contains(DirectorBlueprint)) { AddError(FString::Printf(TEXT("%s: %s has no room director, so it can't be cleared. Add one or set Weight to 0."), *Key.ToString(), *Map)); }
	});

	StagesTable->ForeachRow<FStageRow>(TEXT("RoomPathTables"), [&](const FName& StageId, const FStageRow& Rules)
	{
		TArray<FRoomPathRoom> Rooms;
		RoomsTable->ForeachRow<FRoomRow>(TEXT("RoomPathTables"), [&](const FName& Key, const FRoomRow& Row)
		{
			if (Row.Stage == StageId)
			{
				Rooms.Add({ Key, Row.RoomType, Row.Area, Row.Weight, Row.CavePortalIndex });
				if (Row.Area == ERoomArea::Surface && Row.Weight > 0.f && Key.ToString().Contains(TEXT("Cave")))
				{
					AddError(FString::Printf(TEXT("%s is called a cave room, but its Area is Surface"), *Key.ToString()));
				}
			}
		});
		int32 Runs = 0, Caves = 0, Repeats = 0, Longest = 0;
		PlayMany(*this, *StageId.ToString(), Rooms, Rules, 1000, [&](const FRunResult& R, EPlayer)
		{
			++Runs;
			Caves += R.bCave;
			Repeats += R.Repeats > 0;
			Longest = FMath::Max(Longest, R.RoomsBeforeBoss);
		});
		AddInfo(FString::Printf(TEXT("PATHS %s: %d runs, %d visit a cave, %d repeat a room, at most %d rooms before the boss"), *StageId.ToString(), Runs, Caves, Repeats, Longest));
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
