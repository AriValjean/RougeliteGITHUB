// StatusEffectComponent.cpp
// Drop into: Source/PathfinderOtherEarth/Combat/StatusEffectComponent.cpp

#include "Combat/StatusEffectComponent.h"
#include "Combat/InputBufferComponent.h"
#include "Items/WeaponBase.h"
#include "Skills/SkillComponent.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "Combat/StatusEffectSettings.h"
#include "Combat/HealthComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	const FName KnockbackSource(TEXT("Knockback"));
	const FName StatusSource(TEXT("StatusEffect"));   // key used on the Health component
	const FName AIPauseReason(TEXT("StatusEffect"));
}

UStatusEffectComponent::UStatusEffectComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UStatusEffectComponent* UStatusEffectComponent::FindStatusEffects(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UStatusEffectComponent>() : nullptr;
}

// ----------------------------------------------------------------------------
// Standard values (DT_StatusEffectsCPP, Project Settings > Game > Status Effects)
// ----------------------------------------------------------------------------

float UStatusEffectComponent::GetStandardStrength(EStatusEffect Effect)
{
	return UStatusEffectSettings::GetStandardMagnitude(Effect);
}

bool UStatusEffectComponent::GetEffectDefinition(EStatusEffect Effect, FStatusEffectDefinition& Definition)
{
	if (const FStatusEffectDefinition* Row = UStatusEffectSettings::FindDefinition(Effect))
	{
		Definition = *Row;
		return true;
	}
	Definition = FStatusEffectDefinition();
	return false;
}

void UStatusEffectComponent::BeginPlay()
{
	Super::BeginPlay();

	// Whatever the character starts with is its normal speed.
	if (const UCharacterMovementComponent* Movement = GetMovement())
	{
		BaseMoveSpeed = Movement->MaxWalkSpeed;
	}
	if (ACharacter* Character = GetCharacter())
	{
		Character->LandedDelegate.AddUniqueDynamic(this, &UStatusEffectComponent::HandleLanded);
	}
	if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(GetOwner()))
	{
		Health->OnDeath.AddUniqueDynamic(this, &UStatusEffectComponent::HandleOwnerDeath);
	}
}

void UStatusEffectComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ExpireTimer);
	}
	if (ACharacter* Character = GetCharacter())
	{
		Character->LandedDelegate.RemoveDynamic(this, &UStatusEffectComponent::HandleLanded);
	}
	if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(GetOwner()))
	{
		Health->OnDeath.RemoveDynamic(this, &UStatusEffectComponent::HandleOwnerDeath);
	}
	Super::EndPlay(EndPlayReason);
}

ACharacter* UStatusEffectComponent::GetCharacter() const
{
	return Cast<ACharacter>(GetOwner());
}

UCharacterMovementComponent* UStatusEffectComponent::GetMovement() const
{
	const ACharacter* Character = GetCharacter();
	return Character ? Character->GetCharacterMovement() : nullptr;
}

double UStatusEffectComponent::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

// ----------------------------------------------------------------------------
// Applying
// ----------------------------------------------------------------------------

bool UStatusEffectComponent::AddEffect(EStatusEffect Effect, FName Source, float Strength, float Duration)
{
	if (bOwnerDead || Source.IsNone() || Duration <= 0.f)
	{
		return false;
	}

	TMap<FName, FActiveEffect>& BySource = Effects.FindOrAdd(Effect);
	const bool bWasActive = HasEffect(Effect);

	// Same source: refresh the timer and keep the stronger value (never stacks past it).
	FActiveEffect& Entry = BySource.FindOrAdd(Source);
	Entry.Strength = FMath::Max(Entry.Strength, Strength);
	Entry.ExpireTime = FMath::Max(Entry.ExpireTime, Now() + Duration);

	// Hard crowd control interrupts whatever the enemy was doing, the moment it starts.
	if (!bWasActive && (Effect == EStatusEffect::Stun || Effect == EStatusEffect::Stagger))
	{
		InterruptCurrentAction(Effect == EStatusEffect::Stagger);
	}

	RefreshState();
	if (!bWasActive)
	{
		OnEffectApplied.Broadcast(Effect, Source);
	}
	OnStatusEffectsChanged.Broadcast();
	ScheduleNextExpiry();
	return true;
}

