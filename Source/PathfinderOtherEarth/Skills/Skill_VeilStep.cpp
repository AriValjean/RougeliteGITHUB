// Skill_VeilStep.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_VeilStep.cpp

#include "Skills/Skill_VeilStep.h"
#include "Skills/SkillComponent.h"

void USkill_VeilStep::ActivateSkill_Implementation()
{
	Super::ActivateSkill_Implementation();

	// The dash may have failed to start (it ends itself right away): no stealth then.
	if (IsActive())
	{
		GrantStealth(Definition.EffectDuration);
	}
}

void USkill_VeilStep::GrantStealth(float Duration)
{
	if (OwningComponent && Duration > 0.f)
	{
		OwningComponent->EnterStealth(Duration, StealthStatBonuses);
	}
}
