// Skill_ChiWave.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_ChiWave.cpp

#include "Skills/Skill_ChiWave.h"
#include "Skills/SkillComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"

void USkill_ChiWave::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World)
	{
		EndSkill();
		return;
	}

	const float WaveLength = FMath::Max(50.f, Definition.Range);
	const float HalfWidth = FMath::Max(10.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));

	// Flat direction toward the crosshair (the wave travels along the ground).
	const FVector Start = Character->GetActorLocation();
	FVector Direction = GetCrosshairAimPoint(WaveLength * 4.f) - Start;
	Direction.Z = 0.f;
	Direction = Direction.GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		Direction = Character->GetActorForwardVector().GetSafeNormal2D();
	}
	Character->SetActorRotation(FRotator(0.f, Direction.Rotation().Yaw, 0.f));

	// Rectangle in front of the Monk.
	const FVector Center = Start + Direction * (WaveLength * 0.5f);
	const FQuat Rotation = Direction.ToOrientationQuat();
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChiWave), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, Center, Rotation, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeBox(FVector(WaveLength * 0.5f, HalfWidth, WaveHeight)), Params);

	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
	TArray<AActor*> Hit;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!IsValidEnemy(Target) || Hit.Contains(Target) || !HasLineOfSight(Start, Target))
		{
			continue;
		}
		Hit.Add(Target);

		// Damage (Heal Per Hit on the row heals the Monk for every enemy damaged).
		float FinalDamage = 0.f;
		bool bCrit = false;
		if (BaseDamage > 0.f)
		{
			ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
				EDamageResponse::Knockback, FinalDamage, bCrit);
		}

		// Push away from the Monk (displacement-immune enemies resist).
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
		if (KnockbackForce > 0.f && Health && !Health->IsDead())
		{
			if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target))
			{
				Status->ApplyKnockback(Start, KnockbackForce, KnockbackLift);
			}
		}

		OnChiWaveHit(Target, FinalDamage, bCrit);
	}

	PlaySkillMontage();
	PlaySkillFX(ECombatFXEvent::Release, Start);
	OnChiWave(Start, Direction, WaveLength, HalfWidth);

	// Instant skill.
	EndSkill();
}
