// Skill_HollowPurple.h
// Battle Mage Ultimate (placeholder name, inspired by Gojo's Hollow Purple).
//   - Press R: a charge of Effect Duration seconds starts. A wide line shows the path (sphere width), the
//     Battle Mage turns with the camera and moves at Magnitude of normal speed (0.3 = 30%).
//   - At the end of the charge it fires on its own: a huge sphere that travels Range at Projectile Speed,
//     passes through walls and hits every enemy in its path once for Damage. No stagger.
//   - Cancel during the charge (M1 / M2, death, class change): nothing fires and the cooldown is refunded.
//
// DT_SkillsCPP row (Ultimate_BattleMage):
//   Cooldown, Damage, Attack Damage Scaling, Can Crit, Montage (charge animation, optional)
//   Effect Duration  : charge time (s)
//   Magnitude        : move speed while charging (0.3 = 30% of normal)
//   Radius           : sphere radius (cm), the line is twice as wide
//   Range            : how far the sphere travels (cm)
//   Projectile Speed : sphere speed (cm/s)
//   Hold To Aim      : NOT ticked (the charge shows its own line)
// Blueprint child: Target Indicator Class = BP_LineIndicator, Projectile Class = a sphere look
// (child of Skill Projectile, e.g. BP_SkillProjectile_HollowPurple).
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_HollowPurple.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_HollowPurple.generated.h"

class ASkillProjectile;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_HollowPurple : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_HollowPurple();

	virtual void ActivateSkill_Implementation() override;

protected:
	virtual void NativeOnSkillEnded() override;

	/** The line goes the full Range (the sphere passes through walls). */
	virtual float ComputeLineLength(const FVector& FlatDirection) const override;

	/** The charge started (gathering FX / sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hollow Purple")
	void OnChargeStarted(float ChargeTime);

	/** The sphere was fired (launch FX / sound / camera shake). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hollow Purple")
	void OnPurpleFired(FVector StartLocation, FVector FireDirection);

	/** The charge was cancelled before firing (cooldown refunded). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hollow Purple")
	void OnChargeCancelled();

	/** One enemy hit by the sphere. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Hollow Purple")
	void OnPurpleHit(AActor* HitActor, float FinalDamage, bool bWasCritical);

	/** The sphere's look (a Skill Projectile child). Empty = plain invisible projectile (still works). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hollow Purple")
	TSubclassOf<ASkillProjectile> ProjectileClass;

private:
	void FirePurple();

	UFUNCTION()
	void HandlePurpleHit(AActor* HitActor);

	FTimerHandle ChargeTimer;
	bool bFired = false;
	bool bSlowApplied = false;
	float SavedMaxWalkSpeed = 0.f;
};
