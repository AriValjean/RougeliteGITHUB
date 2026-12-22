// RoomFightTests.cpp
// Plays the Forest combat rooms by itself: walks into the arena, lets the enemies come, kills them one by one, and checks
// that the rules hold and nothing gets stuck. Needs a running game, so it isn't in the editor's test list. Run it with:
//   UnrealEditor-Cmd <project> /Game/Levels/Menu/<any map> -game -nullrhi -benchmark -fps=30
//     -ExecCmds="Waves.ForceCombatRoom 3, Automation RunTests PathfinderRooms;Quit"      (room 3 = all enemy types)

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AIController.h"
#include "Navigation/CrowdFollowingComponent.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Combat/HealthComponent.h"
#include "EnemyAI/EnemyAttackLimitSubsystem.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "RoomFlow/ArenaTrigger.h"
#include "RoomFlow/RoomDirector.h"
#include "Tests/AutomationCommon.h"
#include "Waves/WaveDirectorComponent.h"

namespace
{
	UWorld* GetGameWorld()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if ((Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE) && Context.World())
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	int32 CountEnemies(UWorld* World)
	{
		int32 Count = 0;
		for (TActorIterator<AEnemyCharacterBase> It(World); It; ++It)
		{
			++Count;
		}
		return Count;
	}

	bool FindGround(UWorld* World, double X, double Y, FVector& Out)
	{
		FHitResult Hit;
		FCollisionObjectQueryParams Objects(ECC_WorldStatic);
		if (!World->LineTraceSingleByObjectType(Hit, FVector(X, Y, 700.0), FVector(X, Y, -1500.0), Objects))
		{
			return false;
		}
		Out = Hit.ImpactPoint;
		return true;
	}
}

/** Plays one room; returns true when it is finished. */
class FPlayRoomCommand : public IAutomationLatentCommand
{
public:
	FPlayRoomCommand(FAutomationTestBase* InTest, const FString& InMap) : Test(InTest), Map(InMap) {}

