// Skill_Collapse.h
// Battle Mage Basic (Gojo's Blue): a gravity point that drags enemies together.
//   TAP Q  : casts at the ground under the crosshair (clamped to Range).
//   HOLD Q : a circle shows the pull area; release casts there. You can still move.
//   - Every enemy within Radius of the point is pulled in over Effect Duration seconds, ending
//     about Gather Radius from the center (bunched up, not stacked inside each other).
//   - Then everyone caught takes Damage. No stagger.
//   - Elites / bosses (immune to displacement) aren't pulled, but still take the damage.
//
// DT_SkillsCPP row (Basic_BattleMage):
//   Cooldown, Damage, Attack Damage Scaling, Can Crit, Hold To Aim (ticked)
//   Range           : max cast distance (cm)
//   Radius          : pull area (cm), also the circle size. Radius skill modifiers apply
//   Effect Duration : pull time (s)
// Blueprint child: set Target Indicator Class to BP_TargetIndicator (the circle).
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Collapse.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_Collapse.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_Collapse : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_Collapse();

	virtual void ActivateSkill_Implementation() override;

protected:
	virtual void NativeOnSkillEnded() override;

	/** The gravity point appeared (FX / sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Collapse")
	void OnCollapseStarted(FVector Center, float PullRadius, float PullTime);

	/** The pull finished and the damage landed (implosion FX). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Collapse")
	void OnCollapseFinished(FVector Center, int32 EnemiesHit);

	/** One enemy caught by the collapse. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Collapse")
	void OnCollapseHit(AActor* HitActor, float FinalDamage, bool bWasCritical);

	/** How far from the center pulled enemies end up (so they bunch up instead of stacking). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Collapse", meta = (ClampMin = "0.0", Units = "cm"))
	float GatherRadius = 120.f;

private:
	void FinishCollapse();

	TArray<TWeakObjectPtr<AActor>> Caught;
	FVector CollapseCenter = FVector::ZeroVector;
	FTimerHandle CollapseTimer;
};
