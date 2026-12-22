// WavePlanner.h
// Decides what one wave is made of. Plain C++ with no world or assets, so the rules can be tested on their own
// (Tests/WavePlannerTests.cpp).
//
// The rules (Level design decisions, section 5): 6 to 8 enemies whatever the budget, so a bigger budget buys TOUGHER
// enemies and not a bigger crowd; at most a few of each special role; some roles are required (a rusher and a shooter
// in every room); at most one Champion, which costs 2.5 times its normal price.
//
// How: it builds many random waves that respect the limits, then picks one of those that use the budget best.

#pragma once

#include "CoreMinimal.h"
#include "Waves/WaveTypes.h"

/** An enemy the planner may buy. */
struct FWavePlanCard
{
	FName Id;
	int32 Cost = 1;
	float Weight = 1.f;
	EEnemyRole Role = EEnemyRole::Melee;
	/** False = only as part of a squad. */
	bool bSingle = true;
	bool bCanBeChampion = true;
};

/** A squad the planner may buy as one package. */
struct FWavePlanSquad
{
	FName Id;
	TArray<TPair<FName, int32>> Members; // card ID, count
	float Weight = 1.f;
};

struct FWavePlanRules
{
	int32 MinEnemies = 6;
	int32 MaxEnemies = 8;

	/** Most of a role in one wave. Roles that aren't listed have no limit. */
	TMap<EEnemyRole, int32> MaxPerRole;

	/** Roles this wave must contain (skipped if no card has the role). */
	TArray<EEnemyRole> RequiredRoles;

	bool bWantChampion = false;
	float ChampionCostMultiplier = 2.5f;
};

struct FWavePlanEnemy
{
	FName CardId;
	/** Enemies with the same group come from one squad and spawn together. */
	int32 Group = 0;
	bool bChampion = false;
	int32 Cost = 0;
};

struct FWavePlan
{
	TArray<FWavePlanEnemy> Enemies;
	int32 Cost = 0;
	int32 GroupCount = 0;
};

namespace WavePlanner
{
	PATHFINDEROTHEREARTH_API FWavePlan PlanWave(const TArray<FWavePlanCard>& Cards, const TArray<FWavePlanSquad>& Squads,
		int32 Budget, const FWavePlanRules& Rules, FRandomStream& Stream);

	PATHFINDEROTHEREARTH_API int32 GetChampionCost(int32 NormalCost, float Multiplier);
}
