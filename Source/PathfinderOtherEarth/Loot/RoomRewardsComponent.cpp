// RoomRewardsComponent.cpp

#include "Loot/RoomRewardsComponent.h"

#include "Combat/HealthComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Loot/HealthShard.h"
#include "Loot/PathfinderChest.h"
#include "Loot/RewardSpot.h"
#include "Loot/RoomRewardPlanner.h"
#include "Loot/RoomRewardSettings.h"
#include "Misc/Crc.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRoomRewards, Log, All);

URoomRewardsComponent::URoomRewardsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

const URoomFlowSubsystem* URoomRewardsComponent::GetRoomFlow() const
{
	const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<URoomFlowSubsystem>() : nullptr;
}

FRandomStream URoomRewardsComponent::MakeStream(const TCHAR* Purpose) const
{
	const URoomFlowSubsystem* RoomFlow = GetRoomFlow();
	const FString Key = FString::Printf(TEXT("%d_%s_%d_%s"), RoomFlow->RunSeed, *RoomFlow->CurrentRoomId.ToString(),
		RoomFlow->RoomsCompletedThisRun, Purpose);
	return FRandomStream(static_cast<int32>(FCrc::StrCrc32(*Key)));
}

TArray<ARewardSpot*> URoomRewardsComponent::FindSpots(ERewardSpotType Type) const
{
	TArray<ARewardSpot*> Spots;
	for (TActorIterator<ARewardSpot> It(GetWorld()); It; ++It)
	{
		// Same level as the director, so this keeps working once rooms are streamed in next to each other.
		if (It->bEnabled && It->SpotType == Type && It->GetLevel() == GetOwner()->GetLevel())
		{
			Spots.Add(*It);
		}
	}
	Spots.Sort([](const ARewardSpot& A, const ARewardSpot& B) { return A.GetName() < B.GetName(); });
	return Spots;
}

void URoomRewardsComponent::SpawnRewards()
{
	const URoomFlowSubsystem* RoomFlow = GetRoomFlow();
	if (!RoomFlow || !RoomFlow->IsRunActive() || RoomFlow->CurrentRoomType != ERoomType::Combat)
	{
		return;
	}
	SpawnChests();

	// A moment later: the player's health from the last room is only restored after the level has started.
	GetWorld()->GetTimerManager().SetTimer(ShardTimer, this, &URoomRewardsComponent::SpawnShard, 0.5f, false);
}

void URoomRewardsComponent::SpawnChests()
{
	const UPathfinderRoomRewardSettings* Settings = UPathfinderRoomRewardSettings::Get();
	const TArray<ARewardSpot*> Spots = FindSpots(ERewardSpotType::Chest);
	if (Spots.IsEmpty())
	{
		UE_LOG(LogRoomRewards, Log, TEXT("No chest spots in this room (place Reward Spot actors), so no chests."));
		return;
	}

	TMap<EChestType, float> Weights;
	for (const EChestType Type : TEnumRange<EChestType>())
	{
		if (const FChestRow* Row = Settings->FindChest(Type))
		{
			Weights.Add(Type, Row->Weight);
		}
	}
	if (Weights.IsEmpty())
	{
		UE_LOG(LogRoomRewards, Warning, TEXT("No chests: the Chest Table in Project Settings > Game > Room Rewards is missing or empty."));
		return;
	}
	const FRoomRewardRow Rewards = UPathfinderRoomRewardSettings::GetRoomRewards(this);

	FRandomStream Stream = MakeStream(TEXT("Chests"));
	const TArray<EChestType> Types = FRoomRewardPlanner::RollChests(Stream, Weights, 1.f - Rewards.NoChestChance, Rewards.SecondChestChance, Spots.Num());
	const TArray<int32> Picked = FRoomRewardPlanner::PickSpots(Stream, Spots.Num(), Types.Num());

	for (int32 Index = 0; Index < Picked.Num(); ++Index)
	{
		TSubclassOf<APathfinderChest> Class = Settings->FindChest(Types[Index])->ChestClass.LoadSynchronous();
		if (!Class)
		{
			Class = APathfinderChest::StaticClass();
		}
		const FTransform Transform = Spots[Picked[Index]]->GetRewardTransform();
		FActorSpawnParameters Params;
		Params.OverrideLevel = GetOwner()->GetLevel();
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Params.bDeferConstruction = true;
		if (APathfinderChest* Chest = GetWorld()->SpawnActor<APathfinderChest>(Class, Transform, Params))
		{
			Chest->ChestType = Types[Index];
			Chest->bStartsLocked = true;
			Chest->FinishSpawning(Transform);
			Chests.Add(Chest);
			UE_LOG(LogRoomRewards, Log, TEXT("%s chest at %s."), *StaticEnum<EChestType>()->GetNameStringByValue(static_cast<int64>(Types[Index])),
				*Spots[Picked[Index]]->GetName());
		}
	}
}

void URoomRewardsComponent::SpawnShard()
{
	const TArray<ARewardSpot*> Spots = FindSpots(ERewardSpotType::HealthShard);
	if (Spots.IsEmpty())
	{
		return;
	}

	const FRoomRewardRow Rewards = UPathfinderRoomRewardSettings::GetRoomRewards(this);
	const UHealthComponent* Health = UHealthComponent::FindHealthComponent(UGameplayStatics::GetPlayerPawn(this, 0));
	const bool bLowHealth = Health && Health->GetHealthPercent() < Rewards.LowHealthBelow;

	FRandomStream Stream = MakeStream(TEXT("Shards"));
	const bool bSpawn = Stream.FRand() < (bLowHealth ? Rewards.LowHealthShardChance : Rewards.ShardChance);
	UE_LOG(LogRoomRewards, Log, TEXT("Health shard: %s%s."), bSpawn ? TEXT("yes") : TEXT("no"), bLowHealth ? TEXT(" (low health chance)") : TEXT(""));
	if (!bSpawn)
	{
		return;
	}

	UClass* Class = UPathfinderRoomRewardSettings::Get()->ShardClass.LoadSynchronous();
	const FTransform Transform = Spots[Stream.RandHelper(Spots.Num())]->GetRewardTransform();
	FActorSpawnParameters Params;
	Params.OverrideLevel = GetOwner()->GetLevel();
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.bDeferConstruction = true;
	if (AHealthShard* Shard = GetWorld()->SpawnActor<AHealthShard>(Class ? Class : AHealthShard::StaticClass(), Transform, Params))
	{
		Shard->bLarge = Stream.FRand() < Rewards.LargeShardChance;
		Shard->FinishSpawning(Transform);
	}
}

void URoomRewardsComponent::UnlockChests()
{
	for (APathfinderChest* Chest : Chests)
	{
		if (IsValid(Chest))
		{
			Chest->Unlock();
		}
	}
}
