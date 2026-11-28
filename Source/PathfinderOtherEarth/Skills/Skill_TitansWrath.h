// Skill_TitansWrath.h
// Warrior Ultimate: a brief empowered state. For the duration the Warrior gets a big Attack Damage and
// Attack Speed boost (temporary stat buffs, so weapons AND skills hit harder), grows a little, and every
// MELEE swing (right click) sends a shockwave forward that hits every enemy in its path once.
// Instant cast on R. The cooldown starts when it ends.
//
// DT_SkillsCPP row (Ultimate_Warrior):
//   Cooldown            : 60 (starts when Titan's Wrath ends)
//   Effect Duration     : seconds (8)                         - Duration skill modifiers apply
//   Magnitude           : Attack Damage bonus (0.5 = +50%)
//   Secondary Magnitude : Attack Speed bonus (0.4 = +40%)
//   Range               : shockwave length in cm (600)        - Distance skill modifiers apply
//   Radius              : shockwave HALF width in cm (150)    - Radius skill modifiers apply
//   Attack Damage Scaling 1, Can Crit (still needs the Skill.CanCrit accessory tag)
//   Hold To Aim         : unticked
// Blueprint child (BP_Skill_TitansWrath_Warrior): Shockwave Damage Fraction, Shockwave Delay,
// Size Multiplier, optional Shockwave Visual Class.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_TitansWrath.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_TitansWrath.generated.h"

class AWeaponBase;
class ASkillTargetIndicator;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_TitansWrath : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_TitansWrath();

	virtual void ActivateSkill_Implementation() override;

protected:
	virtual void NativeOnSkillEnded() override;

	/** Blueprint hooks: glow on / off, roar, aura FX. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Titan's Wrath")
	void OnWrathStarted(float Duration);

	UFUNCTION(BlueprintImplementableEvent, Category = "Titan's Wrath")
	void OnWrathEnded();

	/** A shockwave went out (FX from Start to End along the ground). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Titan's Wrath")
	void OnShockwave(FVector Start, FVector End, int32 EnemiesHit);

	UFUNCTION(BlueprintImplementableEvent, Category = "Titan's Wrath")
	void OnShockwaveHit(AActor* HitActor, float FinalDamage);

	/** Shockwave damage = the melee slot's Damage x this. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Titan's Wrath", meta = (ClampMin = "0.0"))
	float ShockwaveDamageFraction = 0.5f;

	/** Seconds after the swing starts before the wave goes out (line it up with the swing's impact). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Titan's Wrath", meta = (ClampMin = "0.0", Units = "s"))
	float ShockwaveDelay = 0.2f;

	/** How far above / below the Warrior's center the wave still hits. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Titan's Wrath", meta = (ClampMin = "50.0", Units = "cm"))
	float ShockwaveHalfHeight = 200.f;

	/** Character mesh scale while empowered (1.1 = 10% bigger). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Titan's Wrath", meta = (ClampMin = "1.0"))
	float SizeMultiplier = 1.1f;

	/** Optional placeholder wave (any Skill Target Indicator child, e.g. a copy of BP_ArcaneBeam). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Titan's Wrath")
	TSubclassOf<ASkillTargetIndicator> ShockwaveVisualClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Titan's Wrath", meta = (ClampMin = "0.05", Units = "s"))
	float ShockwaveVisualTime = 0.3f;

private:
	UFUNCTION()
	void HandleWeaponAttack(bool bMelee);

	void ReleaseShockwave();
	void FinishWrath();
	AWeaponBase* FindEquippedWeapon() const;

	FTimerHandle DurationTimer;
	TArray<FTimerHandle> PendingShockwaves;
	FVector SavedMeshScale = FVector::OneVector;
	bool bBuffApplied = false;
};
