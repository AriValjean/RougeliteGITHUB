// DashAssistTests.cpp
// Automated checks for the dash auto-target (Rogue, Daredevil, Assassin). In the editor: Tools -> Test Automation -> Pathfinder.
//   Pathfinder.DashAssist.Rules   which enemy counts and how far the dash goes, only the numbers
//   Pathfinder.DashAssist.Dash    real dashes at real characters, in a small temporary world
//   Pathfinder.DashAssist.Table   the real DT_SkillsCPP: on for Rogue and Warrior families

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/HealthComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Skills/Skill_Dash.h"
#include "Skills/SkillComponent.h"
#include "Stats/StatsManagerComponent.h"

namespace
{
	constexpr EAutomationTestFlags DashAssistTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FSkillDefinition MakeDashAssistRules()
	{
		FSkillDefinition Rules;
		Rules.DashAssistRange = 900.f;
		Rules.DashAssistAngle = 12.f;
		Rules.DashAssistStopGap = 40.f;
		Rules.DashAssistMinDistance = 250.f;
		return Rules;
	}

	/** A point this far away, this many degrees to the right of straight ahead (+X). */
	FVector DashAssistPoint(float Distance, float Degrees)
	{
		return FRotator(0.f, Degrees, 0.f).Vector() * Distance;
	}

	/** A temporary game world with a player at 0, 0, 0 who looks along +X and dashes 600 cm in 0.2 s. */
	struct FDashAssistWorld
	{
		UWorld* World = nullptr;
		UDataTable* StatsTable = nullptr;
		ACharacter* Player = nullptr;

		FDashAssistWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("PathfinderDashAssistWorld"));
			FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
			Context.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
			World->SetBegunPlay(true); // normally done by the game mode, which this world doesn't have

			StatsTable = NewObject<UDataTable>();
			StatsTable->AddToRoot();
			StatsTable->RowStruct = FCharacterStatsRow::StaticStruct();
			FCharacterStatsRow Stats;
			Stats.BaseMaxHealth = 1000.f;
			StatsTable->AddRow(TEXT("Test"), Stats);

