// BossFightComponent.cpp

#include "EnemyAI/BossFightComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/KnockdownComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "EnemyAI/AnimNotifyState_EnemyHitWindow.h"
#include "EnemyAI/BossCinematicComponent.h"
#include "EnemyAI/BossDebugText.h"
#include "EnemyAI/BossPatternPicker.h"
#include "EnemyAI/BossStrike.h"
#include "EnemyAI/EnemyAIController.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "RoomFlow/ArenaTrigger.h"
#include "RoomFlow/RoomDirector.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogBoss, Log, All);

namespace
{
	const FName PressureGlowTag(TEXT("PressureGlow"));
}

UBossFightComponent::UBossFightComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

// ======================================================================
// Setup
// ======================================================================

void UBossFightComponent::BeginPlay()
{
	Super::BeginPlay();

	Enemy = Cast<AEnemyCharacterBase>(GetOwner());
	Health = UHealthComponent::FindHealthComponent(GetOwner());
	Random.Initialize(FMath::Rand());
	if (!Enemy || !Health)
	{
		UE_LOG(LogBoss, Warning, TEXT("%s: the Boss Fight component needs a child of BP_EnemyBase with a Health Component."), *GetNameSafe(GetOwner()));
		SetComponentTickEnabled(false);
		return;
	}

	LoadRows();
	Cinematic = GetOwner()->FindComponentByClass<UBossCinematicComponent>();
	if (Cinematic)
	{
		Cinematic->SetBossRow(Boss);
	}
	Health->SetInvincible(true); // until the fight starts
	Health->OnHealthChanged.AddUniqueDynamic(this, &UBossFightComponent::HandleHealthChanged);
	Health->OnDamaged.AddUniqueDynamic(this, &UBossFightComponent::HandleDamaged);
	Health->OnDeath.AddUniqueDynamic(this, &UBossFightComponent::HandleDeath);

	// Next frame: the room director and the arena trigger have begun play by then.
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UBossFightComponent::FindArena);
}

void UBossFightComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	HandleInterrupted();
	Super::EndPlay(EndPlayReason);
}

void UBossFightComponent::LoadRows()
{
	if (const FBossRow* Row = BossRow.IsNull() ? nullptr : BossRow.GetRow<FBossRow>(TEXT("Boss Fight")))
	{
		Boss = *Row;
	}
	else
	{
		UE_LOG(LogBoss, Warning, TEXT("%s: no row in DT_BossesCPP picked, using default numbers."), *GetNameSafe(GetOwner()));
	}

	if (!MovesTable || !PatternsTable)
	{
		UE_LOG(LogBoss, Warning, TEXT("%s: Moves Table or Patterns Table is empty, so it never attacks."), *GetNameSafe(GetOwner()));
		return;
	}
	PatternsTable->ForeachRow<FBossPatternRow>(TEXT("Boss Fight"), [this](const FName& Id, const FBossPatternRow& Row)
	{
		if (Row.Boss != BossRow.RowName)
		{
			return;
		}
		for (const FName& MoveId : Row.Moves)
		{
			if (!MovesTable->FindRow<FBossMoveRow>(MoveId, TEXT("Boss Fight"), false))
			{
				UE_LOG(LogBoss, Warning, TEXT("Pattern '%s' uses move '%s', which isn't in DT_BossMovesCPP. The pattern is skipped."), *Id.ToString(), *MoveId.ToString());
				return;
			}
		}
		if (Row.Moves.Num() > 0)
		{
			Patterns.Add({ Id, Row, 0.0 });
		}
	});
	UE_LOG(LogBoss, Log, TEXT("%s: %d patterns loaded."), *GetNameSafe(GetOwner()), Patterns.Num());
}

void UBossFightComponent::FindArena()
{
	bool bWait = false;
	for (TActorIterator<AArenaTrigger> It(GetWorld()); It; ++It)
	{
		bWait |= It->GetLevel() == GetOwner()->GetLevel() && !It->HasBeenEntered();
	}
	if (!bWait)
	{
		StartFight();
		return;
	}
	for (TActorIterator<ARoomDirector> It(GetWorld()); It; ++It)
	{
		if (It->GetLevel() == GetOwner()->GetLevel())
		{
			It->OnArenaEntered.AddUniqueDynamic(this, &UBossFightComponent::HandleArenaEntered);
			return;
		}
	}
	UE_LOG(LogBoss, Warning, TEXT("%s: the level has an Arena Trigger but no Room Director, so the fight starts right away."), *GetNameSafe(GetOwner()));
	StartFight();
}

