// RoomRewardsComponent.h
// Lives on the Room Director. When a combat room starts, it picks the chests and the health shard for this visit and spawns them
// on the room's Reward Spots. Chests stay locked until the room is cleared; a health shard can be used right away.
// Shops, bosses, elites and start rooms get nothing. A room without Reward Spots gets nothing either.
// The rolls come from the run's seed, so the same seed gives the same chests in the same places.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RoomRewardsComponent.generated.h"

class AHealthShard;
class APathfinderChest;
class ARewardSpot;
class URoomFlowSubsystem;
enum class ERewardSpotType : uint8;

UCLASS(ClassGroup = (Pathfinder))
class PATHFINDEROTHEREARTH_API URoomRewardsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URoomRewardsComponent();

	/** Called once by the Room Director when the room starts. */
	void SpawnRewards();

	/** Called by the Room Director when the room is cleared. */
	void UnlockChests();

	/** This room's chests, locked or not. For the compass. */
	UFUNCTION(BlueprintPure, Category = "Room|Rewards")
	const TArray<APathfinderChest*>& GetChests() const { return ObjectPtrDecay(Chests); }

private:
	void SpawnChests();
	void SpawnShard();

	/** The room's switched-on spots of one type, always in the same order. */
	TArray<ARewardSpot*> FindSpots(ERewardSpotType Type) const;

	/** Own random numbers per room and purpose, so these rolls never change the rest of the run. */
	FRandomStream MakeStream(const TCHAR* Purpose) const;

	const URoomFlowSubsystem* GetRoomFlow() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<APathfinderChest>> Chests;

	FTimerHandle ShardTimer;
};
