// AccessoryEffects_Dash.cpp
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffects_Dash.cpp

#include "Accessory/AccessoryEffects_Dash.h"

#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Items/WeaponBase.h"
#include "Items/WeaponManagerComponent.h"
#include "Skills/SkillComponent.h"
#include "Skills/Skill_Blink.h"
#include "Stats/StatsManagerComponent.h"

void UAccessoryEffect_DashBase::NativeOnAcquired()
{
	if (USkillComponent* Skills = GetSkills())
	{
		Skills->OnSkillActivated.AddUniqueDynamic(this, &UAccessoryEffect_DashBase::HandleSkillActivated);
	}
}

void UAccessoryEffect_DashBase::HandleSkillActivated(ESkillSlot Slot)
{
	UWorld* World = GetWorld();
	const AActor* Owner = GetOwningActor();
	if (Slot != ESkillSlot::Dash || !World || !Owner)
	{
		return;
	}
	DashStart = Owner->GetActorLocation();
	NativeOnDashStarted();
	World->GetTimerManager().SetTimer(DashTimer, this, &UAccessoryEffect_DashBase::CheckDashEnded, 0.05f, true);
}

void UAccessoryEffect_DashBase::CheckDashEnded()
{
	if (IsDashing())
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DashTimer);
	}
	const AActor* Owner = GetOwningActor();
	const USkillComponent* Skills = GetSkills();
	if (!Owner || !Skills)
	{
		return;
	}
	const bool bWentNowhere = FVector::Dist(DashStart, Owner->GetActorLocation()) < 50.0;
	if (bWentNowhere && Cast<USkill_Blink>(Skills->GetSkill(ESkillSlot::Dash)))
	{
		return;
	}
	NativeOnDashEnded();
}

void UAccessoryEffect_DashSpeed::NativeOnDashEnded()
{
	const FAccessoryData& Row = GetRow();
	FStatModifier Speed;
	Speed.StatType = ECharacterStatType::MovementSpeed;
	Speed.Mode = EModifierMode::Percent;
	Speed.BaseValue = Row.Magnitude;
	StartTimedStats({ Speed }, Row.Duration + Row.DurationPerStack * FMath::Max(0, GetStackCount() - 1));
}

// ----------------------------------------------------------------------------
// Hairsbreadth Anklet
// ----------------------------------------------------------------------------

void UAccessoryEffect_DashDodge::NativeOnAcquired()
{
	Super::NativeOnAcquired();
	if (UHealthComponent* Health = GetHealth())
	{
		Health->OnDamageBlocked.AddUniqueDynamic(this, &UAccessoryEffect_DashDodge::HandleDamageBlocked);
	}
}

void UAccessoryEffect_DashDodge::NativeOnDashStarted()
{
	LastDashTime = Now();
}

void UAccessoryEffect_DashDodge::HandleDamageBlocked(const FDamageInfo& DamageInfo, float BlockedDamage)
{
	// Only the dash's own invincibility: not Divine Shield, not the moment after a revive. Blink is over before its invincibility is.
	USkillComponent* Skills = GetSkills();
	const UHealthComponent* Health = GetHealth();
	const bool bDash = IsDashing() || Now() - LastDashTime < 1.5;
	if (!Skills || !Health || Health->IsInvincible() || !bDash || !Skills->HasStateTag(TAG_State_Invincible) || !TryStartCooldown())
	{
		return;
	}
	Skills->GrantGuaranteedCrit(GetRow().Duration);
	Skills->ReduceCooldown(ESkillSlot::Dash, GetAmount());
	PlayTrigger(Health->GetOwner()->GetActorLocation());
}

// ----------------------------------------------------------------------------
// Thrice-Struck Bell
// ----------------------------------------------------------------------------

void UAccessoryEffect_DashShockwave::NativeOnDashEnded()
{
	const FAccessoryData& Row = GetRow();
	if (Row.Count <= 0 || ++Dashes < Row.Count)
	{
		return;
	}
	Dashes = 0;

	const AActor* Owner = GetOwningActor();
	const UWeaponManagerComponent* Weapons = Owner->FindComponentByClass<UWeaponManagerComponent>();
	const AWeaponBase* Weapon = Weapons ? Weapons->GetEquippedWeapon() : nullptr;
	const UStatsManagerComponent* Stats = GetStats();
	if (!Weapon || !Stats)
	{
		return;
	}
	const FVector Center = Owner->GetActorLocation();
	const float Damage = Weapon->GetSlotDamage(/*bMelee*/ true) * Stats->GetTotal(ECharacterStatType::AttackDamage) * GetAmount();
	PlayTrigger(Center);
	for (AActor* Enemy : FindEnemies(Center, Row.Radius))
	{
		DealDamage(Enemy, Damage);
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Enemy);
		UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Enemy);
		if (Status && Health && !Health->IsDead() && Row.SecondMagnitude > 0.f)
		{
			Status->ApplyKnockback(Center, Row.SecondMagnitude, Row.SecondMagnitude * 0.25f);
		}
	}
}