bool UStatusEffectComponent::TryStaggerInstead(EStatusEffect Blocked, FName Source)
{
	OnEffectResisted.Broadcast(Blocked, Source);
	if (bStaggerWhenImmune && !bImmuneToStagger)
	{
		AddEffect(EStatusEffect::Stagger, Source, 1.f, ImmuneStaggerDuration);
	}
	return false;
}

bool UStatusEffectComponent::ApplySlow(FName Source, float Duration)
{
	// Standard strength from DT_StatusEffectsCPP (never more than 95% so nothing is frozen by a slow).
	const float Strength = GetStandardStrength(EStatusEffect::Slow);
	if (Strength <= 0.f)
	{
		return false;
	}
	return AddEffect(EStatusEffect::Slow, Source, FMath::Clamp(Strength, 0.f, 0.95f), Duration);
}

bool UStatusEffectComponent::ApplyStun(FName Source, float Duration)
{
	if (bImmuneToStun)
	{
		return TryStaggerInstead(EStatusEffect::Stun, Source);
	}
	return AddEffect(EStatusEffect::Stun, Source, 1.f, Duration);
}

bool UStatusEffectComponent::ApplyRoot(FName Source, float Duration)
{
	if (bImmuneToRoot)
	{
		OnEffectResisted.Broadcast(EStatusEffect::Root, Source);
		return false;
	}
	return AddEffect(EStatusEffect::Root, Source, 1.f, Duration);
}

bool UStatusEffectComponent::ApplyStagger(FName Source, float Duration)
{
	if (bImmuneToStagger)
	{
		OnEffectResisted.Broadcast(EStatusEffect::Stagger, Source);
		return false;
	}
	return AddEffect(EStatusEffect::Stagger, Source, 1.f, Duration);
}

bool UStatusEffectComponent::ApplyTaunt(FName Source, AActor* Taunter, float Duration)
{
	if (!Taunter)
	{
		return false;
	}
	if (bImmuneToTaunt)
	{
		OnEffectResisted.Broadcast(EStatusEffect::Taunt, Source);
		return false;
	}
	TauntTarget = Taunter;   // latest taunter wins
	return AddEffect(EStatusEffect::Taunt, Source, 1.f, Duration);
}

bool UStatusEffectComponent::ApplyArmorBreak(FName Source, float Duration)
{
	const float Percent = GetStandardStrength(EStatusEffect::ArmorBreak);
	if (Percent <= 0.f)
	{
		return false;
	}
	return AddEffect(EStatusEffect::ArmorBreak, Source, FMath::Clamp(Percent, 0.f, 1.f), Duration);
}

bool UStatusEffectComponent::ApplyWeaken(FName Source, float Duration)
{
	const float Percent = GetStandardStrength(EStatusEffect::Weaken);
	if (Percent <= 0.f)
	{
		return false;
	}
	return AddEffect(EStatusEffect::Weaken, Source, FMath::Clamp(Percent, 0.f, 1.f), Duration);
}

bool UStatusEffectComponent::ApplyKnockback(FVector FromLocation, float Force, float Lift)
{
	ACharacter* Character = GetCharacter();
	if (!Character || bOwnerDead || (Force <= 0.f && Lift <= 0.f))
	{
		return false;
	}
	if (bImmuneToDisplacement)
	{
		return TryStaggerInstead(EStatusEffect::Stun, KnockbackSource);
	}

	FVector Away = Character->GetActorLocation() - FromLocation;
	Away.Z = 0.f;
	Away = Away.GetSafeNormal();
	if (Away.IsNearlyZero())
	{
		Away = -Character->GetActorForwardVector();
	}

	// Stunned while flying; Handle Landed shortens it to a short beat after touching down.
	AddEffect(EStatusEffect::Stun, KnockbackSource, 1.f, MaxAirStun);

	// Replace the current velocity entirely so every knockback feels the same.
	Character->LaunchCharacter(Away * Force + FVector(0.f, 0.f, Lift), true, true);
	return true;
}

void UStatusEffectComponent::HandleLanded(const FHitResult& Hit)
{
	TMap<FName, FActiveEffect>* Stuns = Effects.Find(EStatusEffect::Stun);
	FActiveEffect* KnockbackStun = Stuns ? Stuns->Find(KnockbackSource) : nullptr;
	if (!KnockbackStun)
	{
		return;
	}

	// Landed: stay down for a short beat, then the AI resumes.
	KnockbackStun->ExpireTime = FMath::Min(KnockbackStun->ExpireTime, Now() + KnockbackLandingStun);
	ScheduleNextExpiry();
}

