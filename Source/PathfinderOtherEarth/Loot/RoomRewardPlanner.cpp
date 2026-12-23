// RoomRewardPlanner.cpp

#include "Loot/RoomRewardPlanner.h"

int32 FRoomRewardPlanner::WeightedIndex(FRandomStream& Stream, const TArray<float>& Weights)
{
	float Total = 0.f;
	for (const float Weight : Weights)
	{
		Total += FMath::Max(0.f, Weight);
	}
	if (Total <= 0.f)
	{
		return INDEX_NONE;
	}

	float Roll = Stream.FRand() * Total;
	int32 Last = INDEX_NONE;
	for (int32 Index = 0; Index < Weights.Num(); ++Index)
	{
		if (Weights[Index] <= 0.f)
		{
			continue;
		}
		Last = Index;
		if (Roll < Weights[Index])
		{
			break;
		}
		Roll -= Weights[Index];
	}
	return Last;
}

TArray<EChestType> FRoomRewardPlanner::RollChests(FRandomStream& Stream, const TMap<EChestType, float>& Weights, float RoomChance,
	float SecondChance, int32 NumSpots)
{
	TArray<EChestType> Result;
	if (NumSpots <= 0 || Stream.FRand() >= RoomChance)
	{
		return Result;
	}

	// Sorted, so the same seed gives the same chests whatever order the settings were saved in.
	TArray<EChestType> Types;
	Weights.GetKeys(Types);
	Types.Sort();

	const int32 Count = NumSpots > 1 && Stream.FRand() < SecondChance ? 2 : 1;
	for (int32 Chest = 0; Chest < Count; ++Chest)
	{
		TArray<float> TypeWeights;
		for (const EChestType Type : Types)
		{
			TypeWeights.Add(Weights[Type]);
		}
		const int32 Picked = WeightedIndex(Stream, TypeWeights);
		if (Picked == INDEX_NONE)
		{
			break;
		}
		Result.Add(Types[Picked]);
		Types.RemoveAt(Picked); // never two of the same type
	}
	return Result;
}

TArray<int32> FRoomRewardPlanner::PickSpots(FRandomStream& Stream, int32 NumSpots, int32 Count)
{
	TArray<int32> Free;
	for (int32 Index = 0; Index < NumSpots; ++Index)
	{
		Free.Add(Index);
	}

	TArray<int32> Result;
	while (Result.Num() < Count && Free.Num() > 0)
	{
		const int32 Picked = Stream.RandHelper(Free.Num());
		Result.Add(Free[Picked]);
		Free.RemoveAt(Picked);
	}
	return Result;
}
