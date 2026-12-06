// Skill_CurtainCall.h
// Daredevil Ultimate (placeholder name): spin and fire the pistol in every direction.
//   - Fires one shot every Secondary Magnitude seconds for Effect Duration seconds (0.1 s for 2 s = 20 shots).
//   - Each shot auto-targets the nearest enemy you can see within Range. No enemy = a harmless shot into
//     the air around you (still fires On Curtain Shot so the spin looks right).
//   - You keep walking at normal speed; dashing (Flourish) does NOT end it.
//   - Magnitude = damage reduction while spinning (0.3 = take 30% less). 0 = none (current choice).
//   - Cooldown starts when the spin ends. Ends early on death or a level change (kit removed).
//
// DT_SkillsCPP row (Ultimate_Daredevil):
//   Cooldown, Damage (per shot), Attack Damage Scaling, Can Crit, Montage (looping spin, optional)
//   Effect Duration     : spin length (s). Duration skill modifiers apply
//   Secondary Magnitude : seconds between shots
//   Range               : targeting range (cm)
//   Magnitude           : damage reduction while spinning (fraction)
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_CurtainCall.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_CurtainCall.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_CurtainCall : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_CurtainCall();

	virtual void ActivateSkill_Implementation() override;

protected:
	virtual void NativeOnSkillEnded() override;

	/** The spin started (spin FX / sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Curtain Call")
	void OnSpinStarted(float Duration);

	/** The spin ended (finished, death, level change). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Curtain Call")
	void OnSpinEnded();

	/**
	 * One shot, for the tracer / muzzle flash. Target None = nothing in range (End is a point in the air
	 * around the player). Final Damage is after the enemy's Defense.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Curtain Call")
	void OnCurtainShot(AActor* Target, FVector Start, FVector End, float FinalDamage, bool bWasCritical);

private:
	void FireShot();
	void FinishSpin();

	FTimerHandle ShotTimer;
	FTimerHandle EndTimer;
	int32 ShotsLeft = 0;
	float ShotInterval = 0.1f;
	bool bReductionApplied = false;
};