void UStatusEffectComponent::RemoveEffect(EStatusEffect Effect, FName Source)
{
	TMap<FName, FActiveEffect>* BySource = Effects.Find(Effect);
	if (!BySource || BySource->Remove(Source) == 0)
	{
		return;
	}
	RefreshState();
	if (!HasEffect(Effect))
	{
		OnEffectEnded.Broadcast(Effect, Source);
	}
	OnStatusEffectsChanged.Broadcast();
	ScheduleNextExpiry();
}

void UStatusEffectComponent::ClearAllEffects()
{
	if (Effects.Num() == 0)
	{
		return;
	}
	Effects.Reset();
	RefreshState();
	OnStatusEffectsChanged.Broadcast();
	ScheduleNextExpiry();
}

void UStatusEffectComponent::HandleOwnerDeath(AActor* Killer)
{
	// Dead: drop every effect but leave the AI alone (the death logic owns it now).
	bOwnerDead = true;
	bAIPaused = false;
	ClearAllEffects();
}

// ----------------------------------------------------------------------------
// Queries
// ----------------------------------------------------------------------------

bool UStatusEffectComponent::HasEffect(EStatusEffect Effect) const
{
	const TMap<FName, FActiveEffect>* BySource = Effects.Find(Effect);
	return BySource && BySource->Num() > 0;
}

float UStatusEffectComponent::GetEffectStrength(EStatusEffect Effect) const
{
	float Strongest = 0.f;
	if (const TMap<FName, FActiveEffect>* BySource = Effects.Find(Effect))
	{
		for (const TPair<FName, FActiveEffect>& Pair : *BySource)
		{
			Strongest = FMath::Max(Strongest, Pair.Value.Strength);
		}
	}
	return Strongest;
}

bool UStatusEffectComponent::IsIncapacitated() const
{
	return HasEffect(EStatusEffect::Stun) || HasEffect(EStatusEffect::Stagger);
}

float UStatusEffectComponent::GetMoveSpeedMultiplier() const
{
	if (IsIncapacitated() || HasEffect(EStatusEffect::Root))
	{
		return 0.f;
	}
	return 1.f - GetEffectStrength(EStatusEffect::Slow);
}

// ----------------------------------------------------------------------------
// Derived state
// ----------------------------------------------------------------------------

void UStatusEffectComponent::RefreshState()
{
	// Movement.
	if (UCharacterMovementComponent* Movement = GetMovement())
	{
		Movement->MaxWalkSpeed = BaseMoveSpeed * GetMoveSpeedMultiplier();
	}
	if (HasEffect(EStatusEffect::Root) || IsIncapacitated())
	{
		if (AAIController* AI = Cast<AAIController>(GetCharacter() ? GetCharacter()->GetController() : nullptr))
		{
			AI->StopMovement();
		}
	}

	// AI paused while stunned / staggered.
	if (!bOwnerDead)
	{
		SetAIPaused(IsIncapacitated());
	}

	// Armor Break / Weaken live on the Health component as one combined "StatusEffect" entry.
	if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(GetOwner()))
	{
		const float ArmorBreak = GetEffectStrength(EStatusEffect::ArmorBreak);
		const float Weaken = GetEffectStrength(EStatusEffect::Weaken);
		if (ArmorBreak > 0.f) { Health->SetDefenseReduction(StatusSource, ArmorBreak); }
		else { Health->RemoveDefenseReduction(StatusSource); }
		if (Weaken > 0.f) { Health->SetHealingReduction(StatusSource, Weaken); }
		else { Health->RemoveHealingReduction(StatusSource); }
	}

	// Taunt.
	SetTauntActive(HasEffect(EStatusEffect::Taunt) && TauntTarget.IsValid());
}

void UStatusEffectComponent::SetAIPaused(bool bPause)
{
	if (bPause == bAIPaused)
	{
		return;
	}
	bAIPaused = bPause;

	AAIController* AI = Cast<AAIController>(GetCharacter() ? GetCharacter()->GetController() : nullptr);
	UBrainComponent* Brain = AI ? AI->GetBrainComponent() : nullptr;
	if (!Brain)
	{
		return;
	}
	if (bPause)
	{
		AI->StopMovement();
		Brain->PauseLogic(AIPauseReason.ToString());
	}
	else
	{
		Brain->ResumeLogic(AIPauseReason.ToString());
	}
}

