// WavePlannerTests.cpp
// Automated checks for the encounter rules. In the editor: Tools → Test Automation → Pathfinder.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EnemyAI/EnemyGroundStrike.h"
#include "EnemyAI/EnemyShieldComponent.h"
#include "Waves/WavePlanner.h"

namespace
{
	constexpr EAutomationTestFlags TestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** The Forest enemies as decided in the design doc. Room 0 = the first combat room. */
	void MakeForest(int32 Room, TArray<FWavePlanCard>& Cards, TArray<FWavePlanSquad>& Squads)
	{
		auto Card = [&Cards](const TCHAR* Id, int32 Cost, EEnemyRole Role) { Cards.Add({ Id, Cost, 1.f, Role, true, true }); };
		Card(TEXT("Slime"), 5, EEnemyRole::Swarm);
		Card(TEXT("Melee"), 8, EEnemyRole::Melee);
		Card(TEXT("Rusher"), 8, EEnemyRole::Rusher);
		Card(TEXT("Shooter"), 10, EEnemyRole::Ranged);
		Squads.Add({ TEXT("Pack"), { { TEXT("Melee"), 3 }, { TEXT("Shooter"), 1 } }, 1.f });
		Squads.Add({ TEXT("Hunt"), { { TEXT("Rusher"), 2 }, { TEXT("Shooter"), 1 } }, 1.f });
		Squads.Add({ TEXT("SlimeRush"), { { TEXT("Slime"), 5 } }, 1.f });
		if (Room >= 1)
		{
			Card(TEXT("Tank"), 18, EEnemyRole::Tank);
			Squads.Add({ TEXT("ShieldWall"), { { TEXT("Tank"), 1 }, { TEXT("Shooter"), 2 } }, 1.f });
		}
		if (Room >= 2)
		{
			Card(TEXT("Bomber"), 15, EEnemyRole::Bomber);
			Squads.Add({ TEXT("Bombardment"), { { TEXT("Bomber"), 1 }, { TEXT("Rusher"), 2 } }, 1.f });
		}
	}