void UBossFightComponent::HandleArenaEntered()
{
	StartFight();
}

void UBossFightComponent::StartFight()
{
	if (State != EBossState::Waiting)
	{
		return;
	}
	UE_LOG(LogBoss, Log, TEXT("%s: the fight starts."), *GetNameSafe(GetOwner()));
	SetState(EBossState::Starting);
	if (UBossDebugTextSubsystem* Text = UBossDebugTextSubsystem::Get(this))
	{
		Text->ReportNote(Enemy, TEXT("Fight starts"));
	}
	bIntroPlayed = Cinematic && Cinematic->PlayIntro();
	OnFightStarted.Broadcast();
}

// ======================================================================
// Helpers
// ======================================================================

double UBossFightComponent::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void UBossFightComponent::SetState(EBossState NewState)
{
	State = NewState;
	StateTime = Now();
}

AAIController* UBossFightComponent::GetAI() const
{
	return Enemy ? Cast<AAIController>(Enemy->GetController()) : nullptr;
}

ACharacter* UBossFightComponent::GetTarget() const
{
	const AEnemyAIController* AI = Cast<AEnemyAIController>(GetAI());
	return AI ? Cast<ACharacter>(AI->GetAttackTarget()) : nullptr;
}

float UBossFightComponent::GetTargetDistance() const
{
	const ACharacter* Target = GetTarget();
	if (!Target || !Enemy)
	{
		return UE_BIG_NUMBER;
	}
	return FMath::Max(0.f, FVector::Dist2D(Enemy->GetActorLocation(), Target->GetActorLocation())
		- Enemy->GetSimpleCollisionRadius() - Target->GetSimpleCollisionRadius());
}

bool UBossFightComponent::IsPlayerDown() const
{
	const UKnockdownComponent* Knockdown = UKnockdownComponent::FindKnockdown(UGameplayStatics::GetPlayerCharacter(this, 0));
	return Knockdown && Knockdown->IsKnockedDown();
}

void UBossFightComponent::SetAIPaused(bool bPause)
{
	AAIController* AI = GetAI();
	UBrainComponent* Brain = AI ? AI->GetBrainComponent() : nullptr;
	if (!Brain)
	{
		return;
	}
	if (bPause)
	{
		// Asked every frame: a stun ending would otherwise wake it up too early.
		if (Brain->IsRunning() && !Brain->IsPaused())
		{
			AI->StopMovement();
			Brain->PauseLogic(TEXT("Boss Fight"));
		}
		bAIPaused = true;
	}
	else if (bAIPaused)
	{
		bAIPaused = false;
		const UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Enemy);
		if (!Status || !Status->IsIncapacitated())
		{
			Brain->ResumeLogic(TEXT("Boss Fight"));
		}
	}
}

FVector UBossFightComponent::FindGround(const FVector& Near) const
{
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BossGround), false, GetOwner());
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Near + FVector(0.f, 0.f, 50.f), Near - FVector(0.f, 0.f, 1000.f),
		FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		return Hit.ImpactPoint;
	}
	return Near;
}

void UBossFightComponent::SetOverlay(UMaterialInterface* Material)
{
	if (Enemy && Enemy->GetMesh())
	{
		Enemy->GetMesh()->SetOverlayMaterial(Material);
	}
}

void UBossFightComponent::UpdateGlow() const
{
	for (UActorComponent* Component : GetOwner()->GetComponentsByTag(UMeshComponent::StaticClass(), PressureGlowTag))
	{
		CastChecked<UMeshComponent>(Component)->SetScalarParameterValueOnMaterials(TEXT("Glow"), Pressure);
	}
}

// ======================================================================
// Every frame
// ======================================================================

void UBossFightComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Enemy || State == EBossState::Dead)
	{
		return;
	}

	SetAIPaused(State == EBossState::Waiting || State == EBossState::Starting || State == EBossState::PhaseChange);

	if (bPhaseChangePending && State != EBossState::PhaseChange)
	{
		StartPhaseChange();
	}

	const double InState = Now() - StateTime;
	switch (State)
	{
	case EBossState::Starting:
		if (bIntroPlayed ? !Cinematic->IsPlaying() : InState >= Boss.StartDelay)
		{
			Health->SetInvincible(false);
			// After an intro the player gets a moment to find their character again.
			NextPatternTime = Now() + (bIntroPlayed ? Boss.PausePhase1 : 0.f);
			SetState(EBossState::Ready);
		}
		break;

	case EBossState::PhaseChange:
		if (InState >= Boss.PhaseChangeTime)
		{
			Health->SetInvincible(false);
			NextPatternTime = Now();
			SetState(EBossState::Ready);
		}
		break;

	case EBossState::Move:
	{
		UpdateLeap();
		while (StrikesSpawned < Move.Count && Now() - MoveStart >= StrikesSpawned * Move.Interval)
		{
			SpawnStrike();
		}
		const bool bAllDone = StrikesSpawned >= Move.Count && StrikesResolved >= Move.Count;
		// The extra second is only a safety net, in case a strike disappears without reporting.
		const bool bOverdue = Now() - MoveStart > Move.Warning + (Move.Count - 1) * Move.Interval + 1.0;
		if (MoveHitDone < 0.0 && (bAllDone || bOverdue))
		{
			MoveHitDone = Now();
			EndLeap();
			StopStep();
			SetOverlay(nullptr);
			// The warning may have slowed the swing down. The hit is done, so it ends at normal speed.
			UAnimInstance* Anim = Enemy->GetMesh() ? Enemy->GetMesh()->GetAnimInstance() : nullptr;
			if (Anim && Move.Montage && Anim->Montage_IsPlaying(Move.Montage))
			{
				Anim->Montage_SetPlayRate(Move.Montage, 1.f / FMath::Max(0.1f, Move.Montage->RateScale));
			}
		}
		// Knocked down by this move: the next one waits until they are back on their feet.
		if (MoveHitDone >= 0.0 && Now() - MoveHitDone >= Move.AfterHit && !IsPlayerDown())
		{
			FinishMove();
		}
		break;
	}

	case EBossState::Opening:
		if (Now() >= OpeningEnds)
		{
			FinishPattern();
		}
		break;

	default:
		break;
	}

	UpdateSituation(DeltaTime);
}

void UBossFightComponent::UpdateSituation(float DeltaTime)
{
	if (State == EBossState::Waiting || State == EBossState::Starting || State == EBossState::PhaseChange)
	{
		return;
	}
	const float Distance = GetTargetDistance();
	if (!GetTarget())
	{
		return; // player in stealth: everything waits
	}
	SecondsFar = Distance > Boss.FarRange ? SecondsFar + DeltaTime : 0.f;
	SecondsNotClose = Distance > Boss.CloseRange ? SecondsNotClose + DeltaTime : 0.f;
	Pressure = BossPatternPicker::UpdatePressure(Pressure, DeltaTime, Boss, Phase, Distance, Now() - LastHitTime <= Boss.HitMemory,
		State == EBossState::Opening);
	UpdateGlow();
}

// ======================================================================
// Patterns
// ======================================================================

FName UBossFightComponent::PickPattern() const
{
	// A full pressure meter doesn't wait for the pause: the push comes right after the opening.
	if (State != EBossState::Ready || bPhaseChangePending || !GetTarget() || IsPlayerDown() || (Now() < NextPatternTime && Pressure < 1.f))
	{
		return NAME_None;
	}

	TArray<FBossPatternOption> Options;
	for (const FPattern& Entry : Patterns)
	{
		Options.Add({ Entry.Id, Entry.Row.Trigger, Entry.Row.Phase, Entry.Row.Weight, Now() >= Entry.ReadyTime });
	}
	FBossSituation Situation;
	Situation.Distance = GetTargetDistance();
	Situation.Phase = Phase;
	Situation.SecondsFar = SecondsFar;
	Situation.SecondsNotClose = SecondsNotClose;
	Situation.bPressureFull = Pressure >= 1.f;
	Situation.LastPattern = CurrentPattern;
	const FName Picked = BossPatternPicker::Pick(Options, Boss, Situation, Random);
	if (Now() < NextPatternTime)
	{
		const FPattern* Entry = Patterns.FindByPredicate([Picked](const FPattern& Other) { return Other.Id == Picked; });
		return Entry && Entry->Row.Trigger == EBossTrigger::Pressure ? Picked : FName();
	}
	return Picked;
}

