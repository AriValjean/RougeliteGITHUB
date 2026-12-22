// EnemyCombatTests.cpp
// Spawns real enemies in a small temporary world and plays short fights with fake time.
// In the editor: Tools → Test Automation → Pathfinder.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnemyAI/EnemyAIController.h"
#include "EnemyAI/EnemyAttackLimitSubsystem.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "EnemyAI/EnemyCombatSettings.h"
#include "EnemyAI/EnemyGroundStrike.h"
#include "EnemyAI/EnemyProjectile.h"
#include "EnemyAI/EnemyShieldComponent.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "RoomFlow/ArenaTrigger.h"
#include "Stats/PathfinderStatTypes.h"
#include "Stats/StatsManagerComponent.h"

namespace
{
	constexpr EAutomationTestFlags EnemyTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** A temporary game world that is thrown away at the end of the test. */
	struct FTestWorld
	{
		UWorld* World = nullptr;
		UDataTable* StatsTable = nullptr;

		FTestWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("PathfinderTestWorld"));
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
			World->SetBegunPlay(true); // normally done by the game mode, which this world doesn't have

			StatsTable = NewObject<UDataTable>();
			StatsTable->AddToRoot();
			StatsTable->RowStruct = FCharacterStatsRow::StaticStruct();
			FCharacterStatsRow Row;
			Row.BaseMaxHealth = 100.f;
			Row.BaseDefense = 0.f;
			Row.BaseAttackDamage = 10.f;
			Row.BaseAttackSpeed = 1.f;
			StatsTable->AddRow(TEXT("Test"), Row);
		}

		~FTestWorld()
		{
			StatsTable->RemoveFromRoot();
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		void Run(float Seconds)
		{
			for (float Time = 0.f; Time < Seconds; Time += 1.f / 60.f)
			{
				World->Tick(LEVELTICK_All, 1.f / 60.f);
				++GFrameCounter;
			}
		}

		template <typename T>
		T* SpawnCharacter(const FVector& Location, const FRotator& Rotation = FRotator::ZeroRotator, bool bShield = false)
		{
			const FTransform Transform(Rotation, Location);
			T* Character = World->SpawnActorDeferred<T>(T::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Character->GetCharacterMovement()->GravityScale = 0.f;
			UStatsManagerComponent* Stats = NewObject<UStatsManagerComponent>(Character);
			Stats->ClassStatsRow.DataTable = StatsTable;
			Stats->ClassStatsRow.RowName = TEXT("Test");
			Character->AddInstanceComponent(Stats);
			Character->AddInstanceComponent(NewObject<UHealthComponent>(Character));
			Character->AddInstanceComponent(NewObject<UStatusEffectComponent>(Character));
			if (bShield)
			{
				UEnemyShieldComponent* Shield = NewObject<UEnemyShieldComponent>(Character);
				Shield->SetupAttachment(Character->GetRootComponent());
				Shield->SetRelativeLocation(FVector(70.f, 0.f, 0.f));
				Character->AddInstanceComponent(Shield);
			}
			Character->FinishSpawning(Transform);
			Character->RegisterAllComponents();
			check(Character->HasActorBegunPlay());
			Stats->InitializeStats();
			return Character;
		}

		AEnemyCharacterBase* SpawnEnemy(const FVector& Location, const FEnemyAttack& Attack, AActor* Target)
		{
			AEnemyCharacterBase* Enemy = SpawnCharacter<AEnemyCharacterBase>(Location, (Target->GetActorLocation() - Location).Rotation());
			const FArrayProperty* Property = FindFProperty<FArrayProperty>(AEnemyCharacterBase::StaticClass(), TEXT("Attacks"));
			*Property->ContainerPtrToValuePtr<TArray<FEnemyAttack>>(Enemy) = { Attack };
			if (AEnemyAIController* AI = Cast<AEnemyAIController>(Enemy->GetController()))
			{
				AI->SetAttackTarget(Target);
			}
			return Enemy;
		}
	};

	float HealthOf(const AActor* Actor) { return UHealthComponent::FindHealthComponent(Actor)->GetCurrentHealth(); }

	FEnemyAttack MakeShot()
	{
		FEnemyAttack Attack;
		Attack.Kind = EEnemyAttackKind::Projectile;
		Attack.ProjectileClass = AEnemyProjectile::StaticClass();
		Attack.MaxRange = 2500.f;
		Attack.FireDelay = 0.5f;
		Attack.RecoverTime = 0.3f;
		Attack.Cooldown = 3.f;
		return Attack;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyShotTest, "Pathfinder.Enemies.Shots", EnemyTestFlags)
bool FEnemyShotTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	ACharacter* Player = Test.SpawnCharacter<ACharacter>(FVector(1500.f, 0.f, 0.f));
	AEnemyCharacterBase* Shooter = Test.SpawnEnemy(FVector::ZeroVector, MakeShot(), Player);
	// A friend standing in the line of fire must not block the shot or get hurt.
	AEnemyCharacterBase* Friend = Test.SpawnEnemy(FVector(700.f, 0.f, 0.f), MakeShot(), Player);

	if (!TestNotNull(TEXT("shooter has a controller"), Shooter->GetController()) || !TestEqual(TEXT("attack is ready"), Shooter->ChooseAttack(Player), 0))
	{
		return false;
	}

	TestTrue(TEXT("shot starts"), Shooter->StartAttack(0));
	Test.Run(0.4f);
	TestEqual(TEXT("no damage during the warning"), HealthOf(Player), 100.f);
	Test.Run(1.6f);
	TestEqual(TEXT("standing still: hit once for 10"), HealthOf(Player), 90.f);
	TestEqual(TEXT("no friendly fire"), HealthOf(Friend), 100.f);
	TestFalse(TEXT("attack is over"), Shooter->IsAttacking());
	TestEqual(TEXT("cooldown"), Shooter->ChooseAttack(Player), static_cast<int32>(INDEX_NONE));

	// Dodge: step aside after the shot has left.
	Test.Run(1.5f);
	TestTrue(TEXT("second shot starts"), Shooter->StartAttack(0));
	Test.Run(0.7f);
	Player->SetActorLocation(FVector(1500.f, 300.f, 0.f));
	Test.Run(1.5f);
	TestEqual(TEXT("sidestep dodges"), HealthOf(Player), 90.f);

	// A stun during the warning cancels the shot and gives the attack turn back.
	Test.Run(1.5f);
	TestTrue(TEXT("third shot starts"), Shooter->StartAttack(0));
	Test.Run(0.2f);
	UStatusEffectComponent::FindStatusEffects(Shooter)->ApplyStun(TEXT("Test"), 0.5f);
	TestFalse(TEXT("stun cancels the attack"), Shooter->IsAttacking());
	TestEqual(TEXT("turn is free again"), UEnemyAttackLimitSubsystem::Get(Test.World)->GetActiveAttackers(EEnemyAttackKind::Projectile), 0);
	Test.Run(2.f);
	TestEqual(TEXT("cancelled shot never fires"), HealthOf(Player), 90.f);

	// A wall in between: hold fire.
	Test.Run(1.5f);
	TestEqual(TEXT("ready with a clear view"), Shooter->ChooseAttack(Player), 0);
	AActor* Wall = Test.World->SpawnActor<AActor>();
	UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
	Box->SetBoxExtent(FVector(20.f, 600.f, 400.f));
	Box->SetCollisionProfileName(TEXT("BlockAll"));
	Wall->SetRootComponent(Box);
	Box->RegisterComponent();
	Wall->SetActorLocation(FVector(400.f, 0.f, 0.f));
	TestEqual(TEXT("doesn't shoot at a wall"), Shooter->ChooseAttack(Player), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyTurnsTest, "Pathfinder.Enemies.AttackTurns", EnemyTestFlags)
bool FEnemyTurnsTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	ACharacter* Player = Test.SpawnCharacter<ACharacter>(FVector(1500.f, 0.f, 0.f));
	TArray<AEnemyCharacterBase*> Shooters;
	for (int32 i = 0; i < 4; ++i)
	{
		Shooters.Add(Test.SpawnEnemy(FVector(0.f, i * 200.f, 0.f), MakeShot(), Player));
	}
	const int32 Limit = UPathfinderEnemyCombatSettings::Get()->MaxRangedAttackers;
	int32 Started = 0;
	for (AEnemyCharacterBase* Shooter : Shooters)
	{
		Started += Shooter->StartAttack(0) ? 1 : 0;
	}
	TestEqual(TEXT("only the limit fires together"), Started, Limit);
	TestEqual(TEXT("the others don't even try"), Shooters[3]->ChooseAttack(Player), static_cast<int32>(INDEX_NONE));

	// Killing one that is mid-attack frees its turn.
	UHealthComponent::FindHealthComponent(Shooters[0])->Kill(nullptr);
	TestTrue(TEXT("a waiting shooter takes over"), Shooters[3]->StartAttack(0));
	Test.Run(1.2f);
	TestTrue(TEXT("turns come back when attacks end"), Shooters[2]->StartAttack(0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBomberTest, "Pathfinder.Enemies.GroundMark", EnemyTestFlags)
bool FEnemyBomberTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	ACharacter* Player = Test.SpawnCharacter<ACharacter>(FVector(2000.f, 0.f, 0.f));
	FEnemyAttack Attack;
	Attack.Kind = EEnemyAttackKind::GroundMark;
	Attack.GroundStrikeClass = AEnemyGroundStrike::StaticClass();
	Attack.MaxRange = 2500.f;
	Attack.FireDelay = 0.3f;
	Attack.Cooldown = 3.f;
	AEnemyCharacterBase* Bomber = Test.SpawnEnemy(FVector::ZeroVector, Attack, Player);

	TestTrue(TEXT("mark starts"), Bomber->StartAttack(0));
	Test.Run(1.6f);
	TestEqual(TEXT("1.5 s to get out"), HealthOf(Player), 100.f);
	Test.Run(0.4f);
	TestEqual(TEXT("staying inside: hit once"), HealthOf(Player), 90.f);

	Test.Run(1.5f);
	TestTrue(TEXT("second mark starts"), Bomber->StartAttack(0));
	Test.Run(0.8f);
	Player->SetActorLocation(FVector(2000.f, 400.f, 0.f));
	Test.Run(1.5f);
	TestEqual(TEXT("walking out avoids it"), HealthOf(Player), 90.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyShieldTest, "Pathfinder.Enemies.Shield", EnemyTestFlags)
bool FEnemyShieldTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AEnemyCharacterBase* Tank = Test.SpawnCharacter<AEnemyCharacterBase>(FVector::ZeroVector, FRotator::ZeroRotator, true);
	ACharacter* Front = Test.SpawnCharacter<ACharacter>(FVector(1000.f, 0.f, 0.f));
	ACharacter* Back = Test.SpawnCharacter<ACharacter>(FVector(-1000.f, 0.f, 0.f));
	UHealthComponent* Health = UHealthComponent::FindHealthComponent(Tank);
	UEnemyShieldComponent* Shield = Tank->FindComponentByClass<UEnemyShieldComponent>();

	auto Hit = [Health](AActor* From, bool bShot, float Poise)
	{
		FDamageInfo Info;
		Info.Amount = 10.f;
		Info.bBlockableShot = bShot;
		Info.PoiseDamage = Poise;
		Info.Instigator = From;
		float Final = 0.f;
		return Health->TakeDamage(Info, Final);
	};

	TestFalse(TEXT("front shot is blocked"), Hit(Front, true, 5.f));
	TestTrue(TEXT("shot from behind lands"), Hit(Back, true, 5.f));
	TestTrue(TEXT("melee and skills go through"), Hit(Front, false, 5.f));
	TestTrue(TEXT("...without breaking it"), Shield->IsShieldUp());
	TestTrue(TEXT("heavy hit lands"), Hit(Front, true, 40.f));
	TestFalse(TEXT("...and breaks it"), Shield->IsShieldUp());
	TestTrue(TEXT("broken: front shots land"), Hit(Front, true, 5.f));

	// The box in front catches hitscan traces while it is up, and is gone while broken.
	auto TraceDistance = [&Test, Front]()
	{
		FHitResult Trace;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Front);
		return Test.World->LineTraceSingleByObjectType(Trace, FVector(1000.f, 90.f, 0.f), FVector(-900.f, 90.f, 0.f), FCollisionObjectQueryParams(ECC_Pawn), Params)
			? Trace.Distance : -1.f;
	};
	TestEqual(TEXT("broken: a shot past the body isn't caught"), TraceDistance(), -1.f);
	Test.Run(Shield->BrokenDuration + 0.2f);
	TestTrue(TEXT("shield comes back"), Shield->IsShieldUp());
	TestTrue(TEXT("up: covers the enemies behind it"), TraceDistance() > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyChampionTest, "Pathfinder.Enemies.Champion", EnemyTestFlags)
bool FEnemyChampionTest::RunTest(const FString& Parameters)
{
	FTestWorld Test;
	AEnemyCharacterBase* Enemy = Test.SpawnCharacter<AEnemyCharacterBase>(FVector::ZeroVector);
	const float FeetBefore = Enemy->GetActorLocation().Z - Enemy->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	Enemy->MakeChampion();
	Enemy->MakeChampion(); // twice must not stack

	const UPathfinderEnemyCombatSettings* Settings = UPathfinderEnemyCombatSettings::Get();
	const UStatsManagerComponent* Stats = Enemy->FindComponentByClass<UStatsManagerComponent>();
	TestEqual(TEXT("health"), HealthOf(Enemy), 100.f * Settings->ChampionHealthMultiplier, 0.1f);
	TestEqual(TEXT("damage"), Stats->GetTotal(ECharacterStatType::AttackDamage), 10.f * Settings->ChampionDamageMultiplier, 0.01f);
	const float FeetAfter = Enemy->GetActorLocation().Z - Enemy->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	TestEqual(TEXT("feet stay on the ground"), FeetAfter, FeetBefore, 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaTriggerTest, "Pathfinder.Rooms.ArenaTrigger", EnemyTestFlags)
bool FArenaTriggerTest::RunTest(const FString& Parameters)
{
	// A 4 m deep, 20 m wide gate, turned 90 degrees.
	const FTransform Box(FRotator(0.f, 90.f, 0.f), FVector(1000.f, 0.f, 0.f));
	const FVector Extent(200.f, 1000.f, 600.f);
	TestTrue(TEXT("walking in"), AArenaTrigger::CrossesBox(Box, Extent, FVector(1000, -300, 0), FVector(1000, -150, 0)));
	TestTrue(TEXT("a 15 m blink over it"), AArenaTrigger::CrossesBox(Box, Extent, FVector(1000, -700, 0), FVector(1000, 800, 0)));
	TestFalse(TEXT("staying at the entrance"), AArenaTrigger::CrossesBox(Box, Extent, FVector(1000, -700, 0), FVector(1100, -500, 0)));
	TestFalse(TEXT("standing still outside"), AArenaTrigger::CrossesBox(Box, Extent, FVector(1000, -700, 0), FVector(1000, -700, 0)));
	return true;
}

#endif
