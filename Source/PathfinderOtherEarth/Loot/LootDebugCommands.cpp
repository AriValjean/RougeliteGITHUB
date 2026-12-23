// LootDebugCommands.cpp
// Debug-only console commands for trying chests and health shards in any level. Not compiled into Shipping builds.
//
//   Chest.Spawn [Basic|Enchanted|Choice|Blood]   Puts an unlocked chest in front of the player (default Basic).
//   Shard.Spawn [Large]                    Puts a health shard in front of the player.
//   Player.Hurt [Percent]                  Takes away part of max health (default 50), never kills. For trying shards and the Blood chest.

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Combat/HealthComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Loot/HealthShard.h"
#include "Loot/PathfinderChest.h"
#include "Loot/RoomRewardSettings.h"

namespace PathfinderLootDebug
{
	static void Say(const FString& Message)
	{
		UE_LOG(LogTemp, Log, TEXT("%s"), *Message);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, 5.f, FColor::Orange, Message);
		}
	}

	/** On the ground, 3 m in front of the player, facing them. */
	static bool FindPlace(UWorld* World, FTransform& OutTransform)
	{
		const APawn* Player = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
		if (!Player)
		{
			Say(TEXT("No player. Press Play first."));
			return false;
		}
		FVector Location = Player->GetActorLocation() + Player->GetActorForwardVector() * 300.f;
		FHitResult Hit;
		if (World->LineTraceSingleByObjectType(Hit, Location + FVector(0.f, 0.f, 200.f), Location - FVector(0.f, 0.f, 600.f),
			FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(LootDebug), false, Player)))
		{
			Location = Hit.ImpactPoint;
		}
		OutTransform = FTransform(FRotator(0.f, Player->GetActorRotation().Yaw + 180.f, 0.f), Location);
		return true;
	}

	static void SpawnChest(const TArray<FString>& Args, UWorld* World)
	{
		int64 Type = static_cast<int64>(EChestType::Basic);
		if (Args.Num() > 0)
		{
			Type = StaticEnum<EChestType>()->GetValueByNameString(Args[0]);
			if (Type == INDEX_NONE)
			{
				Say(FString::Printf(TEXT("Unknown chest '%s'. Use Basic, Enchanted, Choice or Blood."), *Args[0]));
				return;
			}
		}
		FTransform Place;
		if (!FindPlace(World, Place))
		{
			return;
		}
		const FChestRow* Settings = UPathfinderRoomRewardSettings::Get()->FindChest(static_cast<EChestType>(Type));
		UClass* Class = Settings ? Settings->ChestClass.LoadSynchronous() : nullptr;
		if (APathfinderChest* Chest = World->SpawnActorDeferred<APathfinderChest>(Class ? Class : APathfinderChest::StaticClass(), Place, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Chest->ChestType = static_cast<EChestType>(Type);
			Chest->bStartsLocked = false;
			Chest->FinishSpawning(Place);
		}
	}

	static void SpawnShard(const TArray<FString>& Args, UWorld* World)
	{
		FTransform Place;
		if (!FindPlace(World, Place))
		{
			return;
		}
		UClass* Class = UPathfinderRoomRewardSettings::Get()->ShardClass.LoadSynchronous();
		if (AHealthShard* Shard = World->SpawnActorDeferred<AHealthShard>(Class ? Class : AHealthShard::StaticClass(), Place, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
		{
			Shard->bLarge = Args.Num() > 0 && Args[0].Equals(TEXT("Large"), ESearchCase::IgnoreCase);
			Shard->FinishSpawning(Place);
		}
	}

	static void HurtPlayer(const TArray<FString>& Args, UWorld* World)
	{
		if (UHealthComponent* Health = World ? UHealthComponent::FindHealthComponent(UGameplayStatics::GetPlayerPawn(World, 0)) : nullptr)
		{
			Health->SpendHealth(Health->GetMaxHealth() * (Args.Num() > 0 ? FCString::Atof(*Args[0]) : 50.f) / 100.f);
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs ChestCommand(TEXT("Chest.Spawn"),
		TEXT("Puts an unlocked chest in front of the player: Chest.Spawn [Basic|Enchanted|Choice|Blood]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SpawnChest));
	static FAutoConsoleCommandWithWorldAndArgs ShardCommand(TEXT("Shard.Spawn"),
		TEXT("Puts a health shard in front of the player: Shard.Spawn [Large]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SpawnShard));
	static FAutoConsoleCommandWithWorldAndArgs HurtCommand(TEXT("Player.Hurt"),
		TEXT("Takes away part of max health, never kills: Player.Hurt [Percent]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&HurtPlayer));
}

#endif // !UE_BUILD_SHIPPING
