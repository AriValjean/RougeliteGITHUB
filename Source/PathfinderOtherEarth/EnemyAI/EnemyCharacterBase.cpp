// EnemyCharacterBase.cpp

#include "EnemyAI/EnemyCharacterBase.h"
#include "EnemyAI/EnemyAIController.h"
#include "Combat/HealthComponent.h"
#include "Combat/ProgressionComponent.h"
#include "Stats/StatsManagerComponent.h"
#include "Difficulty/DifficultySubsystem.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogEnemy, Log, All);

namespace
{
	const FName DifficultySource(TEXT("Difficulty"));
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

	if (Health)
	{
		Health->OnDeath.AddUniqueDynamic(this, &AEnemyCharacterBase::HandleDeath);
	}
	else
	{
		UE_LOG(LogEnemy, Warning, TEXT("%s has no Health Component: it can't take damage or die."), *GetName());
	}

	AttackReadyTimes.Init(0.0, Attacks.Num());
	if (Attacks.Num() == 0)
	{
		UE_LOG(LogEnemy, Warning, TEXT("%s has no Attacks set: it will chase but never attack."), *GetName());
	}

	ApplyDifficulty();
}

void AEnemyCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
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
	Stats->SetSourceModifier(DifficultySource, ECharacterStatType::MaxHealth, EModifierMode::Percent, HealthMultiplier - 1.f);
	Stats->SetSourceModifier(DifficultySource, ECharacterStatType::AttackDamage, EModifierMode::Percent, DamageMultiplier - 1.f);

	UE_LOG(LogEnemy, Log, TEXT("%s: difficulty %.2f -> health x%.2f, damage x%.2f (max health %.0f)."),
		*GetName(), Difficulty->GetDifficultyLevel(), HealthMultiplier, DamageMultiplier, Health ? Health->GetMaxHealth() : 0.f);
}

// ======================================================================
// Attacks
// ======================================================================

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

	const double Now = GetWorld()->GetTimeSeconds();
	TArray<int32> Ready;
	float TotalWeight = 0.f;

	for (int32 i = 0; i < Attacks.Num(); ++i)
	{
		const FEnemyAttack& Attack = Attacks[i];
		if (!Attack.Montage || Attack.Weight <= 0.f)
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

bool AEnemyCharacterBase::StartAttack(int32 AttackIndex)
{
	if (bDead || bIsAttacking || !Attacks.IsValidIndex(AttackIndex))
	{
		return false;
	}

	const FEnemyAttack& Attack = Attacks[AttackIndex];
	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance || !Attack.Montage)
	{
		return false;
	}

	// Attack Speed scales the montage play rate (same rule as the player's weapons).
	const float PlayRate = Stats ? FMath::Max(0.1f, Stats->GetTotal(ECharacterStatType::AttackSpeed)) : 1.f;
	if (AnimInstance->Montage_Play(Attack.Montage, PlayRate) <= 0.f)
	{
		UE_LOG(LogEnemy, Warning, TEXT("%s: montage for attack '%s' didn't play (wrong skeleton or slot?)."), *GetName(), *Attack.AttackName.ToString());
		return false;
	}

	CurrentAttackIndex = AttackIndex;
	bIsAttacking = true;

	if (AttackReadyTimes.Num() != Attacks.Num())
	{
		AttackReadyTimes.SetNumZeroed(Attacks.Num());
	}
	AttackReadyTimes[AttackIndex] = GetWorld()->GetTimeSeconds() + Attack.Cooldown;

	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &AEnemyCharacterBase::HandleAttackMontageEnded);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, Attack.Montage);
	return true;
}

void AEnemyCharacterBase::HandleAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (!bIsAttacking)
	{
		return;
	}

	const FName AttackName = Attacks.IsValidIndex(CurrentAttackIndex) ? Attacks[CurrentAttackIndex].AttackName : NAME_None;

	EndHitWindow();
	bIsAttacking = false;
	CurrentAttackIndex = INDEX_NONE;

	OnAttackFinished.Broadcast(AttackName, bInterrupted);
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

		FDamageInfo DamageInfo;
		DamageInfo.Amount = GetAttackDamage() * Attack.DamageMultiplier;
		DamageInfo.DamageResponse = Attack.DamageResponse;
		DamageInfo.Instigator = this;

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
	if (bIsAttacking)
	{
		StopAnimMontage();
	}

	GrantXP();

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

	// Placeholder death: ragdoll (replace with a death montage later).
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetCollisionProfileName(RagdollProfileName);
		MeshComp->SetSimulatePhysics(true);
	}

	OnEnemyDied(Killer);

	SetLifeSpan(CorpseLifeSpan);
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
