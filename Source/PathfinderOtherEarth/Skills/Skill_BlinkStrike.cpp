// Skill_BlinkStrike.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_BlinkStrike.cpp

#include "Skills/Skill_BlinkStrike.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"

void USkill_BlinkStrike::NativeOnBlinkArrived(const FVector& ToLocation)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float ShockwaveRadius = FMath::Max(1.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BlinkStrikeShockwave), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, ToLocation, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(ShockwaveRadius), Params);

	TArray<AActor*> Hit;
	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!IsValidEnemy(Target) || Hit.Contains(Target))
		{
			continue;
		}
		Hit.Add(Target);

		float FinalDamage = 0.f;
		bool bCrit = false;
		if (BaseDamage > 0.f)
		{
			ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
				EDamageResponse::DefaultReaction, FinalDamage, bCrit);
		}

		// Knocked away from the landing spot (elites / bosses resist on their own Status Effect component).
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
		if (KnockbackForce > 0.f && Health && !Health->IsDead())
		{
			if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target))
			{
				Status->ApplyKnockback(ToLocation, KnockbackForce, KnockbackLift);
			}
		}

		OnShockwaveHit(Target, FinalDamage, bCrit);
	}

	OnShockwave(ToLocation, ShockwaveRadius, Hit.Num());
}