	virtual bool Update() override
	{
		UWorld* World = GetGameWorld();
		ACharacter* Player = World ? UGameplayStatics::GetPlayerCharacter(World, 0) : nullptr;
		if (!Player || !World->HasBegunPlay())
		{
			return Fail(++Frames > 900, TEXT("no player character"));
		}
		const double Now = World->GetTimeSeconds();
		ARoomDirector* Director = nullptr;
		for (TActorIterator<ARoomDirector> It(World); It; ++It)
		{
			Director = *It;
		}
		UWaveDirectorComponent* Waves = Director ? Director->FindComponentByClass<UWaveDirectorComponent>() : nullptr;
		UHealthComponent* PlayerHealth = UHealthComponent::FindHealthComponent(Player);
		if (!Waves || !PlayerHealth)
		{
			return Fail(true, TEXT("no room director or player health"));
		}

		// 1. Stand at the entrance: nothing may happen.
		if (Phase == 0)
		{
			if (Now < 4.0)
			{
				return false;
			}
			Test->TestTrue(Map + TEXT(": waits for the player"), Waves->IsWaitingForArena());
			Test->TestEqual(Map + TEXT(": no enemies yet"), CountEnemies(World), 0);
			Test->TestFalse(Map + TEXT(": exits stay shut"), Director->IsRoomCleared());
			AArenaTrigger* Trigger = nullptr;
			for (TActorIterator<AArenaTrigger> It(World); It; ++It)
			{
				Trigger = *It;
			}
			if (!Trigger)
			{
				return Fail(true, TEXT("no arena trigger"));
			}
			FVector Ground;
			FindGround(World, Trigger->GetActorLocation().X, 0.0, Ground);
			Player->SetActorLocation(Ground + FVector(0.0, 0.0, 120.0), false, nullptr, ETeleportType::TeleportPhysics);
			StartTime = Now;
			Phase = 1;
			return false;
		}

		// 2. The fight has to start.
		if (Phase == 1)
		{
			if (Waves->GetCurrentWave() == 0)
			{
				return Fail(Now - StartTime > 5.0, TEXT("waves didn't start"));
			}
			FVector Ground;
			if (FindGround(World, 0.0, 0.0, Ground))
			{
				Player->SetActorLocation(Ground + FVector(0.0, 0.0, 120.0), false, nullptr, ETeleportType::TeleportPhysics);
			}
			Phase = 2;
			return false;
		}

		// 3. Fight.
		if (Director->IsRoomCleared())
		{
			Report(Now);
			return true;
		}

		if (PlayerHealth->GetCurrentHealth() < PlayerHealth->GetMaxHealth())
		{
			++HitsTaken;
			DamageTaken += PlayerHealth->GetMaxHealth() - PlayerHealth->GetCurrentHealth();
			PlayerHealth->RestoreCurrentHealth(PlayerHealth->GetMaxHealth());
		}

		int32 Alive = 0;
		TMap<FString, int32> AliveByClass;
		AEnemyCharacterBase* Oldest = nullptr;
		double OldestAge = 0.0;
		for (TActorIterator<AEnemyCharacterBase> It(World); It; ++It)
		{
			AEnemyCharacterBase* Enemy = *It;
			if (Enemy->IsDead())
			{
				continue;
			}
			++Alive;
			const FString Class = Enemy->GetClass()->GetName();
			++AliveByClass.FindOrAdd(Class);

			FTrack& Track = Tracks.FindOrAdd(Enemy);
			const FVector Location = Enemy->GetActorLocation();
			if (Track.Born < 0.0)
			{
				Track.Born = Now;
				Track.LastMove = Now;
				Track.LastLocation = Location;
				Track.Spawn = Location;
				const AAIController* AI = Cast<AAIController>(Enemy->GetController());
				bAllAvoid &= AI && AI->GetPathFollowingComponent() && AI->GetPathFollowingComponent()->IsA<UCrowdFollowingComponent>();
				FNavLocation From, To;
				UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
				const FVector Extent(150.0, 150.0, 400.0);
				if (Nav && Nav->ProjectPointToNavigation(Location, From, Extent) && Nav->ProjectPointToNavigation(Player->GetActorLocation(), To, Extent))
				{
					const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, From.Location, To.Location);
					if (!Path || !Path->IsValid() || Path->IsPartial())
					{
						Test->AddError(FString::Printf(TEXT("%s: %s spawned at %.0f %.0f %.0f, where it can't reach the player"), *Map, *Class, Location.X, Location.Y, Location.Z));
					}
				}
				++Seen.FindOrAdd(Class + (Enemy->IsChampion() ? TEXT("*") : TEXT("")));
			}
			if (Enemy->IsAttacking() || FVector::Dist2D(Location, Track.LastLocation) > 60.0)
			{
				Attackers.Add(Class);
				if (!Enemy->IsAttacking())
				{
					Track.LastLocation = Location;
				}
				if (Track.bStuck && Track.StuckIndex != INDEX_NONE)
				{
					Stuck[Track.StuckIndex] += FString::Printf(TEXT(" -> moved on after %.0f s"), Now - Track.LastMove);
					Track.StuckIndex = INDEX_NONE;
				}
				Track.LastMove = Now;
			}
			const double Distance = FVector::Dist2D(Location, Player->GetActorLocation());
			const bool bInPlace = Enemy->KeepsDistance() ? (Distance < Enemy->GetPreferredMaxDistance() + 200.0) : Distance < 350.0;
			if (!bInPlace && Now - Track.LastMove > 5.0 && !Track.bStuck)
			{
				Track.bStuck = true;
				Track.StuckIndex = Stuck.Num();
				const AAIController* AI = Cast<AAIController>(Enemy->GetController());
				double Nearest = 1.0e6;
				for (TActorIterator<AEnemyCharacterBase> Other(World); Other; ++Other)
				{
					if (*Other != Enemy && !Other->IsDead())
					{
						Nearest = FMath::Min(Nearest, FVector::Dist2D(Location, Other->GetActorLocation()));
					}
				}
				Stuck.Add(FString::Printf(TEXT("%s at %.0f %.0f %.0f, %.0f from the player, spawned %.0f %.0f %.0f s ago, move status %d (0 idle, 1 waiting, 2 paused, 3 moving), speed %.0f, wants to move %d, on ground %d, nearest enemy %.0f"),
					*Class, Location.X, Location.Y, Location.Z, Distance, Track.Spawn.X, Track.Spawn.Y, Now - Track.Born,
					AI ? int32(AI->GetMoveStatus()) : -1, Enemy->GetVelocity().Size(),
					Enemy->GetCharacterMovement()->GetCurrentAcceleration().IsNearlyZero() ? 0 : 1, Enemy->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0, Nearest));
			}
			if (Now - Track.Born > OldestAge)
			{
				OldestAge = Now - Track.Born;
				Oldest = Enemy;
			}
		}

