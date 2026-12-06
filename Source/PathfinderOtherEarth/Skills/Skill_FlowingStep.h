// Skill_FlowingStep.h
// Monk Dash (placeholder name): the Wizard's Blink, plus a reset. After landing, a melee (right click) KILL
// within Secondary Magnitude seconds resets the dash cooldown instantly (every charge back).
// A Skill_Blink child, so tap / hold / circle / fizzle all work the same; make the Blueprint by duplicating
// BP_Skill_Blink_Wizard and reparenting it.
//
// Kills come from the weapon (USkillComponent::On Weapon Kill), so only weapon melee kills count, never
// skill kills or ranged kills. One reset per blink: the window closes after it's used.
//
// DT_SkillsCPP row (Dash_Monk): same columns as Dash_Wizard (Magnitude tap distance, Range, Radius,
// Effect Duration = arrival invincibility, Hold To Aim ticked), plus
//   Secondary Magnitude : reset window after landing (s)
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_FlowingStep.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/Skill_Blink.h"
#include "Skill_FlowingStep.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_FlowingStep : public USkill_Blink
{
	GENERATED_BODY()

protected:
	virtual void NativeOnBlinkArrived(const FVector& ToLocation) override;
	virtual void NativeOnRemoved() override;

	/** The reset window opened after a blink (e.g. a glow on the fists). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Flowing Step")
	void OnResetWindowOpened(float WindowTime);

	/** A melee kill reset the dash (flash / sound so the player knows the dash is back). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Flowing Step")
	void OnDashReset(AActor* KilledEnemy);

	/** The window closed: used for a reset (Was Used true) or ran out (false). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Flowing Step")
	void OnResetWindowClosed(bool bWasUsed);

private:
	UFUNCTION()
	void HandleWeaponKill(AActor* Victim, bool bMelee);

	void HandleWindowExpired();
	void CloseWindow(bool bUsed);

	FTimerHandle WindowTimer;
	bool bWindowOpen = false;
};
