// Skill_BloodCleave.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_BloodCleave.cpp

#include "Skills/Skill_BloodCleave.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"

void USkill_BloodCleave::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World)
	{
		EndSkill();
		return;
	}

	// (The Health Cost was already paid by the Skill Component when the skill was cast.)
	const FVector Center = Character->GetActorLocation();
	const float CleaveRadius = FMath::Max(1.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BloodCleave), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(CleaveRadius), Params);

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

		// Apply Skill Damage also heals the Dark Knight (row Heal Per Hit) for every enemy it damages.
		float FinalDamage = 0.f;
		bool bCrit = false;
		if (BaseDamage > 0.f)
		{
			ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
				EDamageResponse::DefaultReaction, FinalDamage, bCrit);
		}
		OnCleaveHit(Target, FinalDamage, bCrit);
	}

	PlaySkillMontage();
	OnCleave(Center, CleaveRadius, Hit.Num());
	EndSkill();
}