		MaxAlive = FMath::Max(MaxAlive, Alive);
		for (const TPair<FString, int32>& Pair : AliveByClass)
		{
			int32& Max = MaxByClass.FindOrAdd(Pair.Key);
			Max = FMath::Max(Max, Pair.Value);
		}
		if (const UEnemyAttackLimitSubsystem* Limits = UEnemyAttackLimitSubsystem::Get(World))
		{
			MaxMelee = FMath::Max(MaxMelee, Limits->GetActiveAttackers(EEnemyAttackKind::Melee));
			MaxRanged = FMath::Max(MaxRanged, Limits->GetActiveAttackers(EEnemyAttackKind::Projectile));
		}

		// Kill the oldest one every 2.5 seconds, once it had time to reach the player.
		if (Oldest && OldestAge > 9.0 && Now - LastKill > 2.5)
		{
			LastKill = Now;
			UHealthComponent::FindHealthComponent(Oldest)->Kill(Player);
		}

		if (Now - StartTime > 240.0)
		{
			Report(Now);
			return Fail(true, TEXT("room not cleared after 240 s"));
		}
		return false;
	}

private:
	bool Fail(bool bFailed, const TCHAR* Why)
	{
		if (bFailed)
		{
			Test->AddError(Map + TEXT(": ") + Why);
		}
		return bFailed;
	}

	void Report(double Now)
	{
		auto Join = [](const TMap<FString, int32>& Counts)
		{
			TArray<FString> Parts;
			for (const TPair<FString, int32>& Pair : Counts)
			{
				Parts.Add(FString::Printf(TEXT("%s %d"), *Pair.Key.Replace(TEXT("BP_Enemy_"), TEXT("")).Replace(TEXT("_C"), TEXT("")), Pair.Value));
			}
			return FString::Join(Parts, TEXT(", "));
		};
		Test->AddInfo(FString::Printf(TEXT("ROOM %s: %.0f s | seen: %s | most alive %d (%s) | attacking at once: melee %d, shots %d | player hit %d times for %.0f | stuck %d"),
			*Map, Now - StartTime, *Join(Seen), MaxAlive, *Join(MaxByClass), MaxMelee, MaxRanged, HitsTaken, DamageTaken, Stuck.Num()));
		for (const FString& Where : Stuck)
		{
			Test->AddInfo(TEXT("STUCK ") + Map + TEXT(": ") + Where);
		}
		Test->TestTrue(Map + TEXT(": at most 10 alive"), MaxAlive <= 10);
		Test->TestTrue(Map + TEXT(": at most 3 melee and 2 shots at once"), MaxMelee <= 3 && MaxRanged <= 2);
		Test->TestTrue(Map + TEXT(": the player gets hit"), HitsTaken > 0);
		Test->TestTrue(Map + TEXT(": enemies steer around each other"), bAllAvoid);
		Test->TestTrue(Map + TEXT(": at most 1 enemy stuck"), Stuck.Num() <= 1);
	}

	struct FTrack
	{
		double Born = -1.0;
		double LastMove = 0.0;
		FVector LastLocation = FVector::ZeroVector;
		FVector Spawn = FVector::ZeroVector;
		bool bStuck = false;
		int32 StuckIndex = INDEX_NONE;
	};

	FAutomationTestBase* Test;
	FString Map;
	int32 Frames = 0;
	int32 Phase = 0;
	double StartTime = 0.0;
	double LastKill = 0.0;
	int32 MaxAlive = 0, MaxMelee = 0, MaxRanged = 0, HitsTaken = 0;
	double DamageTaken = 0.0;
	bool bAllAvoid = true;
	TMap<TWeakObjectPtr<AEnemyCharacterBase>, FTrack> Tracks;
	TMap<FString, int32> Seen, MaxByClass;
	TSet<FString> Attackers;
	TArray<FString> Stuck;
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FRoomFightTest, "PathfinderRooms.Fight", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

void FRoomFightTest::GetTests(TArray<FString>& OutNames, TArray<FString>& OutCommands) const
{
	for (const TCHAR* Map : { TEXT("Forest_BeachClaude"), TEXT("Forest_ClaudeTest2"), TEXT("Forest_CaveEntrance_Claude"),
		TEXT("Forest_CaveRoom1_Claude"), TEXT("Forest_CaveRoom2_Claude"), TEXT("Forest_CaveRoom3_Claude"),
		TEXT("Forest_Lake_Claude"), TEXT("Forest_Mill_Claude"), TEXT("Forest_Marsh_Claude") })
	{
		OutNames.Add(Map);
		OutCommands.Add(Map);
	}
}

bool FRoomFightTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Levels/Stages/Forest_1/") + Parameters, true);
	ADD_LATENT_AUTOMATION_COMMAND(FPlayRoomCommand(this, Parameters));
	return true;
}

#endif
