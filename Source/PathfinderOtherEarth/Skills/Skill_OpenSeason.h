// Skill_OpenSeason.h
// Crossbowman Ultimate (placeholder name, inspired by Akshan's Comeuppance): lock on and unload a volley.
//   - R locks onto the enemy closest to the crosshair (within Range of the player and Lock Cone Angle of
//     the crosshair, in line of sight). No valid target = the skill doesn't cast and no cooldown is spent.
//   - After a short wind-up, fires Projectile Count bolts spread over Effect Duration seconds.
//   - Bolts are instant shots that always go to the locked target; only walls block them (other enemies
//     don't). A blocked bolt hits the wall (On Open Season Bolt with Target None).
//   - Each bolt deals up to +Secondary Magnitude extra damage based on the target's missing health
//     (1.0 = double damage on a target at 0% health).
//   - When the locked target dies, the lock jumps to the LOWEST-HEALTH enemy you can see within Range.
//     None left = the volley ends early.
//   - You move freely and turn to face the target. Weapon attacks are blocked (State.Channeling tag,
//     the weapon's Try Fire / Try Swing refuse), dashing is allowed and doesn't cancel it.
//   - Cooldown starts when the volley ends. Ends early on death or a level change (kit removed).
//
// DT_SkillsCPP row (Ultimate_Crossbowman):
//   Cooldown, Damage (per bolt), Attack Damage Scaling, Can Crit, Montage (optional, looping fire pose)
//   Magnitude           : wind-up before the first bolt (s)
//   Effect Duration     : how long the volley lasts (s)
//   Projectile Count    : number of bolts
//   Secondary Magnitude : max bonus damage from the target's missing health (1 = up to +100%)
//   Range               : lock-on and retarget range (cm)
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_OpenSeason.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_OpenSeason.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_OpenSeason : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_OpenSeason();

	virtual bool CanActivate_Implementation() const override;
	virtual void ActivateSkill_Implementation() override;

	/** The enemy the volley is locked onto right now (None when not firing). */
	UFUNCTION(BlueprintPure, Category = "Open Season")
	AActor* GetLockedTarget() const { return LockedTarget.Get(); }

protected:
	virtual void NativeOnSkillEnded() override;

	/**
	 * The lock moved: show the lock-on marker on New Target and hide it on Old Target.
	 * New Target is None when the volley ends.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Open Season")
	void OnLockTargetChanged(AActor* NewTarget, AActor* OldTarget);

	/** The volley started (wind-up FX / sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Open Season")
	void OnVolleyStarted(AActor* FirstTarget, int32 TotalBolts, float WindUpTime);

	/**
	 * One bolt, for the tracer / muzzle flash. Target None = a wall blocked it (End is the wall hit).
	 * Final Damage is after the enemy's Defense.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Open Season")
	void OnOpenSeasonBolt(AActor* Target, FVector Start, FVector End, float FinalDamage, bool bWasCritical);

	/** The volley ended (finished, no targets left, death, level change). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Open Season")
	void OnVolleyEnded();

	/** How far off the crosshair (degrees) an enemy can be and still get locked onto when you press R. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Open Season", meta = (ClampMin = "1.0", ClampMax = "180.0", Units = "deg"))
	float LockConeAngle = 30.f;

	/** Retarget by health PERCENT instead of raw health points (off = finish the weakest enemy in HP). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Open Season")
	bool bRetargetByHealthPercent = false;

private:
	void StartFiring();
	void FireBolt();
	void FaceTarget();
	void SetLockTarget(AActor* NewTarget);

	FTimerHandle WindUpTimer;
	FTimerHandle BoltTimer;
	FTimerHandle FaceTimer;

	TWeakObjectPtr<AActor> LockedTarget;
	int32 BoltsLeft = 0;
	float BoltInterval = 0.1f;

	bool bChannelTagAdded = false;
	bool bRotationOverridden = false;
	bool bSavedOrientRotationToMovement = true;
};
