// EnemyCharacterBase.cpp

#include "EnemyAI/EnemyCharacterBase.h"
#include "EnemyAI/AnimNotifyState_EnemyHitWindow.h"
#include "EnemyAI/BossCinematicComponent.h"
#include "EnemyAI/BossDebugText.h"
#include "EnemyAI/BossFightComponent.h"
#include "EnemyAI/EnemyAIController.h"
#include "EnemyAI/EnemyAttackLimitSubsystem.h"
#include "EnemyAI/EnemyCombatSettings.h"
#include "EnemyAI/EnemyGroundStrike.h"
#include "EnemyAI/EnemyProjectile.h"
#include "Enemies/EnemyInfoComponent.h"
#include "Currency/CurrencyManagerComponent.h"
#include "Currency/CurrencyStatics.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "Combat/HealthComponent.h"
#include "Combat/ProgressionComponent.h"
#include "Stats/StatsManagerComponent.h"
#include "Difficulty/DifficultySubsystem.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogEnemy, Log, All);

namespace
{
	const FName DifficultySource(TEXT("Difficulty"));
	const FName ChampionSource(TEXT("Champion"));
}

AEnemyCharacterBase::AEnemyCharacterBase()
{
	// Every enemy is driven by the C++ AI controller (BP can still pick a child like AIC_EnemyBase).
	AIControllerClass = AEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// Turn smoothly toward the controller's focus (the target) instead of snapping or facing the move direction.
	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->bOrientRotationToMovement = false;
		Move->bUseControllerDesiredRotation = true;
		Move->RotationRate = FRotator(0.f, 540.f, 0.f);
	}
}

// ======================================================================
// Setup
// ======================================================================

void AEnemyCharacterBase::BeginPlay()
{
	// Components' own BeginPlay (stats load, health init) runs inside Super.
	Super::BeginPlay();

	Health = UHealthComponent::FindHealthComponent(this);
	Stats = FindComponentByClass<UStatsManagerComponent>();
	BossFight = FindComponentByClass<UBossFightComponent>();

	if (Health)
	{
		Health->OnDeath.AddUniqueDynamic(this, &AEnemyCharacterBase::HandleDeath);
	}
	else
	{
		UE_LOG(LogEnemy, Warning, TEXT("%s has no Health Component: it can't take damage or die."), *GetName());
	}

	const UEnemyInfoComponent* Info = FindComponentByClass<UEnemyInfoComponent>();
	bIgnoresAttackLimits = Info && Info->GetTier() != EEnemyTier::Standard;

	for (const FEnemyAttack& Attack : Attacks)
	{
		if (!CanUse(Attack))
		{
			UE_LOG(LogEnemy, Warning, TEXT("%s: attack '%s' is missing its montage, projectile class or ground strike class, so it is never used."),
				*GetName(), *Attack.AttackName.ToString());
		}
	}

	AttackReadyTimes.Init(0.0, Attacks.Num());
	if (Attacks.Num() == 0 && !BossFight)
	{
		UE_LOG(LogEnemy, Warning, TEXT("%s has no Attacks set: it will chase but never attack."), *GetName());
	}

	ApplyDifficulty();
}

void AEnemyCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelAttack();
	if (Health)
	{
		Health->OnDeath.RemoveDynamic(this, &AEnemyCharacterBase::HandleDeath);
	}
	Super::EndPlay(EndPlayReason);
}

void AEnemyCharacterBase::ApplyDifficulty()
{
	const UDifficultySubsystem* Difficulty = UDifficultySubsystem::Get(this);
	if (!Difficulty || !Stats)
	{
		return;
	}

	// Percent source modifiers: Total = (Base + Flat) x (1 + Percent). Gaining Max Health also heals, so it spawns full.
	const float HealthMultiplier = Difficulty->GetEnemyHealthMultiplier();
	const float DamageMultiplier = Difficulty->GetEnemyDamageMultiplier();
	DifficultyHealthMultiplier = HealthMultiplier;
	DifficultyDamageMultiplier = DamageMultiplier;
	Stats->SetSourceModifier(DifficultySource, ECharacterStatType::MaxHealth, EModifierMode::Percent, HealthMultiplier - 1.f);
	Stats->SetSourceModifier(DifficultySource, ECharacterStatType::AttackDamage, EModifierMode::Percent, DamageMultiplier - 1.f);

	UE_LOG(LogEnemy, Log, TEXT("%s: difficulty %.2f -> health x%.2f, damage x%.2f (max health %.0f)."),
		*GetName(), Difficulty->GetDifficultyLevel(), HealthMultiplier, DamageMultiplier, Health ? Health->GetMaxHealth() : 0.f);
}

