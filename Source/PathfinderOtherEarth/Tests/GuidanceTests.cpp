// GuidanceTests.cpp
// Checks for the compass, exit symbols and hit arrow.
//   Pathfinder.Guidance.*       rules. In the editor: Tools → Test Automation → Pathfinder.
//   PathfinderGuidance.Room     plays a real Forest room. Game mode only (it writes to the save file: back it up):
//     UnrealEditor-Cmd <project> /Engine/Maps/Entry -game -RenderOffscreen -benchmark -fps=30
//       -ExecCmds="Automation RunTests PathfinderGuidance;Quit"
//     Screenshots: Saved/Guidance.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Combat/HealthComponent.h"
#include "Components/Image.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Guidance/CompassWidget.h"
#include "Guidance/ExitSymbol.h"
#include "Guidance/GuidanceSettings.h"
#include "Guidance/HitArrowWidget.h"
#include "Kismet/GameplayStatics.h"
#include "RoomFlow/RoomDirector.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "RoomFlow/RoomPortal.h"
#include "Tests/AutomationCommon.h"
#include "UObject/StrongObjectPtr.h"
#include "UnrealClient.h"

namespace
{
	constexpr EAutomationTestFlags GuidanceTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGuidanceCompassTest, "Pathfinder.Guidance.Compass", GuidanceTestFlags)
bool FGuidanceCompassTest::RunTest(const FString& Parameters)
{
	auto At = [](float View, float Target) { return FGuidanceMath::CompassPosition(View, Target, 90.f); };
	TestEqual(TEXT("ahead = middle"), At(30.f, 30.f), 0.f);
	TestEqual(TEXT("45 degrees right = half way"), At(0.f, 45.f), 0.5f);
	TestEqual(TEXT("45 degrees left = half way"), At(0.f, -45.f), -0.5f);
	TestEqual(TEXT("across the 180 degree seam"), At(170.f, -145.f), 0.5f);
	TestEqual(TEXT("behind, a bit to the right = right end"), At(0.f, 170.f), 1.f);
	TestEqual(TEXT("behind, a bit to the left = left end"), At(0.f, -170.f), -1.f);

	const FGuidanceRow Row;
	TestEqual(TEXT("close = big"), FGuidanceMath::DistanceScale(0.f, Row), Row.NearScale);
	TestEqual(TEXT("far = normal"), FGuidanceMath::DistanceScale(100000.f, Row), 1.f);
	const float Between = FGuidanceMath::DistanceScale((Row.NearDistance + Row.FarDistance) * 0.5f, Row);
	TestTrue(TEXT("in between"), Between > 1.f && Between < Row.NearScale);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGuidanceArrowTest, "Pathfinder.Guidance.HitArrow", GuidanceTestFlags)
