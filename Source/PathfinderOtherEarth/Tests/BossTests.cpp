// BossTests.cpp
// Automated checks for bosses that fight in patterns. In the editor: Tools → Test Automation → Pathfinder.
//   Pathfinder.Boss.Shapes, Picker, Pressure   the rules, without a world
//   Pathfinder.Boss.Cues                       every row of DT_BossCuesCPP belongs to a real boss and move and can play
//   Pathfinder.Boss.Tables                     the real tables: every pattern works and every boss has an answer to everything
// PathfinderBoss.Fight plays the real fight and needs a running game, so it isn't in the editor's test list:
//   UnrealEditor-Cmd <project> /Game/Levels/Stages/Forest_1/Forest_Boss_Claude -game -nullrhi -benchmark -fps=30
//     -ExecCmds="Automation RunTests PathfinderBoss;Quit"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/HealthComponent.h"
#include "Combat/KnockdownComponent.h"
#include "EnemyAI/BossCinematicComponent.h"
#include "EnemyAI/BossCueComponent.h"
#include "EnemyAI/BossFightComponent.h"
#include "EnemyAI/BossPatternPicker.h"
#include "EnemyAI/BossStrike.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "RoomFlow/ArenaTrigger.h"
#include "RoomFlow/BossGate.h"
#include "RoomFlow/RoomDirector.h"
#include "Skills/SkillComponent.h"
#include "Tests/AutomationCommon.h"

namespace
{
	constexpr EAutomationTestFlags BossTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	constexpr float Body = 34.f; // the player's capsule

