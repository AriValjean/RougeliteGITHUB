// RunStateTests.cpp
// What the player keeps from room to room, and what a new run throws away.
//   Pathfinder.RunState.Rules    the rules, in a small temporary world (Tools -> Test Automation -> Pathfinder)
//   PathfinderRun.RunState       plays it for real: hurt in camp, starts a run, changes rooms, gives up. It needs a running game,
//                                so it isn't in the editor's test list. Run it with:
//     UnrealEditor-Cmd <project> /Engine/Maps/Entry -game -RenderOffscreen -benchmark -fps=30
//       -ExecCmds="Automation RunTests PathfinderRun.RunState;Quit"
//   PathfinderRun.RunState writes to the save file of the project it runs in.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Accessory/AccessoryManagerComponent.h"
#include "Combat/HealthComponent.h"
#include "Core/PathfinderRunSubsystem.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "Stats/StatsManagerComponent.h"
#include "Tests/AutomationCommon.h"

namespace
{
	/** A temporary game world whose players have 1000 health and can hold the accessory "Ring" (+100 Max Health, +50 per extra copy). */
	struct FRunStateTestWorld
	{
		UWorld* World = nullptr;
		UDataTable* StatsTable = nullptr;
		UDataTable* Accessories = nullptr;

		FRunStateTestWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("PathfinderRunStateWorld"));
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

