// Skill_Quickdraw.h
// Deadeye Dash: the Ranger's Evade (step back), plus it readies Marksman's Shot.
//   - Cuts Magnitude seconds off the Basic skill's cooldown.
//   - If the Basic is Marksman's Shot, it's PRIMED for Effect Duration seconds: the next shot fires at
//     full charge instantly, even on a tap.
// A Skill_Dash child, so every dash setting works the same; make the Blueprint by duplicating
// BP_Skill_Dash_Ranger and reparenting it.
//
// DT_SkillsCPP row (Dash_Deadeye):
//   Cooldown
//   Magnitude       : seconds cut from the Basic's cooldown
//   Effect Duration : prime window (s)
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Quickdraw.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/Skill_Dash.h"
#include "Skill_Quickdraw.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_Quickdraw : public USkill_Dash
{
	GENERATED_BODY()

public:
	virtual void ActivateSkill_Implementation() override;

protected:
	/** The dash readied the shot (hand glow, reload click). Primed = Marksman's Shot is the Basic and got primed. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Quickdraw")
	void OnQuickdraw(bool bPrimedShot);
};