bool UBossFightComponent::WantsToAttack() const
{
	return (State == EBossState::Ready && !ForcedMove.IsNone() && GetTarget() && !IsPlayerDown()) || !PickPattern().IsNone();
}

bool UBossFightComponent::StartPattern()
{
	if (State == EBossState::Ready && !ForcedMove.IsNone())
	{
		CurrentPattern = ForcedMove;
		Pattern = FBossPatternRow();
		Pattern.Moves = { ForcedMove };
		ForcedMove = NAME_None;
	}
	else
	{
		const FName Id = PickPattern();
		FPattern* Entry = Patterns.FindByPredicate([Id](const FPattern& Other) { return Other.Id == Id; });
		if (Id.IsNone() || !Entry)
		{
			return false;
		}
		Entry->ReadyTime = Now() + Entry->Row.Cooldown;
		CurrentPattern = Id;
		Pattern = Entry->Row;
	}

	if (Pattern.Trigger == EBossTrigger::Pressure)
	{
		Pressure = 0.f;
	}
	SecondsFar = 0.f;
	SecondsNotClose = 0.f;
	MoveIndex = INDEX_NONE;
	bFirstMoveHit = false;
	UE_LOG(LogBoss, Log, TEXT("%s: pattern %s (phase %d)."), *GetNameSafe(GetOwner()), *CurrentPattern.ToString(), Phase);
	StartNextMove();
	return true;
}