			Player = Spawn(FVector::ZeroVector, true);
		}

		~FDashAssistWorld()
		{
			StatsTable->RemoveFromRoot();
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		ACharacter* Spawn(const FVector& Location, bool bPlayer = false)
		{
			const FTransform Transform(Location);
			ACharacter* Character = World->SpawnActorDeferred<ACharacter>(ACharacter::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
			Movement->GravityScale = 0.f;
			Movement->bRunPhysicsWithNoController = true;
			Movement->DefaultLandMovementMode = MOVE_Flying; // there is no floor here
			UStatsManagerComponent* Stats = NewObject<UStatsManagerComponent>(Character);
			Stats->ClassStatsRow.DataTable = StatsTable;
			Stats->ClassStatsRow.RowName = TEXT("Test");
			Character->AddInstanceComponent(Stats);
			Character->AddInstanceComponent(NewObject<UHealthComponent>(Character));
			if (bPlayer)
			{
				Character->AddInstanceComponent(NewObject<USkillComponent>(Character));
			}
			Character->FinishSpawning(Transform);
			Character->RegisterAllComponents();
			Stats->InitializeStats();
			Movement->SetMovementMode(MOVE_Flying);
			return Character;
		}

		void SpawnWall(const FVector& Location, const FVector& HalfSize)
		{
			AActor* Wall = World->SpawnActor<AActor>();
			UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
			Box->SetBoxExtent(HalfSize);
			Box->SetCollisionProfileName(TEXT("BlockAll"));
			Wall->SetRootComponent(Box);
			Box->RegisterComponent();
			Wall->SetActorLocation(Location);
		}

		/** Dashes straight ahead and returns where the player ends up. */
		FVector Dash(const FSkillDefinition& Rules, bool bThroughEnemies)
		{
			USkill_Dash* Skill = NewObject<USkill_Dash>(Player->FindComponentByClass<USkillComponent>());
			const FBoolProperty* Through = FindFProperty<FBoolProperty>(USkill_Dash::StaticClass(), TEXT("bPassThroughEnemies"));
			Through->SetPropertyValue_InContainer(Skill, bThroughEnemies);
			Skill->InitSkill(Player->FindComponentByClass<USkillComponent>(), TEXT("Dash_Test"), ESkillSlot::Dash, Rules);
			Skill->AddToRoot();
			Skill->MarkActive();
			Skill->ActivateSkill();
			// A few frames more than the dash: its timer can end just before the last bit of movement.
			for (int32 Frame = 0; Frame < 16; ++Frame)
			{
				World->Tick(LEVELTICK_All, 1.f / 60.f);
				++GFrameCounter;
			}
			Skill->RemoveFromRoot();
			return Player->GetActorLocation();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDashAssistRulesTest, "Pathfinder.DashAssist.Rules", DashAssistTestFlags)
bool FDashAssistRulesTest::RunTest(const FString& Parameters)
{
	const FSkillDefinition Rules = MakeDashAssistRules();
	const FVector Ahead = FVector::ForwardVector;
	const auto Score = [&Rules, &Ahead](float Distance, float Degrees)
	{
		return USkill_Dash::ScoreAssistTarget(Rules, Ahead, DashAssistPoint(Distance, Degrees), Distance);
	};

	TestTrue(TEXT("straight ahead counts"), Score(500.f, 0.f) >= 0.f);
	TestTrue(TEXT("10 degrees to the right counts"), Score(500.f, 10.f) >= 0.f);
	TestTrue(TEXT("10 degrees to the left counts"), Score(500.f, -10.f) >= 0.f);
	TestTrue(TEXT("14 degrees doesn't"), Score(500.f, 14.f) < 0.f);
	TestTrue(TEXT("behind the player doesn't"), Score(500.f, 180.f) < 0.f);
	TestTrue(TEXT("too far away doesn't"), Score(901.f, 0.f) < 0.f);
	TestTrue(TEXT("right next to the player doesn't"), Score(249.f, 0.f) < 0.f);
	TestTrue(TEXT("closer wins"), Score(400.f, 5.f) < Score(800.f, 5.f));
	TestTrue(TEXT("more centered wins"), Score(500.f, 2.f) < Score(500.f, 10.f));
	TestTrue(TEXT("backward input escapes"), USkill_Dash::IsDashEscapeInput(-Ahead, Ahead));
	TestTrue(TEXT("side input escapes"), USkill_Dash::IsDashEscapeInput(FVector::RightVector, Ahead));
	TestFalse(TEXT("forward input may assist"), USkill_Dash::IsDashEscapeInput(Ahead, Ahead));
	TestFalse(TEXT("neutral input may assist"), USkill_Dash::IsDashEscapeInput(FVector::ZeroVector, Ahead));

	FSkillDefinition Off; // a new row
	TestTrue(TEXT("off unless the row has a range"), USkill_Dash::ScoreAssistTarget(Off, Ahead, DashAssistPoint(500.f, 0.f), 500.f) < 0.f);

	TestEqual(TEXT("stops in front of the enemy"), USkill_Dash::GetAssistedDistance(Rules, 600.f, 400.f), 360.f);
	TestEqual(TEXT("never farther than the dash"), USkill_Dash::GetAssistedDistance(Rules, 600.f, 850.f), 600.f);
	TestEqual(TEXT("never backwards"), USkill_Dash::GetAssistedDistance(Rules, 600.f, 10.f), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDashAssistDashTest, "Pathfinder.DashAssist.Dash", DashAssistTestFlags)
bool FDashAssistDashTest::RunTest(const FString& Parameters)
{
	const FSkillDefinition Rules = MakeDashAssistRules();
	const FVector EnemySpot = DashAssistPoint(500.f, 10.f);
	{
		FDashAssistWorld Test;
		const FVector End = Test.Dash(Rules, false);
		TestEqual(TEXT("nobody there: straight ahead"), End.Y, 0.0, 5.0);
		TestTrue(TEXT("nobody there: full length"), End.X > 560.f);
	}
	{
		FDashAssistWorld Test;
		const ACharacter* Enemy = Test.Spawn(EnemySpot);
		const FVector End = Test.Dash(Rules, false);
		const float Gap = FVector::Dist2D(End, EnemySpot) - Enemy->GetSimpleCollisionRadius() - Test.Player->GetSimpleCollisionRadius();
		TestEqual(TEXT("bends toward the enemy"), End.Rotation().Yaw, 10.0, 2.0);
		TestEqual(TEXT("stops in front of the enemy"), Gap, 40.f, 25.f);
	}
	{
		FDashAssistWorld Test;
		Test.Spawn(EnemySpot);
		const FVector End = Test.Dash(Rules, true);
		TestEqual(TEXT("through enemies: bends too"), End.Rotation().Yaw, 10.0, 2.0);
		TestTrue(TEXT("through enemies: full length"), End.Size2D() > 560.f);
	}
	{
		FDashAssistWorld Test;
		Test.Spawn(EnemySpot);
		TestEqual(TEXT("switched off: straight ahead"), Test.Dash(FSkillDefinition(), true).Y, 0.0, 5.0);
	}
	{
		FDashAssistWorld Test;
		UHealthComponent::FindHealthComponent(Test.Spawn(EnemySpot))->Kill(Test.Player);
		TestEqual(TEXT("dead enemies don't count"), Test.Dash(Rules, true).Y, 0.0, 5.0);
	}
	{
		FDashAssistWorld Test;
		Test.Spawn(EnemySpot + FVector(0.f, 0.f, 300.f));
		TestEqual(TEXT("another height level doesn't count"), Test.Dash(Rules, true).Y, 0.0, 5.0);
	}
	{
		// The wall only covers the way to the enemy, not the way straight ahead.
		FDashAssistWorld Test;
		Test.Spawn(DashAssistPoint(700.f, 10.f));
		Test.SpawnWall(FVector(400.f, 160.f, 0.f), FVector(10.f, 80.f, 200.f));
		TestEqual(TEXT("enemies behind a wall don't count"), Test.Dash(Rules, true).Y, 0.0, 5.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDashAssistTableTest, "Pathfinder.DashAssist.Table", DashAssistTestFlags)
bool FDashAssistTableTest::RunTest(const FString& Parameters)
{
	const UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Systems/Skills_System/DT_SkillsCpp.DT_SkillsCpp"));
	if (!TestNotNull(TEXT("skill table"), Table))
	{
		return false;
	}
	const TSet<FName> WithAutoTarget = { TEXT("Dash_Rogue"), TEXT("Dash_Ranger"), TEXT("Dash_Wizard"), TEXT("Dash_Warrior"), TEXT("Dash_Daredevil"), TEXT("Dash_Assassin"), TEXT("Dash_Crossbowman"), TEXT("Dash_Deadeye"), TEXT("Dash_Battlemage"), TEXT("Dash_Monk"), TEXT("Dash_Paladin"), TEXT("Dash_Darkknight") };
	for (const FName Name : WithAutoTarget)
	{
		TestNotNull(Name.ToString() + TEXT(": exists"), Table->FindRow<FSkillDefinition>(Name, TEXT("DashAssistTests"), false));
	}
	Table->ForeachRow<FSkillDefinition>(TEXT("DashAssistTests"), [this, &WithAutoTarget](const FName& Name, const FSkillDefinition& Row)
	{
		TestEqual(Name.ToString() + TEXT(": has the dash auto-target"), Row.DashAssistRange > 0.f, WithAutoTarget.Contains(Name));
		if (Row.DashAssistRange > 0.f)
		{
			TestTrue(Name.ToString() + TEXT(": has an angle"), Row.DashAssistAngle > 0.f);
			TestTrue(Name.ToString() + TEXT(": the gap is smaller than the shortest distance"), Row.DashAssistStopGap < Row.DashAssistMinDistance);
		}
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDashEffectsTest, "Pathfinder.DashAssist.Effects", DashAssistTestFlags)
bool FDashEffectsTest::RunTest(const FString& Parameters)
{
	const UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Systems/Skills_System/DT_SkillsCpp.DT_SkillsCpp"));
	if (!TestNotNull(TEXT("skill table"), Table))
	{
		return false;
	}
	for (const FName Row : { FName("Dash_Warrior"), FName("Dash_Darkknight"), FName("Dash_Paladin"), FName("Dash_Crossbowman"), FName("Dash_Deadeye") })
	{
		const FSkillDefinition* Rules = Table->FindRow<FSkillDefinition>(Row, TEXT("DashEffects"));
		if (!Rules || !Rules->SkillClass || !Rules->SkillClass->IsChildOf(USkill_Dash::StaticClass()))
		{
			AddError(Row.ToString() + TEXT(" requires a dash class"));
			continue;
		}
		FDashAssistWorld Scene;
		auto* Skills = Scene.Player->FindComponentByClass<USkillComponent>();
		auto* Stats = Scene.Player->FindComponentByClass<UStatsManagerComponent>();
		auto* Health = Scene.Player->FindComponentByClass<UHealthComponent>();
		auto* Enemy = Scene.Spawn(FVector(260.f, 0.f, 0.f))->FindComponentByClass<UHealthComponent>();
		const float Before = Enemy->GetCurrentHealth();
		auto* Skill = NewObject<USkill_Dash>(Skills, Rules->SkillClass);
		TStrongObjectPtr<USkill_Dash> KeepAlive(Skill);
		Skill->InitSkill(Skills, Row, ESkillSlot::Dash, *Rules);
		Skill->MarkActive();
		Skill->ActivateSkill();
		auto Tick = [&Scene](int32 Frames)
		{
			for (int32 Frame = 0; Frame < Frames; ++Frame)
			{
				Scene.World->Tick(LEVELTICK_All, 1.f / 60.f);
				++GFrameCounter;
			}
		};
		Tick(18);
		TestFalse(Row.ToString() + TEXT(" ended"), Skill->IsActive());
		TestTrue(Row.ToString() + TEXT(" moved"), Scene.Player->GetActorLocation().X > 100.f);
		if (Row == TEXT("Dash_Paladin"))
		{
			TestEqual(TEXT("shared barrier"), Health->GetBarrier(), Health->GetMaxHealth() * 0.05f, 0.01f);
		}
		else if (Row == TEXT("Dash_Warrior") || Row == TEXT("Dash_Darkknight"))
		{
			TestTrue(Row.ToString() + TEXT(" damages target"), Enemy->GetCurrentHealth() < Before);
		}
		else
		{
			TestEqual(TEXT("speed dash leaves target unharmed"), Enemy->GetCurrentHealth(), Before);
			TestTrue(Row.ToString() + TEXT(" speed active"), Stats->HasSourceModifiers(Row));
			Tick(190);
			TestFalse(Row.ToString() + TEXT(" speed expired"), Stats->HasSourceModifiers(Row));
		}
		Skill->NotifyRemoved();
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
