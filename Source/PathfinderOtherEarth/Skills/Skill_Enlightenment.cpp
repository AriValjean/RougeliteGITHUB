// Skill_Enlightenment.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Enlightenment.cpp

#include "Skills/Skill_Enlightenment.h"
#include "Skills/SkillComponent.h"
#include "Items/WeaponProjectile.h"
#include "Stats/StatsManagerComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	/** Stats Manager source and Weapon Empowerment source (removed when the aura ends). */
	const FName EnlightenmentSource(TEXT("Enlightenment"));
}

USkill_Enlightenment::USkill_Enlightenment()
{
	// Lasting skill: the cooldown starts when the aura ends.
	bCooldownStartsOnEnd = true;
}

void USkill_Enlightenment::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World || !OwningComponent)
	{
		EndSkill();
		return;
	}

	// Stance: rooted, invulnerable, no weapon attacks.
	SetStanceLock(true);
	OwningComponent->AddStateTag(TAG_State_SkillInvulnerable);
	OwningComponent->AddStateTag(TAG_State_Channeling);

	PlaySkillMontage();
	OwningComponent->TrackCast(this, false);
	OnStanceStarted(StanceTime);

	if (StanceTime > 0.f)
	{
		World->GetTimerManager().SetTimer(StanceTimer, this, &USkill_Enlightenment::BeginEnlightened, StanceTime, false);
	}
	else
	{
		BeginEnlightened();
	}
}

void USkill_Enlightenment::BeginEnlightened()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!IsActive() || !Character || !World || !OwningComponent)
	{
		return;
	}

	if (OwningComponent->CurrentCast.Get() == this) OwningComponent->CurrentCast.Reset();
	// Stance over: free to move and attack again.
	SetStanceLock(false);
	OwningComponent->RemoveStateTag(TAG_State_SkillInvulnerable);
	OwningComponent->RemoveStateTag(TAG_State_Channeling);

	// +Attack Damage / +Attack Speed (both stats are multipliers on a 1.0 base, so Flat 0.3 = +30%).
	if (UStatsManagerComponent* Stats = Character->FindComponentByClass<UStatsManagerComponent>())
	{
		if (Definition.Magnitude != 0.f)
		{
			Stats->SetSourceModifier(EnlightenmentSource, ECharacterStatType::AttackDamage, EModifierMode::Flat, Definition.Magnitude);
		}
		if (Definition.SecondaryMagnitude != 0.f)
		{
			Stats->SetSourceModifier(EnlightenmentSource, ECharacterStatType::AttackSpeed, EModifierMode::Flat, Definition.SecondaryMagnitude);
		}
	}

	// Weapon changes: longer swings, chi fist M1, Armor Break on every weapon hit.
	FWeaponEmpowerment Empowerment;
	Empowerment.MeleeRangeMultiplier = FMath::Max(1.f, MeleeRangeMultiplier);
	Empowerment.RangedProjectileOverride = ChiFistProjectileClass;
	Empowerment.bArmorBreakOnHit = true;
	Empowerment.ArmorBreakDuration = ArmorBreakDuration;
	OwningComponent->SetWeaponEmpowerment(EnlightenmentSource, Empowerment);

	bEnlightened = true;
	const float AuraTime = FMath::Max(0.1f, GetModifiedValue(ESkillStat::Duration,
		Definition.EffectDuration > 0.f ? Definition.EffectDuration : 10.f));
	PlaySkillFX(ECombatFXEvent::Release, GetOwningCharacter()->GetActorLocation());
	OnEnlightenedStarted(AuraTime);

	World->GetTimerManager().SetTimer(AuraTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { EndSkill(); }), AuraTime, false);
}

void USkill_Enlightenment::SetStanceLock(bool bLock)
{
	ACharacter* Character = GetOwningCharacter();
	if (bLock)
	{
		if (bStanceLocked || !Character)
		{
			return;
		}
		bStanceLocked = true;
		if (AController* Controller = Character->GetController())
		{
			Controller->SetIgnoreMoveInput(true);
			LockedController = Controller;
		}
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement(); Movement && !Movement->IsFalling())
		{
			Movement->StopMovementImmediately();
		}
		return;
	}

	if (!bStanceLocked)
	{
		return;
	}
	bStanceLocked = false;
	if (LockedController.IsValid())
	{
		LockedController->SetIgnoreMoveInput(false);
	}
	LockedController.Reset();
}

void USkill_Enlightenment::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StanceTimer);
		World->GetTimerManager().ClearTimer(AuraTimer);
	}

	SetStanceLock(false);

	ACharacter* Character = GetOwningCharacter();
	if (OwningComponent)
	{
		OwningComponent->RemoveStateTag(TAG_State_SkillInvulnerable);
		OwningComponent->RemoveStateTag(TAG_State_Channeling);
		OwningComponent->RemoveWeaponEmpowerment(EnlightenmentSource);
	}
	if (UStatsManagerComponent* Stats = Character ? Character->FindComponentByClass<UStatsManagerComponent>() : nullptr)
	{
		Stats->RemoveSourceModifiers(EnlightenmentSource);
	}

	// Cut short during the stance: stop the stance animation.
	if (Character && !bEnlightened)
	{
		if (UAnimMontage* Stance = Definition.Montage.Get())
		{
			Character->StopAnimMontage(Stance);
		}
	}

	if (bEnlightened)
	{
		bEnlightened = false;
		OnEnlightenedEnded();
	}
}