void UBossFightComponent::StartNextMove()
{
	++MoveIndex;
	const FBossMoveRow* Row = Pattern.Moves.IsValidIndex(MoveIndex) && MovesTable
		? MovesTable->FindRow<FBossMoveRow>(Pattern.Moves[MoveIndex], TEXT("Boss Fight")) : nullptr;
	if (!Row)
	{
		StartOpening(Pattern.Opening);
		return;
	}

	Move = *Row;
	MoveStart = Now();
	MoveHitDone = -1.0;
	StrikesSpawned = 0;
	StrikesResolved = 0;
	bMoveHit = false;
	SetState(EBossState::Move);

	// Face the player. A line locks its direction now, so stepping aside beats it; everything else keeps following.
	if (AAIController* AI = GetAI())
	{
		if (ACharacter* Target = GetTarget())
		{
			if (Move.Shape == EBossStrikeShape::Line)
			{
				const FVector Direction = (Target->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
				AI->ClearFocus(EAIFocusPriority::Gameplay);
				AI->SetFocalPoint(Enemy->GetActorLocation() + Direction * 5000.f);
			}
			else
			{
				AI->SetFocus(Target);
			}
		}
	}

	SetOverlay(Move.bShowMark ? nullptr : WarningOverlay.Get());
	PlayMoveMontage();
	if (UBossDebugTextSubsystem* Text = UBossDebugTextSubsystem::Get(this))
	{
		Text->ReportMove(Enemy, Pattern.Moves[MoveIndex], Move, MoveIndex + 1, Pattern.Moves.Num());
	}
	OnMoveStarted.Broadcast(Pattern.Moves[MoveIndex], Move.Warning);
	if (State != EBossState::Move)
	{
		return; // an event ended the pattern
	}
	if (Move.Movement == EBossMovement::Step)
	{
		StartStep();
	}
	SpawnStrike();
}

void UBossFightComponent::SpawnStrike()
{
	const int32 Index = StrikesSpawned++;
	const ACharacter* Target = GetTarget();
	const FVector Feet = Enemy->GetActorLocation() - FVector(0.f, 0.f, Enemy->GetSimpleCollisionHalfHeight());

	FVector Location = Feet;
	if (Move.Aim == EBossAim::Player && Target)
	{
		Location = FindGround(Target->GetActorLocation());
	}
	FVector Direction = Enemy->GetActorForwardVector();
	if (Target && Move.Aim == EBossAim::Boss)
	{
		const FVector ToTarget = (Target->GetActorLocation() - Feet).GetSafeNormal2D();
		Direction = ToTarget.IsNearlyZero() ? Direction : ToTarget;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = Enemy;
	SpawnParams.Instigator = Enemy;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.bDeferConstruction = true;
	const FTransform SpawnTransform(FRotator(0.f, Direction.Rotation().Yaw, 0.f), Location);
	UClass* Class = StrikeClass ? StrikeClass.Get() : ABossStrike::StaticClass();
	if (ABossStrike* Strike = GetWorld()->SpawnActor<ABossStrike>(Class, SpawnTransform, SpawnParams))
	{
		Strike->InitStrike(Move, Enemy->MakeHitInfo(Move.DamageMultiplier), Move.bLinkMarks && Index > 0 ? &LastMark : nullptr);
		// Sent along, because a ring can still catch the player when the boss is already doing its next move.
		const FName MoveId = Pattern.Moves.IsValidIndex(MoveIndex) ? Pattern.Moves[MoveIndex] : FName();
		Strike->OnResolved.BindUObject(this, &UBossFightComponent::HandleStrikeResolved, MoveId, Location);
		Strike->OnPlayerHit.BindUObject(this, &UBossFightComponent::HandleStrikeHitPlayer, MoveId, Location);
		Strike->FinishSpawning(SpawnTransform);
		Strikes.RemoveAll([](const ABossStrike* Old) { return !IsValid(Old) || !Old->IsWarning(); });
		Strikes.Add(Strike);
	}
	LastMark = Location;

	if (Move.Movement == EBossMovement::Leap && Index == 0)
	{
		StartLeap(Location);
	}
	OnMarkShown.Broadcast(Pattern.Moves.IsValidIndex(MoveIndex) ? Pattern.Moves[MoveIndex] : FName(), Location);
}

void UBossFightComponent::HandleStrikeResolved(bool bHit, FName MoveId, FVector Location)
{
	++StrikesResolved;
	bMoveHit |= bHit;
	OnMoveHit.Broadcast(MoveId, Location);
}

void UBossFightComponent::HandleStrikeHitPlayer(FName MoveId, FVector Location)
{
	OnPlayerHit.Broadcast(MoveId, Location);
}

void UBossFightComponent::FinishMove()
{
	if (MoveIndex == 0)
	{
		bFirstMoveHit = bMoveHit;
		if (Pattern.bOpeningOnlyIfAvoided && !bFirstMoveHit)
		{
			StartOpening(Pattern.Opening); // reading the push is rewarded
			return;
		}
	}
	if (Pattern.Moves.IsValidIndex(MoveIndex + 1))
	{
		StartNextMove();
		return;
	}
	StartOpening(Pattern.bOpeningOnlyIfAvoided ? 0.f : Pattern.Opening);
}

void UBossFightComponent::StartOpening(float Seconds)
{
	SetState(EBossState::Opening);
	OpeningEnds = Now() + Seconds;
	if (Seconds > 0.f)
	{
		SetOverlay(OpeningOverlay);
		if (UBossDebugTextSubsystem* Text = UBossDebugTextSubsystem::Get(this))
		{
			Text->ReportNote(Enemy, FString::Printf(TEXT("Opening, %.1f s"), Seconds));
		}
		OnOpeningStarted.Broadcast(Seconds);
	}
}

void UBossFightComponent::FinishPattern()
{
	SetOverlay(nullptr);
	NextPatternTime = Now() + (Phase >= 2 ? Boss.PausePhase2 : Boss.PausePhase1);
	SetState(EBossState::Ready);
	Enemy->FinishBossPattern();
}

void UBossFightComponent::HandleInterrupted()
{
	EndLeap();
	StopStep();
	for (ABossStrike* Strike : Strikes)
	{
		if (IsValid(Strike) && Strike->IsWarning())
		{
			Strike->OnResolved.Unbind();
			Strike->Destroy();
		}
	}
	Strikes.Reset();

	if (State == EBossState::Move || State == EBossState::Opening)
	{
		UBossDebugTextSubsystem* Text = UBossDebugTextSubsystem::Get(this);
		if (Text && State == EBossState::Move)
		{
			Text->ReportCutShort(Enemy);
		}
		SetOverlay(nullptr);
		if (Enemy && Move.Montage)
		{
			Enemy->StopAnimMontage(Move.Montage);
		}
		NextPatternTime = Now() + (Phase >= 2 ? Boss.PausePhase2 : Boss.PausePhase1);
		SetState(EBossState::Ready);
		OnPatternCut.Broadcast();
	}
}

// ======================================================================
// Phases
// ======================================================================

void UBossFightComponent::HandleHealthChanged(UHealthComponent* HealthComponent, float CurrentHealth, float MaxHealth)
{
	// Only noted here and handled in Tick: this runs in the middle of a hit.
	if (Phase == 1 && State != EBossState::Waiting && Boss.Phase2Health > 0.f && MaxHealth > 0.f && CurrentHealth > 0.f
		&& CurrentHealth <= MaxHealth * Boss.Phase2Health)
	{
		bPhaseChangePending = true;
	}
}

void UBossFightComponent::StartPhaseChange()
{
	bPhaseChangePending = false;
	Phase = 2;
	Pressure = 0.f;
	UpdateGlow();
	Health->SetInvincible(true);
	Enemy->CancelAttack();
	SetState(EBossState::PhaseChange);
	SetAIPaused(true);
	UE_LOG(LogBoss, Log, TEXT("%s: phase 2."), *GetNameSafe(GetOwner()));
	if (UBossDebugTextSubsystem* Text = UBossDebugTextSubsystem::Get(this))
	{
		Text->ReportNote(Enemy, TEXT("Phase 2 starts"));
	}

	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (Player && FVector::Dist2D(Player->GetActorLocation(), Enemy->GetActorLocation()) <= Boss.PhaseChangeRange)
	{
		ABossStrike::Push(Player, Enemy->GetActorLocation(), Boss.PhaseChangePush, Boss.PhaseChangeLift);
	}
	if (Cinematic)
	{
		Cinematic->PlayPhaseChange();
	}
	OnPhaseChanging.Broadcast(Phase);
}

void UBossFightComponent::HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage)
{
	LastHitTime = Now();
}

void UBossFightComponent::HandleDeath(AActor* Killer)
{
	HandleInterrupted();
	SetOverlay(nullptr);
	SetState(EBossState::Dead);
	if (Cinematic)
	{
		Cinematic->PlayFinalBlow();
	}
}

// ======================================================================
// Movement and animation during a move
// ======================================================================

void UBossFightComponent::StartStep()
{
	const ACharacter* Target = GetTarget();
	UCharacterMovementComponent* Movement = Enemy->GetCharacterMovement();
	const float Distance = Target ? FMath::Min(Move.StepDistance, GetTargetDistance() - Move.StepGap) : 0.f;
	if (!Movement || Distance <= 10.f)
	{
		return;
	}
	TSharedPtr<FRootMotionSource_ConstantForce> Step = MakeShared<FRootMotionSource_ConstantForce>();
	Step->InstanceName = TEXT("BossStep");
	Step->AccumulateMode = ERootMotionAccumulateMode::Override;
	Step->Priority = 5;
	Step->Duration = Move.Warning;
	Step->Force = (Target->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D() * (Distance / Move.Warning);
	Step->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	Step->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	StepId = Movement->ApplyRootMotionSource(Step);
}

void UBossFightComponent::StopStep()
{
	if (StepId != 0 && Enemy && Enemy->GetCharacterMovement())
	{
		Enemy->GetCharacterMovement()->RemoveRootMotionSourceByID(StepId);
	}
	StepId = 0;
}

void UBossFightComponent::StartLeap(const FVector& Ground)
{
	// Land where he can stand and walk on; without a nav mesh the mark itself has to do.
	FVector Landing = Ground;
	FNavLocation OnNav;
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (Nav && Nav->ProjectPointToNavigation(Ground, OnNav, FVector(400.f, 400.f, 300.f), &Enemy->GetNavAgentPropertiesRef()))
	{
		Landing = FindGround(OnNav.Location);
	}
	LeapFrom = Enemy->GetActorLocation();
	LeapTo = Landing + FVector(0.f, 0.f, Enemy->GetSimpleCollisionHalfHeight() + 3.f);
	bLeaping = true;
	Enemy->GetCharacterMovement()->StopMovementImmediately();
	Enemy->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	Enemy->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); // he passes over the player, not through
}

void UBossFightComponent::UpdateLeap()
{
	if (!bLeaping)
	{
		return;
	}
	const float Alpha = FMath::Clamp((Now() - MoveStart) / FMath::Max(0.1f, Move.Warning), 0.0, 1.0);
	FVector Location = FMath::Lerp(LeapFrom, LeapTo, FMath::InterpEaseIn(0.f, 1.f, Alpha, 1.5f));
	Location.Z += 4.f * Move.LeapHeight * Alpha * (1.f - Alpha);
	Enemy->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
}

void UBossFightComponent::EndLeap()
{
	if (!bLeaping || !Enemy)
	{
		return;
	}
	bLeaping = false;
	// Cut short in the air: he drops from where he is.
	if (MoveHitDone >= 0.0)
	{
		Enemy->SetActorLocation(LeapTo, false, nullptr, ETeleportType::TeleportPhysics);
	}
	Enemy->GetCharacterMovement()->StopMovementImmediately();
	Enemy->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	const ACharacter* Default = Enemy->GetClass()->GetDefaultObject<ACharacter>();
	Enemy->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, Default->GetCapsuleComponent()->GetCollisionResponseToChannel(ECC_Pawn));
}

