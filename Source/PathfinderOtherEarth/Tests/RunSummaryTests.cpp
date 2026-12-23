// RunSummaryTests.cpp
// The run-end screen. "Pathfinder.RunSummary.Time" is a rule test (runs in the editor).
// "PathfinderRun.EndScreen" plays it for real: fights, dies, reads the screen, continues to camp, wins a run, gives one up.
// It needs a running game, so it isn't in the editor's test list. Run it with:
//   UnrealEditor-Cmd <project> /Engine/Maps/Entry -game -RenderOffscreen -benchmark -fps=30
//     -ExecCmds="Automation RunTests PathfinderRun;Quit"
// It writes to the save file of the project it runs in.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Accessory/AccessoryManagerComponent.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Combat/HealthComponent.h"
#include "Enemies/EnemyInfoComponent.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/InventoryManagerComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "RoomFlow/RunSummarySubsystem.h"
#include "RoomFlow/RunSummaryWidget.h"
#include "Tests/AutomationCommon.h"
#include "UI/PathfinderPrimaryLayout.h"
#include "UnrealClient.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunTimeTest, "Pathfinder.RunSummary.Time", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRunTimeTest::RunTest(const FString& Parameters)
{
	auto Time = [](float Seconds) { return UPathfinderRunSummaryWidget::FormatRunTime(Seconds).ToString(); };
	TestEqual(TEXT("start"), Time(0.f), TEXT("0:00"));
	TestEqual(TEXT("rounds down"), Time(59.9f), TEXT("0:59"));
	TestEqual(TEXT("minutes"), Time(1258.f), TEXT("20:58"));
	TestEqual(TEXT("hours"), Time(3723.f), TEXT("1:02:03"));
	return true;
}

class FEndScreenCommand : public IAutomationLatentCommand
{
public:
	explicit FEndScreenCommand(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			World = Context.WorldType == EWorldType::Game && Context.World() ? Context.World() : World;
		}
		ACharacter* Player = World ? UGameplayStatics::GetPlayerCharacter(World, 0) : nullptr;
		const double Clock = FPlatformTime::Seconds() - StartTime; // real time: the screen pauses the game
		if (Clock > 200.0)
		{
			Test->AddError(FString::Printf(TEXT("took too long (step %d, map %s)"), Step, *GetNameSafe(World)));
			return true;
		}
		if (!Player || !World->HasBegunPlay() || World->GetRealTimeSeconds() < 3.0)
		{
			return false;
		}

		const UGameInstance* GI = World->GetGameInstance();
		URoomFlowSubsystem* RoomFlow = GI->GetSubsystem<URoomFlowSubsystem>();
		URunSummarySubsystem* Runs = GI->GetSubsystem<URunSummarySubsystem>();
		UPathfinderMetaSubsystem* Meta = GI->GetSubsystem<UPathfinderMetaSubsystem>();
		UHealthComponent* Health = UHealthComponent::FindHealthComponent(Player);
		const FRunSummary& Now = Runs->GetSummary();
		const double Waited = Clock - StepTime;
		const bool bCamp = World->GetMapName() == TEXT("Camp");
		auto Next = [&]() { ++Step; StepTime = Clock; return false; };