	const TCHAR* BossesPath = TEXT("/Game/Systems/BossSystem/DT_BossesCPP.DT_BossesCPP");
	const TCHAR* MovesPath = TEXT("/Game/Systems/BossSystem/DT_BossMovesCPP.DT_BossMovesCPP");
	const TCHAR* PatternsPath = TEXT("/Game/Systems/BossSystem/DT_BossPatternsCPP.DT_BossPatternsCPP");
	const TCHAR* CuesPath = TEXT("/Game/Systems/BossSystem/DT_BossCuesCPP.DT_BossCuesCPP");
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossShapesTest, "Pathfinder.Boss.Shapes", BossTestFlags)
bool FBossShapesTest::RunTest(const FString& Parameters)
{
	const FVector Origin = FVector::ZeroVector;
	const FVector Forward = FVector::ForwardVector;
	auto Inside = [&](const FBossMoveRow& Move, double X, double Y, float From = 0.f, float To = 0.f)
	{
		return ABossStrike::IsInsideShape(Move, Origin, Forward, FVector(X, Y, 90.0), Body, From, To);
	};

	FBossMoveRow Circle;
	Circle.Shape = EBossStrikeShape::Circle;
	Circle.Reach = 600.f;
	TestTrue(TEXT("circle: inside"), Inside(Circle, 500, 0));
	TestTrue(TEXT("circle: behind counts too"), Inside(Circle, -500, 0));
	TestFalse(TEXT("circle: outside"), Inside(Circle, 640, 0));

	FBossMoveRow Line;
	Line.Shape = EBossStrikeShape::Line;
	Line.Reach = 1000.f;
	Line.Width = 300.f;
	TestTrue(TEXT("line: in front"), Inside(Line, 900, 0));
	TestTrue(TEXT("line: near its edge"), Inside(Line, 500, 140));
	TestFalse(TEXT("line: stepped aside"), Inside(Line, 500, 200));
	TestFalse(TEXT("line: too far"), Inside(Line, 1100, 0));
	TestFalse(TEXT("line: behind the boss"), Inside(Line, -200, 0));

	FBossMoveRow Arc;
	Arc.Shape = EBossStrikeShape::Arc;
	Arc.Reach = 500.f;
	Arc.ArcAngle = 180.f;
	TestTrue(TEXT("swing: in front"), Inside(Arc, 400, 100));
	TestFalse(TEXT("swing: behind the boss"), Inside(Arc, -300, 0));
	TestFalse(TEXT("swing: too far"), Inside(Arc, 600, 0));

	FBossMoveRow Ring;
	Ring.Shape = EBossStrikeShape::Ring;
	Ring.Reach = 1200.f;
	Ring.Width = 100.f;
	TestFalse(TEXT("ring: not there yet"), Inside(Ring, 800, 0, 300.f, 340.f));
	TestTrue(TEXT("ring: passing"), Inside(Ring, 320, 0, 300.f, 340.f));
	TestFalse(TEXT("ring: already past"), Inside(Ring, 100, 0, 300.f, 340.f));
	TestTrue(TEXT("ring: a slow frame doesn't skip anyone"), Inside(Ring, 600, 0, 300.f, 900.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossPickerTest, "Pathfinder.Boss.Picker", BossTestFlags)
bool FBossPickerTest::RunTest(const FString& Parameters)
{
	const FBossRow Boss;
	TArray<FBossPatternOption> Options = {
		{ TEXT("Close1"), EBossTrigger::Close, 1 }, { TEXT("Far1"), EBossTrigger::Far, 1 }, { TEXT("Push1"), EBossTrigger::Pressure, 1 },
		{ TEXT("Close2"), EBossTrigger::Close, 2 }, { TEXT("Close2b"), EBossTrigger::Close, 2 },
	};
	FRandomStream Stream(7);
	FBossSituation Near;
	Near.Distance = 200.f;
	TestEqual(TEXT("close pattern when close"), BossPatternPicker::Pick(Options, Boss, Near, Stream), FName(TEXT("Close1")));

	FBossSituation Mashing = Near;
	Mashing.bPressureFull = true;
	TestEqual(TEXT("push when the meter is full"), BossPatternPicker::Pick(Options, Boss, Mashing, Stream), FName(TEXT("Push1")));
	Options[2].bReady = false;
	TestEqual(TEXT("push on cooldown: normal pattern"), BossPatternPicker::Pick(Options, Boss, Mashing, Stream), FName(TEXT("Close1")));

	FBossSituation Away;
	Away.Distance = 1500.f;
	TestTrue(TEXT("far, but only just: walk"), BossPatternPicker::Pick(Options, Boss, Away, Stream).IsNone());
	Away.SecondsFar = Boss.FarTime;
	TestEqual(TEXT("far for long enough"), BossPatternPicker::Pick(Options, Boss, Away, Stream), FName(TEXT("Far1")));

	FBossSituation Kiting;
	Kiting.Distance = 900.f;
	Kiting.SecondsNotClose = Boss.ChaseTime;
	TestEqual(TEXT("running circles counts as far"), BossPatternPicker::Pick(Options, Boss, Kiting, Stream), FName(TEXT("Far1")));

	FBossSituation Second = Near;
	Second.Phase = 2;
	for (int32 i = 0; i < 50; ++i)
	{
		const FName Next = BossPatternPicker::Pick(Options, Boss, Second, Stream);
		TestTrue(TEXT("only phase 2 patterns"), Next == TEXT("Close2") || Next == TEXT("Close2b"));
		TestNotEqual(TEXT("never the same twice in a row"), Next, Second.LastPattern);
		Second.LastPattern = Next;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossPressureTest, "Pathfinder.Boss.Pressure", BossTestFlags)
bool FBossPressureTest::RunTest(const FString& Parameters)
{
	const FBossRow Boss;
	auto Run = [&Boss](float Start, float Seconds, int32 Phase, float Distance, bool bHitting, bool bOpening)
	{
		float Pressure = Start;
		for (float Time = 0.f; Time < Seconds; Time += 0.05f)
		{
			Pressure = BossPatternPicker::UpdatePressure(Pressure, 0.05f, Boss, Phase, Distance, bHitting, bOpening);
		}
		return Pressure;
	};
	TestTrue(TEXT("mashing fills it in time"), Run(0.f, Boss.PressureTimePhase1 + 0.1f, 1, 100.f, true, false) >= 1.f);
	TestTrue(TEXT("not much earlier"), Run(0.f, Boss.PressureTimePhase1 - 0.5f, 1, 100.f, true, false) < 1.f);
	TestTrue(TEXT("phase 2 is faster"), Run(0.f, Boss.PressureTimePhase2 + 0.1f, 2, 100.f, true, false) >= 1.f);
	TestTrue(TEXT("standing close without hitting is slower"), Run(0.f, Boss.PressureTimePhase1, 1, 100.f, false, false) < 0.6f);
	TestEqual(TEXT("stepping away empties it"), Run(1.f, Boss.PressureTimePhase1, 1, 900.f, false, false), 0.f);
	TestEqual(TEXT("attacking in an opening is safe"), Run(0.5f, 5.f, 1, 100.f, true, true), 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossTablesTest, "Pathfinder.Boss.Tables", BossTestFlags)
bool FBossTablesTest::RunTest(const FString& Parameters)
{
	const UDataTable* Bosses = LoadObject<UDataTable>(nullptr, BossesPath);
	const UDataTable* Moves = LoadObject<UDataTable>(nullptr, MovesPath);
	const UDataTable* Patterns = LoadObject<UDataTable>(nullptr, PatternsPath);
	if (!TestNotNull(TEXT("DT_BossesCPP"), Bosses) || !TestNotNull(TEXT("DT_BossMovesCPP"), Moves) || !TestNotNull(TEXT("DT_BossPatternsCPP"), Patterns))
	{
		return false;
	}

	Moves->ForeachRow<FBossMoveRow>(TEXT("Test"), [this](const FName& Id, const FBossMoveRow& Move)
	{
		// User rule: whatever reaches far beyond the boss shows where it hits.
		TestTrue(Id.ToString() + TEXT(": far moves have a mark on the ground"), Move.bShowMark || (Move.Shape == EBossStrikeShape::Arc && Move.Reach <= 600.f));
		TestTrue(Id.ToString() + TEXT(": has a warning"), Move.Warning >= 0.4f);
		TestTrue(Id.ToString() + TEXT(": a knockdown lasts 1 to 4 seconds and shows where it hits"),
			Move.KnockdownTime == 0.f || (Move.KnockdownTime >= 1.f && Move.KnockdownTime <= 4.f && Move.bShowMark));
	});

	Bosses->ForeachRow<FBossRow>(TEXT("Test"), [&](const FName& BossId, const FBossRow& Boss)
	{
		for (int32 Phase = 1; Phase <= (Boss.Phase2Health > 0.f ? 2 : 1); ++Phase)
		{
			for (const EBossTrigger Trigger : { EBossTrigger::Close, EBossTrigger::Far, EBossTrigger::Pressure })
			{
				bool bFound = false;
				bool bPushes = false;
				Patterns->ForeachRow<FBossPatternRow>(TEXT("Test"), [&](const FName& Id, const FBossPatternRow& Pattern)
				{
					if (Pattern.Boss != BossId || Pattern.Phase != Phase || Pattern.Trigger != Trigger)
					{
						return;
					}
					bFound = true;
					TestTrue(Id.ToString() + TEXT(": ends in an opening"), Pattern.Opening > 0.f);
					for (const FName& MoveId : Pattern.Moves)
					{
						const FBossMoveRow* Move = Moves->FindRow<FBossMoveRow>(MoveId, TEXT("Test"), false);
						TestNotNull(Id.ToString() + TEXT(": move ") + MoveId.ToString(), Move);
						bPushes |= Move && Move->PushDistance > 0.f && Move->DamageMultiplier > 0.f;
					}
				});
				const FString Where = FString::Printf(TEXT("%s, phase %d, %s"), *BossId.ToString(), Phase, *UEnum::GetValueAsString(Trigger));
				TestTrue(Where + TEXT(": has a pattern"), bFound);
				if (Trigger == EBossTrigger::Pressure)
				{
					TestTrue(Where + TEXT(": pushes the player and deals damage"), bPushes);
				}
			}
		}
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossCuesTest, "Pathfinder.Boss.Cues", BossTestFlags)
bool FBossCuesTest::RunTest(const FString& Parameters)
{
	const UDataTable* Bosses = LoadObject<UDataTable>(nullptr, BossesPath);
	const UDataTable* Moves = LoadObject<UDataTable>(nullptr, MovesPath);
	const UDataTable* Cues = LoadObject<UDataTable>(nullptr, CuesPath);
	if (!TestNotNull(TEXT("DT_BossesCPP"), Bosses) || !TestNotNull(TEXT("DT_BossMovesCPP"), Moves) || !TestNotNull(TEXT("DT_BossCuesCPP"), Cues))
	{
		return false;
	}
	Cues->ForeachRow<FBossCueRow>(TEXT("Test"), [&](const FName& Id, const FBossCueRow& Cue)
	{
		TestNotNull(Id.ToString() + TEXT(": boss ") + Cue.Boss.ToString(), Bosses->FindRow<FBossRow>(Cue.Boss, TEXT("Test"), false));
		TestTrue(Id.ToString() + TEXT(": move ") + Cue.Move.ToString(), Cue.Move.IsNone() || Moves->FindRow<FBossMoveRow>(Cue.Move, TEXT("Test"), false));
		TestTrue(Id.ToString() + TEXT(": can play"), Cue.Chance > 0.f && Cue.MomentAt >= 0.f && Cue.MomentAt <= 1.f);
		TestFalse(Id.ToString() + TEXT(": no empty entry in Sounds"), Cue.Sounds.Contains(nullptr));
	});
	return true;
}

// ======================================================================
// The real fight
// ======================================================================

/** Walks in, mashes in phase 1, keeps away, goes through phase 2 and kills the boss. */
class FPlayBossCommand : public IAutomationLatentCommand
{
public:
	explicit FPlayBossCommand(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if ((Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE) && Context.World())
			{
				World = Context.World();
			}
		}
		ACharacter* Player = World ? UGameplayStatics::GetPlayerCharacter(World, 0) : nullptr;
		UHealthComponent* PlayerHealth = UHealthComponent::FindHealthComponent(Player);
		if (!PlayerHealth || !World->HasBegunPlay())
		{
			return Stop(++Frames > 900, TEXT("no player character"));
		}
		const double Now = World->GetTimeSeconds();
		if (Now < 4.0)
		{
			return false;
		}

		ARoomDirector* Director = nullptr;
		for (TActorIterator<ARoomDirector> It(World); It; ++It) { Director = *It; }
		ABossGate* Gate = nullptr;
		for (TActorIterator<ABossGate> It(World); It; ++It) { Gate = *It; }
		if (!Boss.IsValid() && Step == 0)
		{
			for (TActorIterator<AEnemyCharacterBase> It(World); It; ++It)
			{
				if (UBossFightComponent* Found = It->FindComponentByClass<UBossFightComponent>())
				{
					Boss = *It;
					Fight = Found;
					Cinematic = It->FindComponentByClass<UBossCinematicComponent>();
					Cue = It->FindComponentByClass<UBossCueComponent>();
				}
			}
		}
		if (!Director || !Gate || (Step == 0 && !Fight.IsValid()))
		{
			return Stop(true, TEXT("no room director, boss gate or boss"));
		}

		if (Step == 0)
		{
			Test->TestTrue(TEXT("waits for the player"), Fight->GetState() == EBossState::Waiting);
			Test->TestTrue(TEXT("has an intro and a final blow"), Cinematic.IsValid() && Cinematic->HasIntro() && Cinematic->HasFinalBlow());
			Test->TestTrue(TEXT("has a Boss Cue component"), Cue.IsValid());
			Test->TestNotNull(TEXT("the player has a Knockdown component"), UKnockdownComponent::FindKnockdown(Player));
			Test->TestFalse(TEXT("gate is open"), Gate->IsClosed());
			Test->TestFalse(TEXT("exit is shut"), Director->IsRoomCleared());
			UHealthComponent* BossHealth = UHealthComponent::FindHealthComponent(Boss.Get());
			Test->TestTrue(TEXT("can't be hurt while waiting"), BossHealth && BossHealth->IsInvincible());
			AArenaTrigger* Trigger = nullptr;
			for (TActorIterator<AArenaTrigger> It(World); It; ++It) { Trigger = *It; }
			if (!Trigger)
			{
				return Stop(true, TEXT("no arena trigger"));
			}
			Player->SetActorLocation(FVector(Trigger->GetActorLocation().X, Trigger->GetActorLocation().Y, 150.0), false, nullptr, ETeleportType::TeleportPhysics);
			Next(1, Now);
			return false;
		}

		if (Director->IsRoomCleared())
		{
			Test->TestFalse(TEXT("gate opens again"), Gate->IsClosed());
			Test->TestTrue(TEXT("the final blow played"), bFinalBlowSeen);
			Test->TestTrue(TEXT("the exit opens after the final blow"), !Cinematic.IsValid() || !Cinematic->IsPlaying());
			Test->TestTrue(TEXT("the night sky is gone"), !Cinematic.IsValid() || Cinematic->GetNight() <= 0.f);
			Test->TestEqual(TEXT("the game runs at normal speed again"), UGameplayStatics::GetGlobalTimeDilation(World), 1.f);
			CheckFree(Player, TEXT("after the fight"));
			Report();
			return true;
		}
		if (!Boss.IsValid() || !Fight.IsValid())
		{
			return Stop(Now - StepTime > 20.0, TEXT("the boss is gone but the room didn't clear"));
		}
		UHealthComponent* BossHealth = UHealthComponent::FindHealthComponent(Boss.Get());
		CuesPlayed = Cue.IsValid() ? Cue->GetPlayedCount() : 0;
		bFinalBlowSeen |= Cinematic.IsValid() && Cinematic->GetMoment() == EBossMoment::FinalBlow;
		WatchKnockdown(Player, PlayerHealth, Now);

		// What happened since the last frame.
		if (PlayerHealth->GetCurrentHealth() < PlayerHealth->GetMaxHealth())
		{
			++Hits;
			Damage += PlayerHealth->GetMaxHealth() - PlayerHealth->GetCurrentHealth();
			PlayerHealth->RestoreCurrentHealth(PlayerHealth->GetMaxHealth());
		}
		if (Fight->GetCurrentPattern() != LastPattern)
		{
			LastPattern = Fight->GetCurrentPattern();
			Seen.Add(LastPattern);
		}

		const FVector BossSpot = Boss->GetActorLocation();
		if (Step == 1 && Pushes < 3 && Now - StepTime > 0.4 + 1.1 * Pushes) // the boss is still waking up, so nothing else moves the player
		{
			const FVector Spot = Player->GetActorLocation();
			if (Pushes > 0)
			{
				const double Pushed = FVector::Dist2D(Spot, PushedFrom);
				Test->AddInfo(FString::Printf(TEXT("A push of %.0f moved the player %.0f."), PushAsked, Pushed));
				Test->TestTrue(TEXT("a push goes about as far as the table says"), FMath::Abs(Pushed - PushAsked) < PushAsked * 0.12f);
			}
			if (Pushes < 2) // one way, then back
			{
				PushedFrom = Spot;
				PushAsked = Pushes == 0 ? 800.f : 500.f;
				ABossStrike::Push(Player, Spot + FVector(0.0, Pushes == 0 ? -100.0 : 100.0, 0.0), PushAsked);
			}
			++Pushes;
		}
		else if (Step == 1 && Pushes >= 3 && Fight->GetState() == EBossState::Starting)
		{
			if (!bIntroChecked)
			{
				bIntroChecked = true;
				Test->TestTrue(TEXT("gate closes"), Gate->IsClosed());
				Test->TestTrue(TEXT("the intro is playing"), Cinematic.IsValid() && Cinematic->GetMoment() == EBossMoment::Intro);
				Test->TestTrue(TEXT("the player can't act during the intro"), AreActionsBlocked(Player));
			}
			return Stop(Now - StepTime > 12.0, TEXT("the intro never ends"));
		}
		else if (Step == 1 && Pushes >= 3)
		{
			Test->TestTrue(TEXT("fight started"), Fight->GetState() != EBossState::Waiting);
			Test->TestTrue(TEXT("it is night"), Cinematic.IsValid() && Cinematic->GetNight() >= 1.f);
			Next(2, Now);
		}
		else if (Step == 2 || Step == 5) // stay close and keep hitting
		{
			if (FVector::Dist2D(Player->GetActorLocation(), BossSpot) > 350.0)
			{
				const FVector Side = (Player->GetActorLocation() - BossSpot).GetSafeNormal2D();
				Player->SetActorLocation(FVector(BossSpot.X + Side.X * 250.0, BossSpot.Y + Side.Y * 250.0, 150.0), false, nullptr, ETeleportType::TeleportPhysics);
			}
			if (!bFreeChecked && Now - StepTime > 0.5 && !IsDown(Player)) // half a second after the intro and after the phase change
			{
				bFreeChecked = true;
				CheckFree(Player, Step == 2 ? TEXT("after the intro") : TEXT("after the phase change"));
			}
			if (Now - LastSwing > 0.5)
			{
				LastSwing = Now;
				HitBoss(BossHealth, Player, 1.f);
			}
			if (Now - StepTime > 20.0)
			{
				Next(Step + 1, Now);
			}
		}
		else if (Step == 3 || Step == 6) // keep far away
		{
			if (FVector::Dist2D(Player->GetActorLocation(), BossSpot) < 1500.0)
			{
				const double X = BossSpot.X > 0.0 ? -1800.0 : 1800.0;
				Player->SetActorLocation(FVector(X, 0.0, 150.0), false, nullptr, ETeleportType::TeleportPhysics);
			}
			if (Now - StepTime > 15.0)
			{
				Next(Step + 1, Now);
			}
		}
		else if (Step == 4) // into phase 2
		{
			if (!bPhaseAsked)
			{
				bPhaseAsked = true;
				BossHealth->RestoreCurrentHealth(BossHealth->GetMaxHealth() * 0.49f);
				return false;
			}
			if (Fight->GetState() == EBossState::PhaseChange)
			{
				Test->TestTrue(TEXT("can't be hurt during the phase change"), BossHealth->IsInvincible());
				bPhaseMomentSeen |= Cinematic.IsValid() && Cinematic->GetMoment() == EBossMoment::PhaseChange && AreActionsBlocked(Player);
			}
			else if (Fight->GetPhase() == 2)
			{
				Test->TestTrue(TEXT("the phase change moment played"), bPhaseMomentSeen);
				bFreeChecked = false;
				Next(5, Now);
			}
			else if (Now - StepTime > 5.0)
			{
				return Stop(true, TEXT("phase 2 never started"));
			}
		}
		else if (Step == 7)
		{
			HitBoss(BossHealth, Player, 100000000.f);
			Next(8, Now);
		}
		return false;
	}

private:
	static void HitBoss(UHealthComponent* BossHealth, AActor* Player, float Amount)
	{
		FDamageInfo Hit;
		Hit.Amount = Amount;
		Hit.Instigator = Player;
		float Final = 0.f;
		if (BossHealth)
		{
			BossHealth->TakeDamage(Hit, Final);
		}
	}

	static bool AreActionsBlocked(const ACharacter* Player)
	{
		const USkillComponent* Skills = Player->FindComponentByClass<USkillComponent>();
		return Skills && Skills->AreActionsBlocked();
	}

	static bool IsDown(const ACharacter* Player)
	{
		const UKnockdownComponent* Knockdown = UKnockdownComponent::FindKnockdown(Player);
		return Knockdown && Knockdown->IsKnockedDown();
	}

	/** The player has every control back. */
	void CheckFree(const ACharacter* Player, const TCHAR* When)
	{
		const APlayerController* Controller = Cast<APlayerController>(Player->GetController());
		Test->TestFalse(FString::Printf(TEXT("the player can act %s"), When), AreActionsBlocked(Player));
		Test->TestTrue(FString::Printf(TEXT("the player can move and look %s"), When),
			Controller && !Controller->IsMoveInputIgnored() && !Controller->IsLookInputIgnored());
	}

	void WatchKnockdown(const ACharacter* Player, const UHealthComponent* PlayerHealth, double Now)
	{
		const bool bIsDown = IsDown(Player);
		if (bIsDown && !bWasDown)
		{
			++Knockdowns;
			DownSince = Now;
			Test->TestTrue(TEXT("the player can't act while knocked down"), AreActionsBlocked(Player));
		}
		else if (bIsDown && Now - DownSince > 0.1 && PlayerHealth->GetCurrentHealth() < PlayerHealth->GetMaxHealth())
		{
			Test->AddError(TEXT("the player was hurt while knocked down"));
		}
		else if (!bIsDown && bWasDown)
		{
			Test->TestTrue(TEXT("a knockdown ends within 4 seconds"), Now - DownSince < 4.2);
			if (!Cinematic.IsValid() || !Cinematic->IsPlaying())
			{
				CheckFree(Player, TEXT("after a knockdown"));
			}
		}
		bWasDown = bIsDown;
	}

	void Next(int32 NewStep, double Now)
	{
		Step = NewStep;
		StepTime = Now;
	}

	bool Stop(bool bStop, const TCHAR* Why)
	{
		if (bStop)
		{
			Test->AddError(FString::Printf(TEXT("Step %d: %s"), Step, Why));
		}
		return bStop;
	}

	void Report()
	{
		FString Names;
		for (const FName& Name : Seen)
		{
			Names += Name.ToString() + TEXT(" ");
		}
		Test->AddInfo(FString::Printf(TEXT("Patterns used: %s. Player hit %d times, %.0f damage."), *Names, Hits, Damage));
		Test->TestTrue(TEXT("used at least 6 different patterns"), Seen.Num() >= 6);
		Test->TestTrue(TEXT("the boss hits a player who doesn't dodge"), Hits > 0);
		Test->AddInfo(FString::Printf(TEXT("%d cues played."), CuesPlayed));
		Test->TestTrue(TEXT("sounds and effects from DT_BossCuesCPP play"), CuesPlayed > 0);
		Test->AddInfo(FString::Printf(TEXT("Knocked down %d times."), Knockdowns));
		Test->TestTrue(TEXT("Star Pulse knocks a mashing player down"), Knockdowns > 0);
	}

	FAutomationTestBase* Test;
	TWeakObjectPtr<AEnemyCharacterBase> Boss;
	TWeakObjectPtr<UBossFightComponent> Fight;
	TWeakObjectPtr<UBossCinematicComponent> Cinematic;
	TWeakObjectPtr<UBossCueComponent> Cue;
	int32 CuesPlayed = 0;
	TSet<FName> Seen;
	FName LastPattern;
	int32 Step = 0;
	int32 Frames = 0;
	int32 Hits = 0;
	float Damage = 0.f;
	double StepTime = 0.0;
	double LastSwing = 0.0;
	bool bPhaseAsked = false;
	bool bIntroChecked = false;
	bool bFreeChecked = false;
	bool bPhaseMomentSeen = false;
	bool bFinalBlowSeen = false;
	bool bWasDown = false;
	int32 Knockdowns = 0;
	double DownSince = 0.0;
	int32 Pushes = 0;
	float PushAsked = 0.f;
	FVector PushedFrom = FVector::ZeroVector;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossFightGameTest, "PathfinderBoss.Fight", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FBossFightGameTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FPlayBossCommand(this));
	return true;
}

#endif