// ======================================================================
// Champion
// ======================================================================

void AEnemyCharacterBase::MakeChampion()
{
	if (bChampion || bDead)
	{
		return;
	}
	bChampion = true;

	const UPathfinderEnemyCombatSettings* Settings = UPathfinderEnemyCombatSettings::Get();
	if (Stats)
	{
		// Percent modifiers add up, so multiply by the difficulty here: the result is exactly "normal enemy x multiplier".
		Stats->SetSourceModifier(ChampionSource, ECharacterStatType::MaxHealth, EModifierMode::Percent,
			DifficultyHealthMultiplier * (Settings->ChampionHealthMultiplier - 1.f));
		Stats->SetSourceModifier(ChampionSource, ECharacterStatType::AttackDamage, EModifierMode::Percent,
			DifficultyDamageMultiplier * (Settings->ChampionDamageMultiplier - 1.f));
	}

	// Bigger, with its feet still on the ground.
	const float OldHalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	SetActorScale3D(GetActorScale3D() * Settings->ChampionScale);
	const float Raise = GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - OldHalfHeight;
	AddActorWorldOffset(FVector(0.f, 0.f, Raise), false, nullptr, ETeleportType::TeleportPhysics);

	if (UMaterialInterface* Overlay = Settings->ChampionOverlayMaterial.LoadSynchronous())
	{
		GetMesh()->SetOverlayMaterial(Overlay);
	}

	UE_LOG(LogEnemy, Log, TEXT("%s is a champion (max health %.0f)."), *GetName(), Health ? Health->GetMaxHealth() : 0.f);
	OnBecameChampion();
}

void AEnemyCharacterBase::GrantChampionGold() const
{
	UCurrencyManagerComponent* Currency = UCurrencyManagerComponent::FindCurrencyManager(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!bChampion || !Currency)
	{
		return;
	}
	const UGameInstance* GI = GetGameInstance();
	URoomFlowSubsystem* RoomFlow = GI ? GI->GetSubsystem<URoomFlowSubsystem>() : nullptr;
	const int32 Stage = RoomFlow ? FMath::Max(1, RoomFlow->GetOverallStageNumber()) : 1;
	Currency->AddGold(FMath::RoundToInt(UPathfinderEnemyCombatSettings::Get()->ChampionBonusGold * UCurrencyStatics::GetStageScale(Stage)));
}

// ======================================================================
// Attacks
// ======================================================================

bool AEnemyCharacterBase::CanUse(const FEnemyAttack& Attack) const
{
	switch (Attack.Kind)
	{
	case EEnemyAttackKind::Projectile: return Attack.ProjectileClass != nullptr;
	case EEnemyAttackKind::GroundMark: return Attack.GroundStrikeClass != nullptr;
	default:                           return Attack.Montage != nullptr;
	}
}

FVector AEnemyCharacterBase::GetMuzzleLocation(FName Socket) const
{
	const USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp && !Socket.IsNone() && MeshComp->DoesSocketExist(Socket))
	{
		return MeshComp->GetSocketLocation(Socket);
	}
	return GetActorLocation() + GetActorForwardVector() * GetSimpleCollisionRadius() + FVector(0.f, 0.f, BaseEyeHeight * 0.5f);
}

bool AEnemyCharacterBase::HasClearShot(const AActor* Target) const
{
	const UWorld* World = GetWorld();
	if (!World || !Target)
	{
		return false;
	}
	// Tests the way an enemy projectile flies: solid scenery blocks it, characters and what they carry don't.
	FCollisionResponseParams Responses(ECR_Ignore);
	Responses.CollisionResponse.SetResponse(ECC_WorldStatic, ECR_Block);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyClearShot), false, this);
	Params.AddIgnoredActor(Target);

	const FVector Start = GetActorLocation() + FVector(0.f, 0.f, BaseEyeHeight * 0.5f);
	FHitResult Hit;
	return !World->LineTraceSingleByChannel(Hit, Start, Target->GetActorLocation(), ECC_WorldDynamic, Params, Responses);
}

bool AEnemyCharacterBase::IsTargetInRange(const FEnemyAttack& Attack, const AActor* Target) const
{
	// Edge to edge, so big enemies and big targets use the same numbers as small ones.
	const float CenterDistance = FVector::Dist2D(GetActorLocation(), Target->GetActorLocation());
	const float EdgeDistance = CenterDistance - GetSimpleCollisionRadius() - Target->GetSimpleCollisionRadius();
	return EdgeDistance <= Attack.MaxRange && EdgeDistance >= Attack.MinRange;
}