	FWavePlanRules MakeRules(bool bFirstWave, bool bChampion)
	{
		FWavePlanRules Rules;
		Rules.MaxPerRole = { { EEnemyRole::Ranged, 3 }, { EEnemyRole::Tank, 1 }, { EEnemyRole::Bomber, 1 } };
		if (bFirstWave)
		{
			Rules.RequiredRoles = { EEnemyRole::Rusher, EEnemyRole::Ranged };
		}
		Rules.bWantChampion = bChampion;
		return Rules;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWavePlannerForestTest, "Pathfinder.Waves.ForestRules", TestFlags)
bool FWavePlannerForestTest::RunTest(const FString& Parameters)
{
	const int32 Ranges[3][2] = { { 55, 65 }, { 60, 80 }, { 70, 90 } };
	float LastAverageCost = 0.f;

	for (int32 Room = 0; Room < 3; ++Room)
	{
		TArray<FWavePlanCard> Cards;
		TArray<FWavePlanSquad> Squads;
		MakeForest(Room, Cards, Squads);

		int32 Waves = 0, Bodies = 0, Spent = 0, Budgets = 0, CountSum[2] = { 0, 0 };
		TSet<FString> Unique;
		for (int32 Budget = Ranges[Room][0]; Budget <= Ranges[Room][1]; ++Budget)
		{
			for (int32 Seed = 0; Seed < 60; ++Seed)
			{
				const bool bFirst = Seed % 3 == 0;
				const bool bChampion = Room > 0 && Seed % 4 == 0;
				FRandomStream Stream(Seed * 7919 + Budget);
				const FWavePlan Plan = WavePlanner::PlanWave(Cards, Squads, Budget, MakeRules(bFirst, bChampion), Stream);

				TMap<EEnemyRole, int32> Roles;
				int32 Cost = 0, Champions = 0;
				TArray<FString> Names;
				for (const FWavePlanEnemy& Enemy : Plan.Enemies)
				{
					const FWavePlanCard* Card = Cards.FindByPredicate([&](const FWavePlanCard& C) { return C.Id == Enemy.CardId; });
					Cost += Enemy.bChampion ? WavePlanner::GetChampionCost(Card->Cost, 2.5f) : Card->Cost;
					Champions += Enemy.bChampion ? 1 : 0;
					++Roles.FindOrAdd(Card->Role);
					Names.Add(Enemy.CardId.ToString() + (Enemy.bChampion ? TEXT("*") : TEXT("")));
				}
				Names.Sort();
				const FString What = FString::Printf(TEXT("room %d, budget %d, seed %d: %s"), Room + 1, Budget, Seed, *FString::Join(Names, TEXT(" ")));
				Unique.Add(FString::Join(Names, TEXT(" ")));

				TestTrue(TEXT("6 to 8 enemies, ") + What, Plan.Enemies.Num() >= 6 && Plan.Enemies.Num() <= 8);
				TestTrue(TEXT("within budget, ") + What, Cost <= Budget && Cost == Plan.Cost);
				TestTrue(TEXT("role limits, ") + What, Roles.FindRef(EEnemyRole::Ranged) <= 3 && Roles.FindRef(EEnemyRole::Tank) <= 1 && Roles.FindRef(EEnemyRole::Bomber) <= 1);
				TestTrue(TEXT("rusher and shooter, ") + What, !bFirst || (Roles.FindRef(EEnemyRole::Rusher) > 0 && Roles.FindRef(EEnemyRole::Ranged) > 0));
				TestEqual(TEXT("champions, ") + What, Champions, bChampion ? 1 : 0);

				++Waves;
				Bodies += Plan.Enemies.Num();
				Spent += Cost;
				Budgets += Budget;
			}
		}

		const float AverageCost = static_cast<float>(Spent) / Bodies;
		AddInfo(FString::Printf(TEXT("Room %d: %d waves, %d different, %.1f enemies, %.0f%% of budget used, %.1f credits per enemy"),
			Room + 1, Waves, Unique.Num(), static_cast<float>(Bodies) / Waves, 100.f * Spent / Budgets, AverageCost));
		TestTrue(TEXT("uses at least 90% of the budget"), Spent >= Budgets * 0.9f);
		TestTrue(TEXT("waves stay varied"), Unique.Num() >= 25);
		TestTrue(TEXT("later rooms bring tougher enemies"), AverageCost > LastAverageCost);
		LastAverageCost = AverageCost;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWavePlannerEdgeTest, "Pathfinder.Waves.EdgeCases", TestFlags)
bool FWavePlannerEdgeTest::RunTest(const FString& Parameters)
{
	FRandomStream Stream(1);
	const FWavePlanRules Rules = MakeRules(true, true);

	// Nothing to buy.
	TestEqual(TEXT("no cards"), WavePlanner::PlanWave({}, {}, 60, Rules, Stream).Enemies.Num(), 0);

	// Only slimes exist: required roles and champions that aren't affordable must not break the wave.
	const TArray<FWavePlanCard> Slimes = { { TEXT("Slime"), 5, 1.f, EEnemyRole::Swarm, true, false } };
	TestEqual(TEXT("only slimes"), WavePlanner::PlanWave(Slimes, {}, 60, Rules, Stream).Enemies.Num(), 8);
	TestEqual(TEXT("tiny budget"), WavePlanner::PlanWave(Slimes, {}, 11, Rules, Stream).Enemies.Num(), 2);
	TestEqual(TEXT("too poor"), WavePlanner::PlanWave(Slimes, {}, 4, Rules, Stream).Enemies.Num(), 0);

	// Only limited roles: stops at the limits instead of looping forever.
	const TArray<FWavePlanCard> Shooters = { { TEXT("Shooter"), 10, 1.f, EEnemyRole::Ranged, true, false } };
	TestEqual(TEXT("only shooters"), WavePlanner::PlanWave(Shooters, {}, 90, Rules, Stream).Enemies.Num(), 3);

	// The same seed gives the same wave.
	TArray<FWavePlanCard> Cards;
	TArray<FWavePlanSquad> Squads;
	MakeForest(2, Cards, Squads);
	FRandomStream A(42), B(42);
	const FWavePlan PlanA = WavePlanner::PlanWave(Cards, Squads, 80, Rules, A);
	const FWavePlan PlanB = WavePlanner::PlanWave(Cards, Squads, 80, Rules, B);
	bool bSame = PlanA.Enemies.Num() == PlanB.Enemies.Num();
	for (int32 i = 0; bSame && i < PlanA.Enemies.Num(); ++i)
	{
		bSame = PlanA.Enemies[i].CardId == PlanB.Enemies[i].CardId && PlanA.Enemies[i].bChampion == PlanB.Enemies[i].bChampion;
	}
	TestTrue(TEXT("same seed, same wave"), bSame);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyGeometryTest, "Pathfinder.Enemies.ShieldAndMark", TestFlags)
bool FEnemyGeometryTest::RunTest(const FString& Parameters)
{
	const FVector Zero = FVector::ZeroVector;
	const FVector Forward = FVector::ForwardVector;
	TestTrue(TEXT("shield: straight ahead"), UEnemyShieldComponent::IsInFront(Zero, Forward, FVector(500, 0, 300), 60.f));
	TestTrue(TEXT("shield: 50 degrees"), UEnemyShieldComponent::IsInFront(Zero, Forward, FVector(64, 77, 0), 60.f));
	TestFalse(TEXT("shield: 80 degrees"), UEnemyShieldComponent::IsInFront(Zero, Forward, FVector(17, 98, 0), 60.f));
	TestFalse(TEXT("shield: behind"), UEnemyShieldComponent::IsInFront(Zero, Forward, FVector(-500, 0, 0), 60.f));

	TestTrue(TEXT("mark: center"), AEnemyGroundStrike::IsInsideMark(Zero, 300.f, 250.f, FVector(0, 0, 90), 40.f));
	TestTrue(TEXT("mark: edge"), AEnemyGroundStrike::IsInsideMark(Zero, 300.f, 250.f, FVector(310, 0, 90), 40.f));
	TestFalse(TEXT("mark: stepped out"), AEnemyGroundStrike::IsInsideMark(Zero, 300.f, 250.f, FVector(330, 0, 90), 40.f));
	TestFalse(TEXT("mark: on the ledge above"), AEnemyGroundStrike::IsInsideMark(Zero, 300.f, 250.f, FVector(0, 0, 400), 40.f));
	return true;
}

#endif