void UBossFightComponent::PlayMoveMontage()
{
	UAnimInstance* Anim = Enemy->GetMesh() ? Enemy->GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim || !Move.Montage)
	{
		return;
	}
	// The hit window opens when the swing starts. The blade comes through Montage Hit Delay later (0.15 was measured on a
	// recording of the slam and the sweep).
	float HitTime = 0.f;
	for (const FAnimNotifyEvent& Notify : Move.Montage->Notifies)
	{
		if (Notify.NotifyStateClass && Notify.NotifyStateClass->IsA<UAnimNotifyState_EnemyHitWindow>())
		{
			HitTime = FMath::Min(Notify.GetTriggerTime() + Move.MontageHitDelay, Notify.GetEndTriggerTime());
			break;
		}
	}
	// The montage's own Rate Scale is multiplied in by the engine, so it is divided out here: the blade comes through exactly with the hit.
	const float Rate = HitTime > 0.f ? HitTime / FMath::Max(0.1f, Move.Warning) : 1.f;
	Anim->Montage_Play(Move.Montage, Rate / FMath::Max(0.1f, Move.Montage->RateScale));
}

// ======================================================================
// Debug
// ======================================================================

bool UBossFightComponent::ForceMove(FName MoveId)
{
	if (!MovesTable || !MovesTable->FindRow<FBossMoveRow>(MoveId, TEXT("Boss.Move"), false))
	{
		return false;
	}
	ForcedMove = MoveId;
	return true;
}

