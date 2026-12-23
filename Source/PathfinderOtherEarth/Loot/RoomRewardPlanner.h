// RoomRewardPlanner.h
// Decides which chests a room gets, and in which spots. Plain C++ with no world or assets, so the
// rules can be tested on their own (Tests/RoomRewardTests.cpp). The numbers live in DT_ChestsCPP and DT_RoomRewardsCPP.

#pragma once

#include "CoreMinimal.h"
#include "Loot/PathfinderLootTypes.h"

struct FRoomRewardPlanner
{
	/**
	 * None, one or two chests, never two of the same type.
	 * RoomChance: chance (0-1) that the room has chests at all. SecondChance: chance that a room with a chest has a second one.
	 */
	static TArray<EChestType> RollChests(FRandomStream& Stream, const TMap<EChestType, float>& Weights, float RoomChance,
		float SecondChance, int32 NumSpots);

	/** Picks Count different spots out of NumSpots (fewer if there aren't enough). */
	static TArray<int32> PickSpots(FRandomStream& Stream, int32 NumSpots, int32 Count);

private:
	static int32 WeightedIndex(FRandomStream& Stream, const TArray<float>& Weights);
};
