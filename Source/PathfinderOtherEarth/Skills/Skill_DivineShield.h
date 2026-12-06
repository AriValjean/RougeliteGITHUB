// Skill_DivineShield.h
// Paladin Ultimate: become invulnerable, then return the punishment.
//   - For Effect Duration seconds the Paladin ignores all damage (State.DivineShield). They can move and
//     attack normally.
//   - Every hit that would have landed is recorded (after marks and Defense: what it would really have done).
//   - When the shield ends, a holy explosion hits every enemy within Radius for
//       Damage (Attack Damage scaling, Can Crit rules) + Magnitude x the damage blocked (2 = double).
//     Delivered as one normal hit per enemy, so their Defense applies once. No stagger.
//   - Cooldown starts when the shield ends. Death or a class change ends it early with no explosion.
//
// DT_SkillsCPP row (Ultimate_Paladin):
//   Cooldown, Damage (flat part), Attack Damage Scaling, Can Crit
//   Effect Duration : shield seconds
//   Magnitude       : blocked damage multiplier for the explosion
//   Radius          : explosion size (cm). Radius skill modifiers apply
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_DivineShield.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_DivineShield.generated.h"

class UHealthComponent;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_DivineShield : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_DivineShield();

	virtual void ActivateSkill_Implementation() override;

	/** Damage blocked so far during this shield. */
	UFUNCTION(BlueprintPure, Category = "Divine Shield")
	float GetStoredDamage() const { return StoredDamage; }

protected:
	virtual void NativeOnSkillEnded() override;

	/** The shield went up (bubble FX / sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Divine Shield")
	void OnShieldStarted(float ShieldSeconds);

	/** A hit was blocked (shield flash). Total Stored = everything blocked so far. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Divine Shield")
	void OnDamageAbsorbed(float BlockedDamage, float TotalStored);

	/** The shield ended in the explosion (holy burst FX / sound / camera shake). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Divine Shield")
	void OnShieldExploded(FVector Location, float ExplosionDamage, float ExplosionRadius, int32 EnemiesHit);

	/** One enemy hit by the explosion. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Divine Shield")
	void OnExplosionHit(AActor* HitActor, float FinalDamage, bool bWasCritical);

private:
	UFUNCTION()
	void HandleDamageBlocked(const FDamageInfo& DamageInfo, float BlockedDamage);

	void Explode();

	FTimerHandle ShieldTimer;
	float StoredDamage = 0.f;
	TWeakObjectPtr<UHealthComponent> BoundHealth;
};
