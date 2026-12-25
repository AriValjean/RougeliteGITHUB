// AccessoryEffects_Hit.cpp
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffects_Hit.cpp

#include "Accessory/AccessoryEffects_Hit.h"

#include "Combat/HealthComponent.h"
#include "GameFramework/Actor.h"

void UAccessoryEffect_CritFrenzy::NativeOnHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage)
{
	if (!Hit.bIsCritical)
	{
		return;
	}
	const FAccessoryData& Row = GetRow();
	Stacks = FMath::Min(Stacks + 1, FMath::Max(1, Row.Count));
	FStatModifier Speed;
	Speed.StatType = ECharacterStatType::AttackSpeed;
	Speed.Mode = EModifierMode::Percent;
	Speed.BaseValue = GetAmount() * Stacks;
	StartTimedStats({ Speed }, Row.Duration);
}

void UAccessoryEffect_CritFrenzy::NativeOnTimedStatsEnded()
{
	Stacks = 0;
}

// ----------------------------------------------------------------------------
// Stubborn Heart Choker
// ----------------------------------------------------------------------------

void UAccessoryEffect_HurtBarrier::NativeOnAcquired()
{
	if (UHealthComponent* Health = GetHealth())
	{
		Health->OnDamaged.AddUniqueDynamic(this, &UAccessoryEffect_HurtBarrier::HandleDamaged);
	}
}

void UAccessoryEffect_HurtBarrier::HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage)
{
	UHealthComponent* Health = GetHealth();
	const bool bAlive = Health && !Health->IsDead() && Health->GetCurrentHealth() > 0.f;
	if (bAlive && FinalDamage > Health->GetMaxHealth() * GetRow().Threshold && TryStartCooldown())
	{
		Health->AddBarrier(Health->GetMaxHealth() * GetAmount());
		PlayTrigger(Health->GetOwner()->GetActorLocation());
	}
}

// ----------------------------------------------------------------------------
// Oculus of Ruin, Thalvorn's Sigil
// Both use the hit's damage BEFORE Defense: the enemies hit apply their own.
// ----------------------------------------------------------------------------

void UAccessoryEffect_WeaponExplosion::NativeOnHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage)
{
	const bool bWeapon = Hit.Source == EHitSource::WeaponMelee || Hit.Source == EHitSource::WeaponRanged;
	if (!bWeapon || !Target || !TryStartCooldown())
	{
		return;
	}
	const FVector Center = Target->GetActorLocation();
	PlayTrigger(Center);
	for (AActor* Enemy : FindEnemies(Center, GetRow().Radius))
	{
		DealDamage(Enemy, Hit.Amount * GetAmount());
	}
}

void UAccessoryEffect_ChainLightning::NativeOnHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage)
{
	if (Hit.Source != EHitSource::WeaponMelee || !Target || !TryStartCooldown())
	{
		return;
	}
	const FAccessoryData& Row = GetRow();
	TArray<AActor*> Struck = { Target };
	for (int32 Jump = 0; Jump < Row.Count; ++Jump)
	{
		AActor* Next = nullptr;
		for (AActor* Enemy : FindEnemies(Struck.Last()->GetActorLocation(), Row.Radius))
		{
			if (!Struck.Contains(Enemy))
			{
				Next = Enemy;
				break;
			}
		}
		if (!Next)
		{
			return;
		}
		Struck.Add(Next);
		PlayTrigger(Next->GetActorLocation());
		DealDamage(Next, Hit.Amount * GetAmount());
	}
}
