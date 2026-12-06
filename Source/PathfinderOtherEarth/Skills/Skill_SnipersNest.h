// Skill_SnipersNest.h
// Deadeye Ultimate: plant yourself and snipe.
//   - Rooted (WASD ignored), the character faces where the camera looks, and the camera zooms in.
//   - M1 fires the Sniper Projectile Class instead of the bow's arrow (a Weapon Projectile child: set it to
//     pierce and fly fast), for Magnitude x damage, at Secondary Magnitude x the normal fire rate.
//   - Press R again or dash to leave early. Cooldown starts when it ends. Ends on death / level change.
//
// DT_SkillsCPP row (Ultimate_Deadeye):
//   Cooldown, Montage (optional, a kneel / aim pose)
//   Effect Duration     : how long the nest lasts (s). Duration skill modifiers apply
//   Magnitude           : M1 damage multiplier (3 = x3)
//   Secondary Magnitude : M1 fire rate multiplier (0.5 = half as many shots per second)
// Class Defaults (BP_Skill_SnipersNest_Deadeye): Sniper Projectile Class, Zoomed Field Of View, Zoom Speed.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_SnipersNest.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_SnipersNest.generated.h"

class AWeaponProjectile;
class UCameraComponent;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_SnipersNest : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_SnipersNest();

	virtual void ActivateSkill_Implementation() override;

	/** Pressing R again while nested leaves early. */
	virtual bool TryRecast() override;

protected:
	virtual void NativeOnSkillEnded() override;
	virtual void NativeOnRemoved() override;

	/** The nest started (kneel FX, scope overlay on the HUD). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Sniper's Nest")
	void OnNestStarted(float NestDuration);

	/** The nest ended (remove the scope overlay). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Sniper's Nest")
	void OnNestEnded();

	/** What M1 fires while nested. Empty = the bow's normal arrow (still x damage / slower). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper's Nest")
	TSubclassOf<AWeaponProjectile> SniperProjectileClass;

	/** Camera field of view while nested (smaller = more zoom). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper's Nest", meta = (ClampMin = "10.0", ClampMax = "170.0", Units = "deg"))
	float ZoomedFieldOfView = 55.f;

	/** How fast the camera zooms in and out (higher = snappier). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper's Nest", meta = (ClampMin = "0.1"))
	float ZoomSpeed = 10.f;

private:
	UFUNCTION()
	void HandleSkillActivated(ESkillSlot ActivatedSlot);

	void SetNestLock(bool bLock);
	void StartZoom(float NewTargetFOV);
	void UpdateZoom();

	FTimerHandle NestTimer;
	FTimerHandle ZoomTimer;

	TWeakObjectPtr<UCameraComponent> ZoomCamera;
	float SavedFieldOfView = 90.f;
	float TargetFieldOfView = 90.f;
	bool bFieldOfViewSaved = false;

	bool bNestLocked = false;
	bool bSavedOrientRotationToMovement = true;
	bool bSavedUseControllerDesiredRotation = false;
	TWeakObjectPtr<AController> LockedController;
};