bool UBossFightComponent::ReplayMoment(EBossMoment Moment)
{
	if (!Enemy || !Health || !Cinematic || State == EBossState::Dead || Cinematic->IsPlaying())
	{
		return false;
	}
	if (State == EBossState::Waiting && Moment == EBossMoment::Intro)
	{
		StartFight();
		return true;
	}
	if (State == EBossState::Waiting)
	{
		return false; // still underground
	}
	if (Moment == EBossMoment::PhaseChange)
	{
		StartPhaseChange();
		return true;
	}
	// He waits the same way as during a real intro, then goes on fighting.
	Enemy->CancelAttack();
	Health->SetInvincible(true);
	SetOverlay(nullptr);
	SetAIPaused(true);
	SetState(EBossState::Starting);
	bIntroPlayed = Cinematic->Replay(Moment);
	return bIntroPlayed;
}

FString UBossFightComponent::Describe() const
{
	return FString::Printf(TEXT("%s: %s, phase %d, health %.0f of %.0f, pressure %.0f%%, distance %.1f m, last pattern %s"),
		*GetNameSafe(GetOwner()), *UEnum::GetDisplayValueAsText(State).ToString(), Phase, Health ? Health->GetCurrentHealth() : 0.f,
		Health ? Health->GetMaxHealth() : 0.f, Pressure * 100.f, GetTargetDistance() / 100.f, *CurrentPattern.ToString());
}

