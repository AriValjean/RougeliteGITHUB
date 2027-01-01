// Skill_DivineShield.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_DivineShield.cpp

#include "Skills/Skill_DivineShield.h"
#include "Skills/SkillComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/DamageDebug.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"

USkill_DivineShield::USkill_DivineShield()
{
	// Lasting skill: the cooldown starts when the shield ends.
	bCooldownStartsOnEnd = true;
}

void USkill_DivineShield::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World || !OwningComponent)
	{
		EndSkill();
		return;
	}

	StoredDamage = 0.f;
	OwningComponent->AddStateTag(TAG_State_DivineShield);

	// Record every hit the shield blocks.
	if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(Character))
	{
		Health->OnDamageBlocked.AddUniqueDynamic(this, &USkill_DivineShield::HandleDamageBlocked);
		BoundHealth = Health;
	}

	const float ShieldSeconds = FMath::Max(0.1f, GetModifiedValue(ESkillStat::Duration, Definition.EffectDuration));
	World->GetTimerManager().SetTimer(ShieldTimer, this, &USkill_DivineShield::Explode, ShieldSeconds, false);

	PlaySkillMontage();
	OnShieldStarted(ShieldSeconds);
}

void USkill_DivineShield::HandleDamageBlocked(const FDamageInfo& DamageInfo, float BlockedDamage)
{
	if (!IsActive() || BlockedDamage <= 0.f)
	{
		return;
	}
	StoredDamage += BlockedDamage;
	OnDamageAbsorbed(BlockedDamage, StoredDamage);
}

void USkill_DivineShield::Explode()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!IsActive() || !Character || !World)
	{
		return;
	}

	// Flat part uses the normal skill rules (Attack Damage, variance, crit); the blocked part is added on top.
	bool bCrit = false;
	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
	const float FlatPart = BaseDamage > 0.f ? ComputeSkillDamage(BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit, bCrit) : 0.f;
	const float BlockedPart = StoredDamage * FMath::Max(0.f, Definition.Magnitude);
	const float ExplosionDamage = FlatPart + BlockedPart;

	if (PathfinderDamageDebug::IsEnabled())
	{
		PathfinderDamageDebug::Print(FString::Printf(
			TEXT("[Skill] Divine Shield: flat %.1f + blocked %.1f x %.2f (= %.1f) = %.1f before Defense"),
			FlatPart, StoredDamage, Definition.Magnitude, BlockedPart, ExplosionDamage), FColor::Yellow);
	}

	const FVector Center = Character->GetActorLocation();
	const float ExplosionRadius = FMath::Max(1.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DivineShieldExplosion), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(ExplosionRadius), Params);

	TArray<AActor*> Hit;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!IsValidEnemy(Target) || Hit.Contains(Target))
		{
			continue;
		}
		Hit.Add(Target);

		UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
		if (!Health || ExplosionDamage <= 0.f)
		{
			continue;
		}
		// One normal hit per enemy, so their Defense applies once.
		FDamageInfo Info;
		Info.Amount = ExplosionDamage;
		Info.bIsCritical = bCrit;
		Info.DamageResponse = EDamageResponse::DefaultReaction;
		Info.Source = EHitSource::Skill;
		Info.Instigator = Character;
		float FinalDamage = 0.f;
		if (Health->TakeDamage(Info, FinalDamage))
		{
			PlaySkillFX(ECombatFXEvent::Impact, Target->GetActorLocation());
			OnExplosionHit(Target, FinalDamage, bCrit);
		}
	}

	PlaySkillFX(ECombatFXEvent::Release, Center);
	OnShieldExploded(Center, ExplosionDamage, ExplosionRadius, Hit.Num());
	EndSkill();
}

void USkill_DivineShield::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ShieldTimer);
	}
	if (OwningComponent)
	{
		OwningComponent->RemoveStateTag(TAG_State_DivineShield);
	}
	if (UHealthComponent* Health = BoundHealth.Get())
	{
		Health->OnDamageBlocked.RemoveDynamic(this, &USkill_DivineShield::HandleDamageBlocked);
	}
	BoundHealth.Reset();
	StoredDamage = 0.f;
}