		switch (Step)
		{
		case 0: // fight in the Forest
		{
			if (!RoomFlow->IsRunActive()) { return false; }
			UAccessoryManagerComponent* Accessories = Player->FindComponentByClass<UAccessoryManagerComponent>();
			Ids = Accessories->GetAllAccessoryIDs();
			HeldBefore = Accessories->GetAccessoryCounts().Num();
			Test->TestEqual(TEXT("a new run holds no accessories"), HeldBefore, 0);
			Test->TestTrue(TEXT("accessories"), Accessories->AddAccessory(TEXT("Acc_Relic_MisersTooth")) && Accessories->AddAccessory(Ids[0]));
			Before = Now;
			Test->TestTrue(TEXT("the clock runs"), Before.Seconds > 1.f && Before.Seconds < 30.f);
			Test->TestEqual(TEXT("nothing killed yet"), Before.EnemiesKilled, 0);

			Meta->AddCurrency(TEXT("Gold"), 250);
			Meta->TrySpendCurrency(TEXT("Gold"), 100);
			Meta->AddCurrency(TEXT("Memoria"), 5);
			UInventoryManagerComponent* Inventory = UInventoryManagerComponent::FindInventoryManager(Player);
			Test->TestTrue(TEXT("materials"), Inventory->AddMaterial(TEXT("Mat_Mushrooms"), 3) && Inventory->AddMaterial(TEXT("Mat_Mushrooms"), 2));

			AActor* Victim = Spawn(World, Player, 500.f);
			Killer = Spawn(World, Player, -500.f);
			UHealthComponent* VictimHealth = UHealthComponent::FindHealthComponent(Victim);
			FirstHit = Hit(VictimHealth, Player, 10.f);
			LastHit = Hit(VictimHealth, Player, 5000.f);
			Test->TestTrue(TEXT("the enemy died"), VictimHealth->IsDead());
			Taken = Hit(Health, Killer.Get(), 5.f);
			Runs->RecordEnemyKilled(EEnemyTier::Boss);
			return Next();
		}
		case 1:
			Test->TestEqual(TEXT("one enemy"), Now.EnemiesKilled, 1);
			Test->TestEqual(TEXT("bosses apart"), Now.BossesKilled, 1);
			Test->TestEqual(TEXT("gold earned, also what was spent"), Now.GoldEarned - Before.GoldEarned >= 250, true);
			Test->TestEqual(TEXT("Memoria"), Now.MemoriaEarned - Before.MemoriaEarned, 5);
			Test->TestTrue(TEXT("damage dealt"), FMath::IsNearlyEqual(Now.DamageDealt, double(FirstHit) + LastHit, 0.5));
			Test->TestEqual(TEXT("biggest hit"), Now.BiggestHit, LastHit);
			Test->TestTrue(TEXT("damage taken"), Taken > 0.f && Now.DamageTaken >= Taken);
			UGameplayStatics::SetGamePaused(World, true);
			SecondsAtPause = Now.Seconds;
			return Next();
		case 2: // pausing stops the clock
			if (Waited < 1.0) { return false; }
			Test->TestTrue(TEXT("no time passes while paused"), Now.Seconds - SecondsAtPause < 0.1f);
			UGameplayStatics::SetGamePaused(World, false);
			return Next();
		case 3: // die (again, if Death Defiance is bought)
			if (!Health->IsDead())
			{
				Hit(Health, Killer.Get(), 1000000.f);
				return false;
			}
			SecondsAtPause = Now.Seconds;
			return Next();
		case 4: // the screen opens after the death animation
			if (bCamp) { Test->AddError(TEXT("went to camp without the screen")); return true; }
			if (!Runs->IsScreenOpen()) { return false; }
			Test->AddInfo(FString::Printf(TEXT("RETURNED: screen %.1f s after dying"), Waited));
			CheckOpen(World, RoomFlow);
			Test->TestTrue(TEXT("defeated"), Now.Result == ERunResult::Died);
			Test->AddInfo(TEXT("KILLED BY ") + Now.KillerName.ToString());
			Test->TestFalse(TEXT("knows the killer"), Now.KillerName.IsEmpty());
			Test->TestEqual(TEXT("the clock stopped at death"), Now.Seconds, SecondsAtPause);
			Test->TestEqual(TEXT("both accessories"), Now.Accessories.Num(), 2);
			Test->TestTrue(TEXT("mushrooms"), Now.Materials.ContainsByPredicate([](const FRunSummaryItem& Item) { return Item.Count >= 5; }));
			Test->TestTrue(TEXT("stage"), Now.StageNumber == 1 && !Now.StageName.IsEmpty());
			Test->TestFalse(TEXT("class"), Now.ClassName.IsEmpty());
			PressEnter(World);
			Test->TestTrue(TEXT("Continue waits a moment"), Runs->IsScreenOpen());
			return Next();
		case 5:
			if (Waited < 1.6) { return false; }
			Shot(TEXT("Defeated"));
			return Next();
		case 6:
			if (Waited < 0.6) { return false; }
			Test->TestTrue(TEXT("still open"), Runs->IsScreenOpen());
			PressEnter(World);
			return Next();
		case 7: // camp
			if (!bCamp) { return false; }
			Test->TestFalse(TEXT("screen is gone"), Runs->IsScreenOpen());
			Test->TestFalse(TEXT("camp isn't paused"), UGameplayStatics::IsGamePaused(World));
			Test->TestTrue(TEXT("saved as a death"), Meta->GetRunHistory().LastResult == ERunResult::Died);
			UGameplayStatics::OpenLevel(World, RoomMap);
			return Next();
		case 8: // win a run
		{
			if (bCamp || !RoomFlow->IsRunActive()) { return false; }
			Test->TestTrue(TEXT("a new run starts at 0"), Now.EnemiesKilled == 0 && Now.BossesKilled == 0 && Now.GoldEarned == 0 && Now.DamageDealt == 0.0);
			FPortalOption Exit;
			Exit.bEndsRun = true;
			Test->TestTrue(TEXT("last portal"), RoomFlow->TravelToPortal(Exit));
			CheckOpen(World, RoomFlow);
			Test->TestTrue(TEXT("victory, no killer"), Now.Result == ERunResult::Won && Now.KillerName.IsEmpty());
			Test->TestEqual(TEXT("no accessories left from the last run"), Now.Accessories.Num(), 0);
			Test->TestEqual(TEXT("no materials left from the last run"), Now.Materials.Num(), 0);
			return Next();
		}
		case 9:
			if (Waited < 1.6) { return false; }
			Shot(TEXT("Victory"));
			return Next();
		case 10:
			if (Waited < 0.6) { return false; }
			FindScreen(World)->Continue();
			return Next();
		case 11:
			if (!bCamp) { return false; }
			Test->TestTrue(TEXT("saved as a win"), Meta->GetRunHistory().LastResult == ERunResult::Won);
			UGameplayStatics::OpenLevel(World, RoomMap);
			return Next();
		case 12: // give up a run
			if (bCamp || !RoomFlow->IsRunActive()) { return false; }
			Health->Kill(nullptr);
			return Next();
		case 13:
			if (Runs->IsScreenOpen()) { Test->AddError(TEXT("giving up must not show the screen")); return true; }
			if (!bCamp) { return false; }
			Test->TestTrue(TEXT("saved as given up"), Meta->GetRunHistory().LastResult == ERunResult::Abandoned);
			HudBefore = CountHud(World);
			GEngine->Exec(World, TEXT("Run.ShowSummary"));
			Test->TestTrue(TEXT("sample opens"), Runs->IsScreenOpen() && CountHud(World) == 0);
			return Next();
		case 14:
			if (Waited < 1.6) { return false; }
			Shot(TEXT("Sample"));
			return Next();
		case 15:
			if (Waited < 0.6) { return false; }
			FindScreen(World)->Continue();
			return Next();
		default:
			if (Waited < 1.0) { return false; }
			Test->TestTrue(TEXT("sample closes and the HUD is back"), !Runs->IsScreenOpen() && CountHud(World) == HudBefore && !UGameplayStatics::IsGamePaused(World) && bCamp);
			Test->AddInfo(TEXT("RETURNED: all steps done"));
			return true;
		}
	}

