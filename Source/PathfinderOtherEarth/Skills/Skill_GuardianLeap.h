// Skill_GuardianLeap.h
// Paladin Dash (replaces Charge): leap to a spot and slam down.
//   TAP Shift  : leap to the ground under the crosshair (clamped to Range).
//   HOLD Shift : a circle shows the landing spot and the slam area; you keep moving while aiming,
//                and the Paladin turns with the camera. Release = leap there.
//   - The leap is a Root Motion jump arc (Secondary Magnitude seconds), so walls stop it like normal
//     movement: it never passes through them.
//   - On landing: every enemy within Radius takes Damage and a small knockback (elites / bosses resist,
//     no stagger), and the Paladin gets +Magnitude Defense for Effect Duration seconds.
//   - Can't leap while in the air (same rule as every dash).
//
// DT_SkillsCPP row (Dash_Paladin):
//   Cooldown, Damage, Attack Damage Scaling, Can Crit, Hold To Aim (ticked)
//   Range               : max leap distance (cm)
//   Radius              : slam area (cm), also the circle size. Radius skill modifiers apply
//   Magnitude           : Defense bonus after landing (flat, 20 = +20 Defense)
//   Effect Duration     : Defense bonus seconds
//   Secondary Magnitude : leap time (s)
// Blueprint child: Target Indicator Class = BP_TargetIndicator.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_GuardianLeap.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_GuardianLeap.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_GuardianLeap : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_GuardianLeap();

	virtual bool CanActivate_Implementation() const override;
	virtual void ActivateSkill_Implementation() override;

protected:
	virtual void NativeOnSkillEnded() override;
	virtual void NativeOnRemoved() override;

	/** Took off toward Target Location (jump FX / sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Guardian Leap")
	void OnLeapStarted(FVector TargetLocation);

	/** Landed and slammed (impact ring FX, camera shake). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Guardian Leap")
	void OnLeapLanded(FVector LandLocation, float SlamRadius, int32 EnemiesHit);

	/** One enemy caught by the slam. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Guardian Leap")
	void OnSlamHit(AActor* HitActor, float FinalDamage, bool bWasCritical);

	/** The Defense bonus ran out (end the glow). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Guardian Leap")
	void OnDefenseBonusEnded();

	/** How high the arc goes above the higher of the two ends (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guardian Leap", meta = (ClampMin = "0.0", Units = "cm"))
	float LeapHeight = 250.f;

	/** Slam knockback: horizontal speed (cm/s). 0 = none. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guardian Leap", meta = (ClampMin = "0.0"))
	float KnockbackForce = 400.f;

	/** Slam knockback: upward speed (cm/s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Guardian Leap", meta = (ClampMin = "0.0"))
	float KnockbackLift = 150.f;

private:
	UFUNCTION()
	void HandleLanded(const FHitResult& Hit);

	void Slam();
	void EndDefenseBonus();
	void UnbindLanded();

	FTimerHandle FallbackTimer;
	FTimerHandle DefenseTimer;
	uint16 RootMotionID = 0;
	bool bSlammed = false;
	bool bLandedBound = false;
	bool bBonusApplied = false;
};