int32 AEnemyCharacterBase::ChooseAttack(const AActor* Target) const
{
	if (bDead || bIsAttacking || !IsValid(Target))
	{
		return INDEX_NONE;
	}
	if (BossFight)
	{
		return BossFight->WantsToAttack() ? 0 : INDEX_NONE; // the component knows which pattern
	}

	const double Now = GetWorld()->GetTimeSeconds();
	const UEnemyAttackLimitSubsystem* Limits = UEnemyAttackLimitSubsystem::Get(this);
	TArray<int32> Ready;
	float TotalWeight = 0.f;

	for (int32 i = 0; i < Attacks.Num(); ++i)
	{
		const FEnemyAttack& Attack = Attacks[i];
		if (!CanUse(Attack) || Attack.Weight <= 0.f)
		{
			continue;
		}
		if (AttackReadyTimes.IsValidIndex(i) && Now < AttackReadyTimes[i])
		{
			continue;
		}
		if (!IsTargetInRange(Attack, Target))
		{
			continue;
		}
		if (Limits && !Limits->CanAttack(this, Attack.Kind))
		{
			continue; // enough enemies are attacking already
		}
		if (Attack.Kind == EEnemyAttackKind::Projectile && !HasClearShot(Target))
		{
			continue;
		}
		Ready.Add(i);
		TotalWeight += Attack.Weight;
	}

	if (Ready.Num() == 0)
	{
		return INDEX_NONE;
	}

	float Roll = FMath::FRandRange(0.f, TotalWeight);
	for (const int32 Index : Ready)
	{
		Roll -= Attacks[Index].Weight;
		if (Roll <= 0.f)
		{
			return Index;
		}
	}
	return Ready.Last();
}

/** Seconds into the montage at which its Enemy Hit Window opens, or 0 if it has none. */
static float FindHitWindowTime(const UAnimMontage* Montage)
{
	for (const FAnimNotifyEvent& Notify : Montage->Notifies)
	{
		if (Notify.NotifyStateClass && Notify.NotifyStateClass->IsA<UAnimNotifyState_EnemyHitWindow>())
		{
			return Notify.GetTriggerTime();
		}
	}
	return 0.f;
}

bool AEnemyCharacterBase::StartAttack(int32 AttackIndex)
{
	if (BossFight)
	{
		if (bDead || bIsAttacking)
		{
			return false;
		}
		// Set first: the pattern may already end while it starts.
		bIsAttacking = true;
		CurrentAttackIndex = INDEX_NONE;
		++AttackSerial;
		if (!BossFight->StartPattern())
		{
			bIsAttacking = false;
			return false;
		}
		return true;
	}

	if (bDead || bIsAttacking || !Attacks.IsValidIndex(AttackIndex))
	{
		return false;
	}

	const FEnemyAttack& Attack = Attacks[AttackIndex];
	if (!CanUse(Attack))
	{
		return false;
	}

	UEnemyAttackLimitSubsystem* Limits = UEnemyAttackLimitSubsystem::Get(this);
	if (Limits && !Limits->TryBeginAttack(this, Attack.Kind))
	{
		return false;
	}

	// Attack Speed scales the montage play rate (same rule as the player's weapons) and the timed attacks.
	const float PlayRate = Stats ? FMath::Max(0.1f, Stats->GetTotal(ECharacterStatType::AttackSpeed)) : 1.f;
	const bool bTimed = Attack.Kind != EEnemyAttackKind::Melee;
	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	const bool bPlayed = AnimInstance && Attack.Montage && AnimInstance->Montage_Play(Attack.Montage, PlayRate) > 0.f;
	if (Attack.Montage && !bPlayed)
	{
		UE_LOG(LogEnemy, Warning, TEXT("%s: montage for attack '%s' didn't play (wrong skeleton or slot?)."), *GetName(), *Attack.AttackName.ToString());
	}
	if (!bTimed && !bPlayed)
	{
		if (Limits)
		{
			Limits->EndAttack(this);
		}
		return false;
	}

	CurrentAttackIndex = AttackIndex;
	bIsAttacking = true;
	++AttackSerial;

	if (AttackReadyTimes.Num() != Attacks.Num())
	{
		AttackReadyTimes.SetNumZeroed(Attacks.Num());
	}
	AttackReadyTimes[AttackIndex] = GetWorld()->GetTimeSeconds() + Attack.Cooldown;

	if (bTimed)
	{
		const AEnemyAIController* AI = Cast<AEnemyAIController>(GetController());
		CurrentTarget = AI ? AI->GetAttackTarget() : nullptr;
		ShowCharge(Attack);
		GetWorldTimerManager().SetTimer(FireTimer, this, &AEnemyCharacterBase::FireAttack, FMath::Max(0.05f, Attack.FireDelay / PlayRate), false);
	}
	else
	{
		FOnMontageEnded EndDelegate;
		EndDelegate.BindUObject(this, &AEnemyCharacterBase::HandleAttackMontageEnded, AttackSerial);
		AnimInstance->Montage_SetEndDelegate(EndDelegate, Attack.Montage);

		// Wind-up: slow until the hit window opens (Begin Hit Window restores the speed).
		CurrentPlayRate = PlayRate;
		const float HitTime = FindHitWindowTime(Attack.Montage);
		if (Attack.WindUpTime > 0.f && HitTime > 0.f)
		{
			AnimInstance->Montage_SetPlayRate(Attack.Montage, FMath::Min(1.f, HitTime / Attack.WindUpTime) * PlayRate);
		}
	}

	const float WarningTime = (bTimed ? Attack.FireDelay : Attack.WindUpTime) / PlayRate;
	if (bIgnoresAttackLimits) // elites and bosses
	{
		if (UBossDebugTextSubsystem* Text = UBossDebugTextSubsystem::Get(this))
		{
			Text->ReportAttack(this, Attack.AttackName, WarningTime);
		}
	}
	OnAttackStarted(Attack.AttackName, Attack.Kind, WarningTime);
	return true;
}