private:
	void CheckOpen(UWorld* World, const URoomFlowSubsystem* RoomFlow)
	{
		Test->TestNotNull(TEXT("the screen exists"), FindScreen(World));
		Test->TestFalse(TEXT("the run is over"), RoomFlow->IsRunActive());
		Test->TestEqual(TEXT("HUD is hidden"), CountHud(World), 0);
	}
	static AActor* Spawn(UWorld* World, const AActor* Player, float Distance)
	{
		UClass* EnemyClass = LoadClass<AEnemyCharacterBase>(nullptr, TEXT("/Game/Characters/Enemies/Forest/BP_Enemy_Melee.BP_Enemy_Melee_C"));
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<AActor>(EnemyClass, Player->GetActorLocation() + FVector(Distance, 0.f, 50.f), FRotator::ZeroRotator, Params);
	}
	static float Hit(UHealthComponent* Target, AActor* From, float Amount)
	{
		FDamageInfo Info;
		Info.Amount = Amount;
		Info.Instigator = From;
		float Final = 0.f;
		Target->TakeDamage(Info, Final);
		return Final;
	}
	static UPathfinderRunSummaryWidget* FindScreen(UWorld* World)
	{
		TArray<UUserWidget*> Found;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, UPathfinderRunSummaryWidget::StaticClass(), false);
		return Found.Num() ? Cast<UPathfinderRunSummaryWidget>(Found[0]) : nullptr;
	}
	static int32 CountHud(UWorld* World)
	{
		TArray<UUserWidget*> Found;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, UUserWidget::StaticClass(), true);
		return Found.FilterByPredicate([](const UUserWidget* Widget) { return Widget->IsVisible() && !Widget->IsA<UPathfinderPrimaryLayout>(); }).Num();
	}
	static void PressEnter(UWorld*)
	{
		const FKeyEvent Event(EKeys::Enter, FModifierKeysState(), 0, false, 13, 13);
		FSlateApplication::Get().ProcessKeyDownEvent(Event);
		FSlateApplication::Get().ProcessKeyUpEvent(Event);
	}
	static void Shot(const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("RunEndShots") / Name + TEXT(".png"), true, false);
	}

	const FName RoomMap = TEXT("/Game/Levels/Stages/Forest_1/Forest_ClaudeTest2");
	FAutomationTestBase* Test;
	const double StartTime = FPlatformTime::Seconds();
	double StepTime = 0.0;
	int32 Step = 0, HeldBefore = 0, HudBefore = 0;
	float FirstHit = 0.f, LastHit = 0.f, Taken = 0.f, SecondsAtPause = 0.f;
	FRunSummary Before;
	TArray<FName> Ids;
	TWeakObjectPtr<AActor> Killer;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEndScreenTest, "PathfinderRun.EndScreen", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FEndScreenTest::RunTest(const FString& Parameters)
{
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game && Context.OwningGameInstance)
		{
			Context.OwningGameInstance->GetSubsystem<URoomFlowSubsystem>()->EndRun(false);
		}
	}
	AutomationOpenMap(TEXT("/Game/Levels/Stages/Forest_1/Forest_ClaudeTest2"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FEndScreenCommand(this));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
