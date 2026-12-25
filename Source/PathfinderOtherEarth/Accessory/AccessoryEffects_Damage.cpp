// AccessoryEffects_Damage.cpp
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffects_Damage.cpp

#include "Accessory/AccessoryEffects_Damage.h"

#include "Combat/HealthComponent.h"
#include "GameFramework/Actor.h"
#include "Skills/SkillComponent.h"

float UAccessoryEffect_HealthyTarget::GetDamageBonus(const FDamageInfo& Hit, const AActor* Target) const
{
	const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
	return Health && Health->GetHealthPercent() > GetRow().Threshold ? GetAmount() : 0.f;
}

float UAccessoryEffect_WoundedTarget::GetDamageBonus(const FDamageInfo& Hit, const AActor* Target) const
{
	const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
	return Health && Health->GetHealthPercent() < GetRow().Threshold ? GetAmount() : 0.f;
}

float UAccessoryEffect_CloseRange::GetDamageBonus(const FDamageInfo& Hit, const AActor* Target) const
{
	const AActor* Owner = GetOwningActor();
	if (!Owner || !Target)
	{
		return 0.f;
	}
	// To the edge of the enemy, or standing right next to a big boss wouldn't count.
	float TargetRadius = 0.f;
	float TargetHalfHeight = 0.f;
	Target->GetSimpleCollisionCylinder(TargetRadius, TargetHalfHeight);
	const double Distance = FVector::Dist2D(Owner->GetActorLocation(), Target->GetActorLocation()) - TargetRadius;
	return Distance <= GetRow().Radius ? GetAmount() : 0.f;
}

// ----------------------------------------------------------------------------
// Duelist's Grips
// ----------------------------------------------------------------------------

float UAccessoryEffect_Weave::GetDamageBonus(const FDamageInfo& Hit, const AActor* Target) const
{
	const bool bReady = (Hit.Source == EHitSource::WeaponMelee && Now() <= MeleeReadyUntil)
		|| (Hit.Source == EHitSource::WeaponRanged && Now() <= RangedReadyUntil);
	return bReady ? GetAmount() : 0.f;
}

void UAccessoryEffect_Weave::NativeOnHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage)
{
	// Uses up this side's bonus and readies the other side.
	if (Hit.Source == EHitSource::WeaponMelee)
	{
		MeleeReadyUntil = -1.0;
		RangedReadyUntil = Now() + GetRow().Duration;
	}
	else if (Hit.Source == EHitSource::WeaponRanged)
	{
		RangedReadyUntil = -1.0;
		MeleeReadyUntil = Now() + GetRow().Duration;
	}
}

// ----------------------------------------------------------------------------
// Echoing Bracer
// ----------------------------------------------------------------------------

void UAccessoryEffect_AfterSkill::NativeOnAcquired()
{
	if (USkillComponent* Skills = GetSkills())
	{
		Skills->OnSkillActivated.AddUniqueDynamic(this, &UAccessoryEffect_AfterSkill::HandleSkillActivated);
	}
}

void UAccessoryEffect_AfterSkill::HandleSkillActivated(ESkillSlot Slot)
{
	HitsLeft = GetRow().Count;
	ReadyUntil = Now() + GetRow().Duration;
}

float UAccessoryEffect_AfterSkill::GetDamageBonus(const FDamageInfo& Hit, const AActor* Target) const
{
	const bool bWeapon = Hit.Source == EHitSource::WeaponMelee || Hit.Source == EHitSource::WeaponRanged;
	return bWeapon && HitsLeft > 0 && Now() <= ReadyUntil ? GetAmount() : 0.f;
}

void UAccessoryEffect_AfterSkill::NativeOnHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage)
{
	if (Hit.Source == EHitSource::WeaponMelee || Hit.Source == EHitSource::WeaponRanged)
	{
		HitsLeft = FMath::Max(0, HitsLeft - 1);
	}
}

// ----------------------------------------------------------------------------
// Glass Pact
// ----------------------------------------------------------------------------

float UAccessoryEffect_DamageMultiplier::GetDamageMultiplier(const FDamageInfo& Hit, const AActor* Target) const
{
	return FMath::Max(0.f, 1.f + GetAmount());
}
