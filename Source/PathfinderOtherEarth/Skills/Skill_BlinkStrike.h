// Skill_BlinkStrike.h
// Battle Mage Dash: the Wizard's Blink, plus an arcane shockwave where you land.
//   - Every enemy within Radius of the landing spot takes Damage and is knocked away from you.
//   - The hold-to-aim circle uses the same Radius, so it shows exactly what the shockwave will hit.
//   - Elites / bosses resist the knockback (their Status Effect immunities) but still take the damage.
//
// DT_SkillsCPP row (Dash_BattleMage): every Blink value (Cooldown, Magnitude = tap distance, Range = max
// hold range, Effect Duration = arrival invincibility, Hold To Aim ticked) plus
//   Radius                         : shockwave size AND circle size (cm). Radius skill modifiers apply
//   Damage, Attack Damage Scaling, Can Crit : the shockwave hit
// Make the Blueprint by duplicating BP_Skill_Blink_Wizard and reparenting it to this class.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_BlinkStrike.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/Skill_Blink.h"
#include "Skill_BlinkStrike.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_BlinkStrike : public USkill_Blink
{
	GENERATED_BODY()

protected:
	virtual void NativeOnBlinkArrived(const FVector& ToLocation) override;

	/** The shockwave went off (ring FX / sound / camera shake). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Blink Strike")
	void OnShockwave(FVector Location, float ShockwaveRadius, int32 EnemiesHit);

	/** One enemy caught in the shockwave. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Blink Strike")
	void OnShockwaveHit(AActor* HitActor, float FinalDamage, bool bWasCritical);

	/** Horizontal knockback speed (cm/s). 0 = no knockback. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Blink Strike", meta = (ClampMin = "0.0"))
	float KnockbackForce = 700.f;

	/** Upward knockback speed (cm/s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Blink Strike", meta = (ClampMin = "0.0"))
	float KnockbackLift = 250.f;
};