#if !UE_BUILD_SHIPPING

static void ForEachBoss(UWorld* World, TFunctionRef<void(UBossFightComponent&)> Action)
{
	int32 Count = 0;
	for (TActorIterator<AEnemyCharacterBase> It(World); World && It; ++It)
	{
		if (UBossFightComponent* Fight = It->FindComponentByClass<UBossFightComponent>())
		{
			Action(*Fight);
			++Count;
		}
	}
	if (Count == 0)
	{
		UE_LOG(LogBoss, Warning, TEXT("No enemy with a Boss Fight component in this level."));
	}
}

static FAutoConsoleCommandWithWorld GBossStartCommand(TEXT("Boss.Start"), TEXT("Debug: starts the boss fight without entering the arena."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		ForEachBoss(World, [](UBossFightComponent& Fight) { Fight.StartFight(); });
	}), ECVF_Cheat);

static FAutoConsoleCommandWithWorld GBossPrintCommand(TEXT("Boss.Print"), TEXT("Debug: prints what the boss is doing."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		ForEachBoss(World, [](UBossFightComponent& Fight) { UE_LOG(LogBoss, Log, TEXT("%s"), *Fight.Describe()); });
	}), ECVF_Cheat);

static FAutoConsoleCommandWithWorld GBossPhase2Command(TEXT("Boss.Phase2"), TEXT("Debug: starts the fight if needed and drops the boss to just under half health."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		ForEachBoss(World, [](UBossFightComponent& Fight)
		{
			Fight.StartFight();
			if (UHealthComponent* BossHealth = UHealthComponent::FindHealthComponent(Fight.GetOwner()); BossHealth && Fight.GetPhase() == 1)
			{
				BossHealth->RestoreCurrentHealth(BossHealth->GetMaxHealth() * 0.49f);
			}
		});
	}), ECVF_Cheat);

static FAutoConsoleCommandWithWorldAndArgs GBossMomentCommand(TEXT("Boss.Moment"), TEXT("Debug: plays a cinematic again. Boss.Moment <Intro|PhaseChange|FinalBlow>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const FString Name = Args.Num() > 0 ? Args[0] : FString();
		const EBossMoment Moment = Name == TEXT("Intro") ? EBossMoment::Intro
			: Name == TEXT("PhaseChange") ? EBossMoment::PhaseChange
			: Name == TEXT("FinalBlow") ? EBossMoment::FinalBlow : EBossMoment::None;
		if (Moment == EBossMoment::None)
		{
			UE_LOG(LogBoss, Warning, TEXT("Boss.Moment: use Intro, PhaseChange or FinalBlow."));
			return;
		}
		ForEachBoss(World, [Moment](UBossFightComponent& Fight)
		{
			if (!Fight.ReplayMoment(Moment))
			{
				UE_LOG(LogBoss, Warning, TEXT("Boss.Moment: not possible now (the fight hasn't started, a cinematic is playing, the boss is dead, or it doesn't have this one)."));
			}
		});
	}), ECVF_Cheat);

static FAutoConsoleCommandWithWorldAndArgs GBossMoveCommand(TEXT("Boss.Move"), TEXT("Debug: the boss's next pattern is just this move. Boss.Move <row in DT_BossMovesCPP>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		ForEachBoss(World, [&Args](UBossFightComponent& Fight)
		{
			if (Args.Num() == 0 || !Fight.ForceMove(FName(*Args[0])))
			{
				UE_LOG(LogBoss, Warning, TEXT("Boss.Move: give the name of a row in DT_BossMovesCPP."));
			}
		});
	}), ECVF_Cheat);

#endif
