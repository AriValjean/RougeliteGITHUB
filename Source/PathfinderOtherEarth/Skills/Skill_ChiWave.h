// Skill_ChiWave.h
// Monk Basic: a palm strike that sends a short wave of chi forward (toward the crosshair, flat).
//   - Instant: every enemy inside the wave's rectangle (that the Monk can see, walls block) is hit once.
//   - Each hit: damage, then a push away from the Monk (elites / bosses resist through their Status Effect
//     component), and the Monk heals Heal Per Hit x max health (row column, handled by Apply Skill Damage).
//
// DT_SkillsCPP row (Basic_Monk):
//   Cooldown, Damage (per enemy), Attack Damage Scaling, Can Crit, Montage (palm strike, optional)
//   Range        : how far the wave reaches (cm)
//   Radius       : half the wave's width (cm). Radius skill modifiers apply
//   Heal Per Hit : share of max health healed per enemy hit (0.03 = 3%)
// Knockback Force / Lift and Wave Height: Class Defaults of BP_Skill_ChiWave_Monk.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_ChiWave.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_ChiWave.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_ChiWave : public USkillBase
{
	GENERATED_BODY()

public:
	virtual void ActivateSkill_Implementation() override;

protected:
	/** The wave went out (wave FX along Direction, Wave Length long, Wave Half Width x 2 wide). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chi Wave")
	void OnChiWave(FVector Start, FVector Direction, float WaveLength, float WaveHalfWidth);

	/** The wave hit an enemy (hit FX). Final Damage is after its Defense. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chi Wave")
	void OnChiWaveHit(AActor* HitActor, float FinalDamage, bool bWasCritical);

	/** Horizontal push speed on enemies hit. 0 = no push. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chi Wave", meta = (ClampMin = "0.0"))
	float KnockbackForce = 600.f;

	/** Upward push on enemies hit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chi Wave", meta = (ClampMin = "0.0"))
	float KnockbackLift = 150.f;

	/** Half the wave's height (cm), so enemies a bit above or below still get hit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chi Wave", meta = (ClampMin = "10.0", Units = "cm"))
	float WaveHeight = 150.f;
};
