// LootDebugCommands.cpp
// Debug-only console commands for trying chests and health shards in any level. Not compiled into Shipping builds.
//
//   Chest.Spawn [Basic|Enchanted|Choice|Blood] [Count]   Puts unlocked chests in front of the player (default 1 Basic, at most 50).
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

	/** On the ground, 3 m in front of the player, facing them. The offsets (cm) move it further away and to the right. */
	static bool FindPlace(UWorld* World, FTransform& OutTransform, float ExtraForward = 0.f, float Right = 0.f)
	{
		const APawn* Player = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
		if (!Player)
		{
			Say(TEXT("No player. Press Play first."));
			return false;
		}
		FVector Location = Player->GetActorLocation() + Player->GetActorForwardVector() * (300.f + ExtraForward)
			+ Player->GetActorRightVector() * Right;
		FHitResult Hit;
		if (World->LineTraceSingleByObjectType(Hit, Location + FVector(0.f, 0.f, 200.f), Location - FVector(0.f, 0.f, 600.f),
			FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(LootDebug), false, Player)))
		{
			Location = Hit.ImpactPoint;
		}
		OutTransform = FTransform(FRotator(0.f, Player->GetActorRotation().Yaw + 180.f, 0.f), Location);
		return true;
	}

	/** Any order: a chest type, a number, both or neither. "Basic 10", "10" and "Blood" all work. */
	static void SpawnChest(const TArray<FString>& Args, UWorld* World)
	{
		constexpr int32 MaxChests = 50;
		constexpr int32 ChestsPerRow = 5;
		constexpr float Spacing = 250.f;

		EChestType Type = EChestType::Basic;
		int32 Count = 1;
		for (const FString& Arg : Args)
		{
			if (Arg.IsNumeric())
			{
				Count = FMath::Clamp(FCString::Atoi(*Arg), 1, MaxChests);
				continue;
			}
			const int64 Value = StaticEnum<EChestType>()->GetValueByNameString(Arg);
			if (Value == INDEX_NONE)
			{
				Say(FString::Printf(TEXT("Unknown chest '%s'. Use Basic, Enchanted, Choice or Blood, then how many."), *Arg));
				return;
			}
			Type = static_cast<EChestType>(Value);
		}

		const FChestRow* Settings = UPathfinderRoomRewardSettings::Get()->FindChest(Type);
		UClass* Class = Settings ? Settings->ChestClass.LoadSynchronous() : nullptr;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			// Rows of five, each centered in front of the player, the next row further away.
			const int32 Row = Index / ChestsPerRow;
			const int32 InThisRow = FMath::Min(ChestsPerRow, Count - Row * ChestsPerRow);
			const float Right = (Index % ChestsPerRow - (InThisRow - 1) * 0.5f) * Spacing;

			FTransform Place;
			if (!FindPlace(World, Place, Row * Spacing, Right))
			{
				return;
			}
			if (APathfinderChest* Chest = World->SpawnActorDeferred<APathfinderChest>(Class ? Class : APathfinderChest::StaticClass(), Place, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
			{
				Chest->ChestType = Type;
				Chest->bStartsLocked = false;
				Chest->FinishSpawning(Place);
			}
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
		TEXT("Puts unlocked chests in front of the player: Chest.Spawn [Basic|Enchanted|Choice|Blood] [Count]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SpawnChest));
	static FAutoConsoleCommandWithWorldAndArgs ShardCommand(TEXT("Shard.Spawn"),
		TEXT("Puts a health shard in front of the player: Shard.Spawn [Large]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SpawnShard));
	static FAutoConsoleCommandWithWorldAndArgs HurtCommand(TEXT("Player.Hurt"),
		TEXT("Takes away part of max health, never kills: Player.Hurt [Percent]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&HurtPlayer));
}

#endif // !UE_BUILD_SHIPPING