void AEnemyCharacterBase::ShowCharge(const FEnemyAttack& Attack)
{
	HideCharge();
	if (!Attack.ChargeMesh)
	{
		return;
	}
	Charge = NewObject<UStaticMeshComponent>(this);
	Charge->SetStaticMesh(Attack.ChargeMesh);
	Charge->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Charge->SetCastShadow(false);
	Charge->SetUsingAbsoluteScale(true);
	Charge->SetupAttachment(GetRootComponent());
	Charge->RegisterComponent();
	Charge->SetWorldScale3D(FVector(0.01f));
	Charge->SetWorldLocation(GetMuzzleLocation(Attack.MuzzleSocket));
}

void AEnemyCharacterBase::HideCharge()
{
	if (Charge)
	{
		Charge->DestroyComponent();
		Charge = nullptr;
	}
}

void AEnemyCharacterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Charge && Attacks.IsValidIndex(CurrentAttackIndex))
	{
		const FEnemyAttack& Attack = Attacks[CurrentAttackIndex];
		const float Elapsed = GetWorldTimerManager().GetTimerElapsed(FireTimer);
		const float Total = GetWorldTimerManager().GetTimerRate(FireTimer);
		const float Alpha = (Elapsed >= 0.f && Total > 0.f) ? FMath::Clamp(Elapsed / Total, 0.f, 1.f) : 1.f;
		Charge->SetWorldLocation(GetMuzzleLocation(Attack.MuzzleSocket));
		Charge->SetWorldScale3D(FVector(FMath::Max(0.01f, Attack.ChargeScale * Alpha)));
	}
}