bool FGuidanceArrowTest::RunTest(const FString& Parameters)
{
	const FVector2D Screen(1920.0, 1080.0);
	auto At = [&](float Angle) { return FGuidanceMath::EdgePoint(Angle, Screen, 80.f); };
	TestTrue(TEXT("ahead = top"), At(0.f).Equals(FVector2D(960.0, 80.0), 0.1));
	TestTrue(TEXT("right"), At(90.f).Equals(FVector2D(1840.0, 540.0), 0.1));
	TestTrue(TEXT("behind = bottom"), At(180.f).Equals(FVector2D(960.0, 1000.0), 0.1));
	TestTrue(TEXT("left"), At(-90.f).Equals(FVector2D(80.0, 540.0), 0.1));
	for (float Angle = -180.f; Angle <= 180.f; Angle += 7.f)
	{
		const FVector2D Point = At(Angle);
		const bool bOnEdge = FMath::IsNearlyEqual(FMath::Abs(Point.X - 960.0), 880.0, 0.1) || FMath::IsNearlyEqual(FMath::Abs(Point.Y - 540.0), 460.0, 0.1);
		const bool bInside = Point.X >= 79.9 && Point.X <= 1840.1 && Point.Y >= 79.9 && Point.Y <= 1000.1;
		TestTrue(FString::Printf(TEXT("%.0f degrees is on the edge"), Angle), bOnEdge && bInside);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGuidancePassageTest, "Pathfinder.Guidance.Passage", GuidanceTestFlags)
bool FGuidancePassageTest::RunTest(const FString& Parameters)
{
	// Exit B of Forest_ClaudeTest2, in cm: doorway on the left side, passage bends forward to the portal.
	const FVector Doorway(400.0, -3000.0, 740.0), Portal(3100.0, -4300.0, 0.0), Outward(0.0, -1.0, 0.0);
	auto Inside = [&](double X, double Y) { return FGuidanceMath::IsInPassage(FVector(X, Y, 90.0), Doorway, Outward, Portal); };
	TestFalse(TEXT("arena center"), Inside(0.0, 0.0));
	TestFalse(TEXT("arena edge, close to the portal behind the cliff"), Inside(2600.0, -1400.0));
	TestFalse(TEXT("just before the doorway"), Inside(400.0, -2900.0));
	TestTrue(TEXT("just through the doorway"), Inside(400.0, -3100.0));
	TestTrue(TEXT("near the portal"), Inside(2900.0, -4300.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGuidanceSymbolTest, "Pathfinder.Guidance.Symbols", GuidanceTestFlags)
bool FGuidanceSymbolTest::RunTest(const FString& Parameters)
{
	FPortalOption Option;
	TestTrue(TEXT("combat"), AExitSymbol::GetSymbolFor(Option) == EGuideSymbol::Combat);
	Option.RoomType = ERoomType::Shop;
	TestTrue(TEXT("shop"), AExitSymbol::GetSymbolFor(Option) == EGuideSymbol::Shop);
	Option.RoomType = ERoomType::Elite;
	TestTrue(TEXT("elite"), AExitSymbol::GetSymbolFor(Option) == EGuideSymbol::Elite);
	Option.RoomType = ERoomType::Boss;
	TestTrue(TEXT("boss"), AExitSymbol::GetSymbolFor(Option) == EGuideSymbol::Boss);
	Option.RoomType = ERoomType::Start;
	Option.bAdvancesStage = true;
	TestTrue(TEXT("next stage"), AExitSymbol::GetSymbolFor(Option) == EGuideSymbol::NextStage);
	Option.bAdvancesStage = false;
	Option.bEntersCave = true;
	TestTrue(TEXT("cave mouth"), AExitSymbol::GetSymbolFor(Option) == EGuideSymbol::Cave);
	Option.bEntersCave = false;
	Option.bEndsRun = true;
	TestTrue(TEXT("camp"), AExitSymbol::GetSymbolFor(Option) == EGuideSymbol::Camp);

	const UPathfinderGuidanceSettings* Settings = UPathfinderGuidanceSettings::Get();
	for (const EGuideSymbol Symbol : { EGuideSymbol::Combat, EGuideSymbol::Shop, EGuideSymbol::Elite, EGuideSymbol::Boss,
		EGuideSymbol::Encounter, EGuideSymbol::NextStage, EGuideSymbol::Camp, EGuideSymbol::Cave })
	{
		TestNotNull(FString::Printf(TEXT("picture for %s"), *UEnum::GetValueAsString(Symbol)), UPathfinderGuidanceSettings::LoadSymbol(Symbol));
	}
	TestNotNull(TEXT("chest picture"), Settings->ChestIcon.LoadSynchronous());
	TestNotNull(TEXT("arrow picture"), Settings->HitArrow.LoadSynchronous());
	const UDataTable* Table = Settings->GuidanceTable.LoadSynchronous();
	TestTrue(TEXT("DT_GuidanceCPP has Default"), Table && Table->GetRowMap().Contains(TEXT("Default")));

	// A symbol set before its widget is drawn for the first time (the merchant's) must have its full size.
	UWorld* World = nullptr;
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		World = World ? World : Context.World();
	}
	UExitSymbolWidget* Widget = World ? CreateWidget<UExitSymbolWidget>(World, UExitSymbolWidget::StaticClass()) : nullptr;
	if (!TestNotNull(TEXT("symbol widget"), Widget))
	{
		return false;
	}
	Widget->SetSymbol(UPathfinderGuidanceSettings::LoadSymbol(EGuideSymbol::Shop), FText::GetEmpty(), FLinearColor::White);
	const TSharedRef<SWidget> Drawn = Widget->TakeWidget(); // kept until the end: without it the picture is gone and measures 0
	Drawn->SlatePrepass(1.f);
	const UImage* Picture = nullptr;
	Widget->WidgetTree->ForEachWidget([&Picture](UWidget* Child)
	{
		Picture = Picture ? Picture : Cast<UImage>(Child);
	});
	if (TestNotNull(TEXT("symbol picture"), Picture))
	{
		TestEqual(TEXT("size of a symbol lit at the start"), static_cast<float>(Picture->GetDesiredSize().Y), UExitSymbolWidget::IconPixels);
	}
	return true;
}

// ---------------------------------------------------------------- Real room

class FGuidanceCommand : public IAutomationLatentCommand
{
public:
	explicit FGuidanceCommand(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			World = Context.WorldType == EWorldType::Game && Context.World() ? Context.World() : World;
		}
		ACharacter* Player = World ? UGameplayStatics::GetPlayerCharacter(World, 0) : nullptr;
		if (FPlatformTime::Seconds() - StartTime > 180.0)
		{
			Test->AddError(FString::Printf(TEXT("took too long (step %d)"), Step));
			return true;
		}
		if (!Player || !World->HasBegunPlay() || (Step == 0 && World->GetTimeSeconds() < 3.0))
		{
			return false;
		}
		ARoomDirector* Director = nullptr;
		for (TActorIterator<ARoomDirector> It(World); It; ++It) { Director = *It; }
		UHealthComponent* Health = UHealthComponent::FindHealthComponent(Player);
		APlayerController* PC = Cast<APlayerController>(Player->GetController());
		if (!Director || !Health || !PC)
		{
			Test->AddError(TEXT("missing room director or player"));
			return true;
		}

		const float Clock = World->GetTimeSeconds();
		const float Waited = Clock - StepTime;
		auto Next = [&]() { ++Step; StepTime = Clock; return false; };
		auto Count = [&](ECompassMarkerKind Kind) { return Compass->GetMarkers().FilterByPredicate([Kind](const FCompassMarker& M) { return M.Kind == Kind; }).Num(); };
		// Hits the player from a place relative to the camera: 0 = ahead, 90 = right, 180 = behind.
		auto HitFrom = [&](float Degrees)
		{
			const FRotator Facing(0.f, PC->PlayerCameraManager->GetCameraRotation().Yaw + Degrees, 0.f);
			AActor* Attacker = Player; // any actor with a place in the world will do
			for (TActorIterator<ARoomPortal> It(World); It; ++It) { Attacker = *It; }
			const FVector Before = Attacker->GetActorLocation();
			Attacker->GetRootComponent()->SetMobility(EComponentMobility::Movable);
			Attacker->SetActorLocation(Player->GetActorLocation() + Facing.Vector() * 600.f);
			FDamageInfo Hit;
			Hit.Amount = 1.f;
			Hit.Instigator = Attacker;
			float Dealt = 0.f;
			Health->TakeDamage(Hit, Dealt);
			Attacker->SetActorLocation(Before);
			return Dealt > 0.f;
		};

		switch (Step)
		{
		case 0:
			Compass.Reset(CreateWidget<UPathfinderCompassWidget>(PC));
			Compass->AddToViewport(50);
			Compass->SetAnchorsInViewport(FAnchors(0.5f, 0.f));
			Compass->SetAlignmentInViewport(FVector2D(0.5, 0.0));
			Compass->SetPositionInViewport(FVector2D(0.0, 24.0));
			Compass->SetDesiredSizeInViewport(FVector2D(760.0, 48.0));
			Arrow.Reset(CreateWidget<UPathfinderHitArrowWidget>(PC));
			Arrow->AddToViewport(51);
			return Next();
		case 1: // looking around, before the fight
			if (Waited < 0.5f) { return false; }
			Test->TestTrue(TEXT("compass shows in a run"), Compass->IsCompassShown());
			Test->TestFalse(TEXT("no fight yet"), Director->IsFightActive());
			Test->TestEqual(TEXT("no enemies on it yet"), Count(ECompassMarkerKind::Enemy), 0);
			Test->TestEqual(TEXT("no exits on it yet"), Count(ECompassMarkerKind::Exit), 0);
			Test->TestFalse(TEXT("no arrow yet"), Arrow->IsArrowShown());
			Test->TestTrue(TEXT("hit from the front"), HitFrom(0.f));
			Test->TestFalse(TEXT("no arrow for a visible attacker"), Arrow->IsArrowShown());
			Test->TestTrue(TEXT("hit from the right"), HitFrom(110.f));
			Test->TestTrue(TEXT("arrow points right"), Arrow->IsArrowShown() && FMath::IsNearlyEqual(Arrow->GetArrowAngle(), 110.f, 3.f));
			Test->TestTrue(TEXT("hit from behind"), HitFrom(180.f));
			Test->TestTrue(TEXT("the newest hit takes the arrow over"), Arrow->IsArrowShown() && FMath::Abs(Arrow->GetArrowAngle()) > 175.f);
			return Next();
		case 2:
			if (Waited < 0.2f) { return false; }
			Shot(TEXT("1_arrow_behind"));
			return Next();
		case 3:
			if (Waited < 2.5f) { return false; }
			Test->TestFalse(TEXT("arrow is gone"), Arrow->IsArrowShown());
			Health->SetInvincible(true);
			HitFrom(180.f);
			Test->TestFalse(TEXT("no arrow for a dodged hit"), Arrow->IsArrowShown());
			Director->NotifyArenaEntered();
			return Next();
		case 4: // the fight
			if (Director->GetAliveEnemyCount() < 4) { return false; }
			++Step;
			StepTime = Clock;
			return false;
		case 5:
			if (Waited < 0.1f) { return false; }
			Test->TestTrue(TEXT("fight is on"), Director->IsFightActive());
			Test->TestTrue(TEXT("a dot for every enemy"), FMath::Abs(Count(ECompassMarkerKind::Enemy) - Director->GetAliveEnemyCount()) <= 1); // one may spawn between frames
			Test->TestEqual(TEXT("no exits during the fight"), Count(ECompassMarkerKind::Exit), 0);
			Shot(TEXT("2_fight"));
			return Next();
		case 6: // all waves
			if (Waited < 0.3f) { return false; }
			StepTime = Clock;
			for (AActor* Enemy : Director->GetAliveEnemies()) { UHealthComponent::FindHealthComponent(Enemy)->Kill(Player); }
			return Director->IsRoomCleared() ? Next() : false;
		case 7:
		{
			if (Waited < 0.5f) { return false; }
			const int32 Offered = World->GetGameInstance()->GetSubsystem<URoomFlowSubsystem>()->GetPortalOptions().Num();
			TArray<AExitSymbol*> Open;
			for (TActorIterator<AExitSymbol> It(World); It; ++It) { if (It->IsOpenExit()) { Open.Add(*It); } }
			Test->TestTrue(TEXT("exits are offered"), Offered > 0);
			Test->TestEqual(TEXT("a symbol for every offered exit"), Open.Num(), Offered);
			Test->TestEqual(TEXT("and on the compass"), Count(ECompassMarkerKind::Exit), Offered);
			Test->TestEqual(TEXT("no enemies left on it"), Count(ECompassMarkerKind::Enemy), 0);
			if (Open.IsEmpty()) { return true; }
			for (const AExitSymbol* Symbol : Open)
			{
				Test->TestNotNull(TEXT("symbol has a picture"), Symbol->GetIcon());
				Test->TestTrue(TEXT("points at the doorway from the arena"), Symbol->GetGuideLocation(FVector::ZeroVector).Equals(Symbol->GetActorLocation()));
			}
			PC->SetControlRotation((Open[0]->GetActorLocation() - Player->GetActorLocation()).Rotation());
			return Next();
		}
		case 8:
			if (Waited < 0.7f) { return false; }
			Shot(TEXT("3_cleared"));
			return Next();
		case 9: // walk up to the first exit
			if (Waited < 0.3f) { return false; }
			for (TActorIterator<AExitSymbol> It(World); It; ++It)
			{
				if (It->IsOpenExit())
				{
					const FVector Away = -It->GetActorForwardVector() * 900.f;
					Player->SetActorLocation(FVector(It->GetActorLocation().X, It->GetActorLocation().Y, Player->GetActorLocation().Z) + Away, false, nullptr, ETeleportType::TeleportPhysics);
					PC->SetControlRotation((It->GetActorLocation() - Player->GetActorLocation()).Rotation());
					break;
				}
			}
			return Next();
		case 10:
			if (Waited < 0.7f) { return false; }
			Shot(TEXT("4_exit_name"));
			return Next();
		case 11:
			if (Waited < 0.3f) { return false; }
			Test->AddInfo(TEXT("GUIDANCE: all steps done"));
			return true;
		default:
			return true;
		}
	}

private:
	static void Shot(const FString& Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Guidance") / Name + TEXT(".png"), true, false);
	}

	FAutomationTestBase* Test;
	int32 Step = 0;
	const double StartTime = FPlatformTime::Seconds();
	float StepTime = 0.f;
	TStrongObjectPtr<UPathfinderCompassWidget> Compass;
	TStrongObjectPtr<UPathfinderHitArrowWidget> Arrow;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGuidanceGameTest, "PathfinderGuidance.Room", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FGuidanceGameTest::RunTest(const FString& Parameters)
{
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game && Context.OwningGameInstance)
		{
			Context.OwningGameInstance->GetSubsystem<URoomFlowSubsystem>()->EndRun(false);
		}
	}
	AutomationOpenMap(TEXT("/Game/Levels/Stages/Forest_1/Forest_ClaudeTest2"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FGuidanceCommand(this));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