			Accessories = NewObject<UDataTable>();
			Accessories->AddToRoot();
			Accessories->RowStruct = FAccessoryData::StaticStruct();
			FAccessoryData Ring;
			FStatModifier MaxHealth;
			MaxHealth.StatType = ECharacterStatType::MaxHealth;
			MaxHealth.Mode = EModifierMode::Flat;
			MaxHealth.BaseValue = 100.f;
			MaxHealth.PerStackValue = 50.f;
			Ring.StatModifiers.Add(MaxHealth);
			Accessories->AddRow(TEXT("Ring"), Ring);
		}

		~FRunStateTestWorld()
		{
			StatsTable->RemoveFromRoot();
			Accessories->RemoveFromRoot();
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		/** A brand-new character, like the one every room starts with. */
		ACharacter* NewPlayer() const
		{
			ACharacter* Player = World->SpawnActorDeferred<ACharacter>(ACharacter::StaticClass(), FTransform::Identity, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			UStatsManagerComponent* Stats = NewObject<UStatsManagerComponent>(Player);
			Stats->ClassStatsRow.DataTable = StatsTable;
			Stats->ClassStatsRow.RowName = TEXT("Test");
			Player->AddInstanceComponent(Stats);
			Player->AddInstanceComponent(NewObject<UHealthComponent>(Player));
			UAccessoryManagerComponent* Manager = NewObject<UAccessoryManagerComponent>(Player);
			const FObjectProperty* Table = FindFProperty<FObjectProperty>(UAccessoryManagerComponent::StaticClass(), TEXT("AccessoryTable"));
			Table->SetObjectPropertyValue_InContainer(Manager, Accessories);
			Player->AddInstanceComponent(Manager);
			Player->FinishSpawning(FTransform::Identity);
			Player->RegisterAllComponents();
			Stats->InitializeStats();
			return Player;
		}
	};

	UHealthComponent* RunStateHealth(const AActor* Player) { return UHealthComponent::FindHealthComponent(Player); }
	UAccessoryManagerComponent* RunStateAccessories(const AActor* Player) { return Player->FindComponentByClass<UAccessoryManagerComponent>(); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunStateRulesTest, "Pathfinder.RunState.Rules", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRunStateRulesTest::RunTest(const FString& Parameters)
{
	FRunStateTestWorld Test;
	UPathfinderRunSubsystem* Run = NewObject<UPathfinderRunSubsystem>(NewObject<UGameInstance>(GEngine));

	// Nothing saved: a new player is left alone.
	ACharacter* First = Test.NewPlayer();
	Run->RestorePlayer(First);
	TestEqual(TEXT("nothing saved: full health"), RunStateHealth(First)->GetCurrentHealth(), 1000.f);

	// Room to room: accessories and health arrive, Max Health first.
	RunStateAccessories(First)->AddAccessory(TEXT("Ring"));
	RunStateAccessories(First)->AddAccessory(TEXT("Ring"));
	RunStateHealth(First)->RestoreCurrentHealth(1100.f);
	Run->SavePlayer(First);
	ACharacter* Second = Test.NewPlayer();
	Run->RestorePlayer(Second);
	TestEqual(TEXT("next room: both copies"), RunStateAccessories(Second)->GetStackCount(TEXT("Ring")), 2);
	TestEqual(TEXT("next room: max health"), RunStateHealth(Second)->GetMaxHealth(), 1150.f);
	TestEqual(TEXT("next room: health"), RunStateHealth(Second)->GetCurrentHealth(), 1100.f);

	Run->RestorePlayer(Second);
	TestEqual(TEXT("restoring twice doesn't double accessories"), RunStateAccessories(Second)->GetStackCount(TEXT("Ring")), 2);
	TestEqual(TEXT("restoring twice doesn't raise max health"), RunStateHealth(Second)->GetMaxHealth(), 1150.f);

	// A dead or missing player never overwrites what was saved.
	RunStateHealth(First)->Kill(nullptr);
	Run->SavePlayer(First);
	Run->SavePlayer(nullptr);
	TestEqual(TEXT("the dead aren't saved"), Run->PlayerState.CurrentHealth, 1100.f);

	// A reset throws all of it away (the bug: a run started with the 21 health the player had in camp).
	RunStateHealth(Second)->RestoreCurrentHealth(21.f);
	Run->SavePlayer(Second);
	Run->Subclass = ESubclass::Assassin;
	Run->bSubclassChoiceMade = true;
	Run->SubclassWeaponRow = TEXT("Any");
	Run->ResetRun();
	ACharacter* Third = Test.NewPlayer();
	Run->RestorePlayer(Third);
	TestEqual(TEXT("new run: full health"), RunStateHealth(Third)->GetCurrentHealth(), 1000.f);
	TestFalse(TEXT("new run: no accessories"), RunStateAccessories(Third)->HasAccessory(TEXT("Ring")));
	TestTrue(TEXT("new run: no subclass"), Run->Subclass == ESubclass::None && !Run->bSubclassChoiceMade && Run->SubclassWeaponRow.IsNone());
	return true;
}

class FRunStateCommand : public IAutomationLatentCommand
{
public:
	explicit FRunStateCommand(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		if (FPlatformTime::Seconds() - StartTime > 120.0)
		{
			Test->AddError(FString::Printf(TEXT("took too long (step %d)"), Step));
			return true;
		}

		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			World = Context.WorldType == EWorldType::Game && Context.World() ? Context.World() : World;
		}
		ACharacter* Player = World ? UGameplayStatics::GetPlayerCharacter(World, 0) : nullptr;
		UHealthComponent* Health = UHealthComponent::FindHealthComponent(Player);
		UAccessoryManagerComponent* Accessories = Player ? Player->FindComponentByClass<UAccessoryManagerComponent>() : nullptr;
		if (!Health || !Accessories || !World->HasBegunPlay() || World->GetTimeSeconds() < 0.3 || Player == LastPlayer.Get())
		{
			return false; // still loading the next level
		}
		URoomFlowSubsystem* RoomFlow = World->GetGameInstance()->GetSubsystem<URoomFlowSubsystem>();

		switch (Step++)
		{
		case 0: // camp: hurt, with an accessory
			for (const FName Id : Accessories->GetAllAccessoryIDs())
			{
				if (Accessories->AddAccessory(Id))
				{
					Accessory = Id;
					break;
				}
			}
			Test->TestFalse(TEXT("got an accessory"), Accessory.IsNone());
			Health->RestoreCurrentHealth(21.f);
			Test->TestTrue(TEXT("run starts"), RoomFlow->StartRun());
			break;
		case 1: // first room: clean
			Test->TestEqual(TEXT("first room: full health"), Health->GetCurrentHealth(), Health->GetMaxHealth());
			Test->TestEqual(TEXT("first room: no accessories"), Accessories->GetAccessoryCounts().Num(), 0);
			Accessories->AddAccessory(Accessory);
			Health->RestoreCurrentHealth(FMath::RoundToFloat(Health->GetMaxHealth() * 0.6f));
			HealthBefore = Health->GetCurrentHealth();
			MaxBefore = Health->GetMaxHealth();
			RoomFlow->NotifyRoomCleared();
			if (!Test->TestTrue(TEXT("the first room has an exit"), RoomFlow->GetPortalOptions().Num() > 0))
			{
				return true;
			}
			Test->TestTrue(TEXT("next room opens"), RoomFlow->TravelToPortal(RoomFlow->GetPortalOptions()[0]));
			break;
		case 2: // second room: everything came along
			Test->TestEqual(TEXT("second room: accessory"), Accessories->GetStackCount(Accessory), 1);
			Test->TestEqual(TEXT("second room: max health"), Health->GetMaxHealth(), MaxBefore, 0.5f);
			Test->TestEqual(TEXT("second room: health"), Health->GetCurrentHealth(), HealthBefore, 0.5f);
			RoomFlow->EndRun(true);
			break;
		default: // camp again: clean
			Test->TestFalse(TEXT("no run in camp"), RoomFlow->IsRunActive());
			Test->TestEqual(TEXT("camp: full health"), Health->GetCurrentHealth(), Health->GetMaxHealth());
			Test->TestEqual(TEXT("camp: no accessories"), Accessories->GetAccessoryCounts().Num(), 0);
			return true;
		}
		LastPlayer = Player;
		return false;
	}

private:
	FAutomationTestBase* Test;
	const double StartTime = FPlatformTime::Seconds();
	int32 Step = 0;
	FName Accessory;
	float HealthBefore = 0.f, MaxBefore = 0.f;
	TWeakObjectPtr<ACharacter> LastPlayer;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunStateGameTest, "PathfinderRun.RunState", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FRunStateGameTest::RunTest(const FString& Parameters)
{
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game && Context.OwningGameInstance)
		{
			Context.OwningGameInstance->GetSubsystem<URoomFlowSubsystem>()->EndRun(false);
		}
	}
	AutomationOpenMap(TEXT("/Game/Levels/Camp/Camp"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FRunStateCommand(this));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