void UStatusEffectComponent::InterruptCurrentAction(bool bPlayStagger)
{
	ACharacter* Character = GetCharacter();
	if (!Character)
	{
		return;
	}
	// Enemy attacks can also run on timers (shots, ground marks), which stopping the montage wouldn't cancel.
	if (AEnemyCharacterBase* Enemy = Cast<AEnemyCharacterBase>(Character))
	{
		Enemy->CancelAttack();
	}
	if (Character->IsPlayerControlled())
	{
		if (auto* Buffer = UInputBufferComponent::FindInputBuffer(Character)) Buffer->ClearBuffer();
		if (auto* Weapon = AWeaponBase::FindWeaponOn(Character)) Weapon->CancelCombatAttack();
		if (auto* Skills = Character->FindComponentByClass<USkillComponent>()) Skills->InterruptSkills();
	}
	// Cancels a wind-up / attack montage mid-swing.
	Character->StopAnimMontage();
	if (bPlayStagger && StaggerMontage)
	{
		const float Result = Character->PlayAnimMontage(StaggerMontage);
		if (Character->IsA<AEnemyCharacterBase>() && Result <= 0.f)
		{
			UE_LOG(LogTemp, Warning, TEXT("%s rejected stagger %s"), *Character->GetName(), *GetNameSafe(StaggerMontage));
		}
	}
}

void UStatusEffectComponent::SetTauntActive(bool bActive)
{
	AAIController* AI = Cast<AAIController>(GetCharacter() ? GetCharacter()->GetController() : nullptr);
	UBlackboardComponent* Blackboard = AI ? AI->GetBlackboardComponent() : nullptr;
	if (TauntTargetKey.IsNone() || !Blackboard)
	{
		// No blackboard key: taunt is only a state (Get Taunt Target) the behavior tree can read.
		if (!bActive)
		{
			TauntTarget.Reset();
		}
		bTauntApplied = bActive;
		return;
	}

	if (bActive)
	{
		if (!bTauntApplied)
		{
			PreTauntTarget = Blackboard->GetValueAsObject(TauntTargetKey);
		}
		Blackboard->SetValueAsObject(TauntTargetKey, TauntTarget.Get());
	}
	else if (bTauntApplied)
	{
		Blackboard->SetValueAsObject(TauntTargetKey, PreTauntTarget.Get());
		PreTauntTarget.Reset();
		TauntTarget.Reset();
	}
	bTauntApplied = bActive;
}

// ----------------------------------------------------------------------------
// Expiry
// ----------------------------------------------------------------------------

void UStatusEffectComponent::PurgeExpired()
{
	const double Time = Now();
	TArray<TPair<EStatusEffect, FName>> Ended;

	for (TPair<EStatusEffect, TMap<FName, FActiveEffect>>& Pair : Effects)
	{
		for (auto It = Pair.Value.CreateIterator(); It; ++It)
		{
			if (It.Value().ExpireTime <= Time)
			{
				Ended.Add(TPair<EStatusEffect, FName>(Pair.Key, It.Key()));
				It.RemoveCurrent();
			}
		}
	}

	if (Ended.Num() > 0)
	{
		RefreshState();
		for (const TPair<EStatusEffect, FName>& End : Ended)
		{
			if (!HasEffect(End.Key))
			{
				OnEffectEnded.Broadcast(End.Key, End.Value);
			}
		}
		OnStatusEffectsChanged.Broadcast();
	}
	ScheduleNextExpiry();
}

void UStatusEffectComponent::ScheduleNextExpiry()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	double Earliest = TNumericLimits<double>::Max();
	for (const TPair<EStatusEffect, TMap<FName, FActiveEffect>>& Pair : Effects)
	{
		for (const TPair<FName, FActiveEffect>& Entry : Pair.Value)
		{
			Earliest = FMath::Min(Earliest, Entry.Value.ExpireTime);
		}
	}

	if (Earliest == TNumericLimits<double>::Max())
	{
		World->GetTimerManager().ClearTimer(ExpireTimer);
		return;
	}

	const float Delay = FMath::Max(0.01f, static_cast<float>(Earliest - Now()));
	World->GetTimerManager().SetTimer(ExpireTimer, this, &UStatusEffectComponent::PurgeExpired, Delay, false);
}

// ----------------------------------------------------------------------------
// Movement speed
// ----------------------------------------------------------------------------

void UStatusEffectComponent::SetBaseMoveSpeed(float NewBaseSpeed)
{
	BaseMoveSpeed = FMath::Max(0.f, NewBaseSpeed);
	RefreshState();
}
