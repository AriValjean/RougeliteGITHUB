// Skill_VeilStep.h
// Assassin Dash: Shadowstep, then stealth. A Skill_Dash child, so every dash setting (distance, direction,
// side input...) works the same; make the Blueprint by duplicating BP_Skill_Dash_Rogue and reparenting it.
//   - After the dash, the player is stealthed for Effect Duration seconds (DT row). Enemies lose them.
//   - Stealth Stat Bonuses (Class Defaults) apply while stealthed, e.g. Move Speed / Percent / 0.2.
//   - M1 / M2 or a Basic / Ultimate breaks stealth; the first weapon hit is then a guaranteed crit
//     (handled by the Skill Component, see SkillComponent.h).
// Execution kills call Grant Stealth on this skill, so they use the same bonuses.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_VeilStep.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/Skill_Dash.h"
#include "Skills/SubclassTypes.h"   // brings in FStatModifier (same include SkillComponent.h uses)
#include "Skill_VeilStep.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_VeilStep : public USkill_Dash
{
	GENERATED_BODY()

public:
	virtual void ActivateSkill_Implementation() override;

	/** Stealth for Duration seconds with this skill's stat bonuses (also used by Execution kills). */
	UFUNCTION(BlueprintCallable, Category = "Veil Step")
	void GrantStealth(float Duration);

protected:
	/** Stat changes while stealthed (Base Value is used), e.g. Move Speed / Percent / 0.2 = +20% speed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Veil Step")
	TArray<FStatModifier> StealthStatBonuses;
};