void AEnemyCharacterBase::FireAttack()
{
	UWorld* World = GetWorld();
	if (bDead || !bIsAttacking || !World || !Attacks.IsValidIndex(CurrentAttackIndex))
	{
		return;
	}
	// A copy: hitting the player can run game code that changes this enemy.
	const FEnemyAttack Attack = Attacks[CurrentAttackIndex];
	const AActor* Target = CurrentTarget.Get();
	HideCharge();
	if (!Target)
	{
		CancelAttack();
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.bDeferConstruction = true;

	FVector FireLocation = GetMuzzleLocation(Attack.MuzzleSocket);
	if (Attack.Kind == EEnemyAttackKind::Projectile)
	{
		// Aimed at where the target is now, not where it will be: moving sideways dodges it.
		const FVector Direction = (Target->GetActorLocation() - FireLocation).GetSafeNormal();
		const FTransform SpawnTransform(Direction.Rotation(), FireLocation);
		if (AEnemyProjectile* Shot = World->SpawnActor<AEnemyProjectile>(Attack.ProjectileClass, SpawnTransform, SpawnParams))
		{
			Shot->InitShot(MakeDamageInfo(Attack), Direction);
			Shot->FinishSpawning(SpawnTransform);
		}
	}
	else
	{
		// The ground under the target, so jumping doesn't lift the mark into the air.
		const FVector TargetLocation = Target->GetActorLocation();
		FHitResult Ground;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyGroundMark), false, this);
		Params.AddIgnoredActor(Target);
		const bool bFound = World->LineTraceSingleByObjectType(Ground, TargetLocation, TargetLocation - FVector(0.f, 0.f, 1000.f),
			FCollisionObjectQueryParams(ECC_WorldStatic), Params);
		FireLocation = bFound ? FVector(Ground.ImpactPoint) : TargetLocation - FVector(0.f, 0.f, Target->GetSimpleCollisionHalfHeight());

		const FTransform SpawnTransform(FireLocation);
		if (AEnemyGroundStrike* Mark = World->SpawnActor<AEnemyGroundStrike>(Attack.GroundStrikeClass, SpawnTransform, SpawnParams))
		{
			Mark->InitStrike(MakeDamageInfo(Attack), Attack.StrikeRadius, Attack.StrikeDelay);
			Mark->FinishSpawning(SpawnTransform);
		}
	}

	OnAttackFired(Attack.AttackName, FireLocation);
	GetWorldTimerManager().SetTimer(RecoverTimer, this, &AEnemyCharacterBase::FinishTimedAttack, FMath::Max(0.05f, Attack.RecoverTime), false);
}

void AEnemyCharacterBase::FinishTimedAttack()
{
	EndAttack(false);
}

void AEnemyCharacterBase::HandleAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted, int32 Serial)
{
	if (Serial == AttackSerial)
	{
		EndAttack(bInterrupted);
	}
}

void AEnemyCharacterBase::CancelAttack()
{
	if (!bIsAttacking)
	{
		return;
	}
	UAnimMontage* Montage = Attacks.IsValidIndex(CurrentAttackIndex) ? Attacks[CurrentAttackIndex].Montage.Get() : nullptr;
	EndAttack(true);
	if (Montage)
	{
		StopAnimMontage(Montage);
	}
}

void AEnemyCharacterBase::EndAttack(bool bInterrupted)
{
	if (!bIsAttacking)
	{
		return;
	}

	const FName AttackName = Attacks.IsValidIndex(CurrentAttackIndex) ? Attacks[CurrentAttackIndex].AttackName : NAME_None;

	EndHitWindow();
	bIsAttacking = false;
	CurrentAttackIndex = INDEX_NONE;
	CurrentTarget.Reset();
	HideCharge();
	if (BossFight && bInterrupted)
	{
		BossFight->HandleInterrupted();
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FireTimer);
		World->GetTimerManager().ClearTimer(RecoverTimer);
	}
	if (UEnemyAttackLimitSubsystem* Limits = UEnemyAttackLimitSubsystem::Get(this))
	{
		Limits->EndAttack(this);
	}

	OnAttackFinished.Broadcast(AttackName, bInterrupted);
}

void AEnemyCharacterBase::FinishBossPattern()
{
	EndAttack(false);
}

FDamageInfo AEnemyCharacterBase::MakeHitInfo(float Multiplier) const
{
	FDamageInfo Info;
	Info.Amount = GetAttackDamage() * Multiplier;
	Info.Instigator = const_cast<AEnemyCharacterBase*>(this);
	return Info;
}

FDamageInfo AEnemyCharacterBase::MakeDamageInfo(const FEnemyAttack& Attack) const
{
	FDamageInfo Info;
	Info.Amount = GetAttackDamage() * Attack.DamageMultiplier;
	Info.DamageResponse = Attack.DamageResponse;
	Info.Instigator = const_cast<AEnemyCharacterBase*>(this);
	return Info;
}

float AEnemyCharacterBase::GetAttackDamage() const
{
	// Includes the Difficulty percent modifier applied at spawn.
	return Stats ? Stats->GetTotal(ECharacterStatType::AttackDamage) : 1.f;
}

// ======================================================================
// Hit window
// ======================================================================

void AEnemyCharacterBase::BeginHitWindow()
{
	if (bDead || !bIsAttacking || !Attacks.IsValidIndex(CurrentAttackIndex) || !GetMesh())
	{
		return;
	}

	bHitWindowOpen = true;
	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance(); AnimInstance && Attacks[CurrentAttackIndex].Montage)
	{
		AnimInstance->Montage_SetPlayRate(Attacks[CurrentAttackIndex].Montage, CurrentPlayRate); // end of the wind-up
	}
	HitThisSwing.Reset();
	LastTraceLocation = GetMesh()->GetSocketLocation(Attacks[CurrentAttackIndex].TraceSocket);

	// Commit: stop tracking the target once the swing is live, so a well-timed dodge works.
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}

	SweepHit(LastTraceLocation, LastTraceLocation);
}

