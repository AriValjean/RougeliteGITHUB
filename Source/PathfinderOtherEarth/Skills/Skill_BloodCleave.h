// Skill_BloodCleave.h
// Dark Knight Basic: a 360° sweep around the Dark Knight, paid for in blood.
//   - Costs Health Cost of CURRENT health on cast (row; never kills, stops at 1 HP).
//   - Every enemy within Radius takes Damage (no stagger).
//   - Every enemy hit heals Heal Per Hit of MAX health (row). Uncapped: more enemies = more healing.
//
// DT_SkillsCPP row (Basic_Darkknight):
//   Cooldown, Damage, Attack Damage Scaling, Can Crit, Montage (sweep animation, optional)
//   Radius        : sweep size (cm). Radius skill modifiers apply
//   Health Cost   : 0.08 = 8% of current health
//   Heal Per Hit  : 0.05 = 5% of max health per enemy hit
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_BloodCleave.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_BloodCleave.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_BloodCleave : public USkillBase
{
	GENERATED_BODY()

public:
	virtual void ActivateSkill_Implementation() override;

protected:
	/** The sweep happened (slash arc FX / sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Blood Cleave")
	void OnCleave(FVector Location, float CleaveRadius, int32 EnemiesHit);

	/** One enemy caught by the sweep. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Blood Cleave")
	void OnCleaveHit(AActor* HitActor, float FinalDamage, bool bWasCritical);
};
