// Skill_Quickdraw.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Quickdraw.cpp

#include "Skills/Skill_Quickdraw.h"
#include "Skills/Skill_MarksmansShot.h"
#include "Skills/SkillComponent.h"

void USkill_Quickdraw::ActivateSkill_Implementation()
{
	Super::ActivateSkill_Implementation();

	// The dash may have failed to start (it ends itself right away): nothing then.
	if (!IsActive() || !OwningComponent)
	{
		return;
	}

	// Cut the Basic's cooldown (does nothing if it's already ready).
	if (Definition.Magnitude > 0.f)
	{
		OwningComponent->ReduceCooldown(ESkillSlot::Basic, Definition.Magnitude);
	}

	// Prime Marksman's Shot.
	bool bPrimed = false;
	if (USkill_MarksmansShot* Shot = Cast<USkill_MarksmansShot>(OwningComponent->GetSkill(ESkillSlot::Basic)))
	{
		if (Definition.EffectDuration > 0.f)
		{
			Shot->Prime(Definition.EffectDuration);
			bPrimed = true;
		}
	}

	OnQuickdraw(bPrimed);
}