void AEnemyCharacterBase::TickHitWindow()
{
	if (!bHitWindowOpen || !Attacks.IsValidIndex(CurrentAttackIndex) || !GetMesh())
	{
		return;
	}

	const FVector Current = GetMesh()->GetSocketLocation(Attacks[CurrentAttackIndex].TraceSocket);
	SweepHit(LastTraceLocation, Current);
	LastTraceLocation = Current;
}

void AEnemyCharacterBase::EndHitWindow()
{
	bHitWindowOpen = false;
	HitThisSwing.Reset();
}

void AEnemyCharacterBase::SweepHit(const FVector& Start, const FVector& End)
{
	UWorld* World = GetWorld();
	if (!World || !Attacks.IsValidIndex(CurrentAttackIndex))
	{
		return;
	}
	const FEnemyAttack& Attack = Attacks[CurrentAttackIndex];

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyHitSweep), false, this);
	TArray<FHitResult> Hits;
	World->SweepMultiByChannel(Hits, Start, End, FQuat::Identity, AttackTraceChannel, FCollisionShape::MakeSphere(Attack.TraceRadius), Params);

#if ENABLE_DRAW_DEBUG
	if (bDrawDebugHitTrace)
	{
		DrawDebugSphere(World, End, Attack.TraceRadius, 12, FColor::Red, false, 1.f);
	}
#endif

	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();

		// No self hits, no friendly fire, one hit per actor per swing.
		if (!HitActor || HitActor == this || HitActor->IsA<AEnemyCharacterBase>() || HitThisSwing.Contains(HitActor))
		{
			continue;
		}

		UHealthComponent* TargetHealth = UHealthComponent::FindHealthComponent(HitActor);
		if (!TargetHealth || TargetHealth->IsDead())
		{
			continue;
		}
		HitThisSwing.Add(HitActor);

		const FDamageInfo DamageInfo = MakeDamageInfo(Attack);
		float FinalDamage = 0.f;
		TargetHealth->TakeDamage(DamageInfo, FinalDamage);

#if ENABLE_DRAW_DEBUG
		if (bDrawDebugHitTrace)
		{
			DrawDebugSphere(World, Hit.ImpactPoint, 20.f, 8, FColor::Green, false, 1.f);
		}
#endif
	}
}

// ======================================================================
// Death
// ======================================================================

void AEnemyCharacterBase::HandleDeath(AActor* Killer)
{
	if (bDead)
	{
		return;
	}
	bDead = true;

	// Cancel any swing in progress (fires On Attack Finished as interrupted).
	EndHitWindow();
	CancelAttack();

	GrantXP();
	GrantChampionGold();

	// Stop thinking and moving. Unpossessing stops the StateTree (AEnemyAIController::OnUnPossess).
	DetachFromControllerPendingDestroy();
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// A boss with a final blow falls to its knees instead: the Boss Cinematic component does that and hides the body at the end.
	const UBossCinematicComponent* Cinematic = FindComponentByClass<UBossCinematicComponent>();
	const bool bFinalBlow = Cinematic && Cinematic->HasFinalBlow();

	// Placeholder death: ragdoll (replace with a death montage later).
	if (USkeletalMeshComponent* MeshComp = bFinalBlow ? nullptr : GetMesh())
	{
		MeshComp->SetCollisionProfileName(RagdollProfileName);
		MeshComp->SetSimulatePhysics(true);
	}

	OnEnemyDied(Killer);

	SetLifeSpan(bFinalBlow ? Cinematic->GetFinalBlowTime() + 1.f : CorpseLifeSpan);
}

void AEnemyCharacterBase::GrantXP() const
{
	if (XPReward <= 0.f)
	{
		return;
	}

	const ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	UProgressionComponent* Progression = Player ? Player->FindComponentByClass<UProgressionComponent>() : nullptr;
	if (!Progression)
	{
		return;
	}

	const UDifficultySubsystem* Difficulty = UDifficultySubsystem::Get(this);
	const float RewardMultiplier = Difficulty ? Difficulty->GetRewardMultiplier() : 1.f;
	Progression->AddXP(XPReward * RewardMultiplier);
}
