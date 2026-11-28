// Skill_OverheadStrike.h
// Warrior Basic: raise the weapon, then a devastating downward strike that hits every enemy in a cone
// in front of the Warrior and knocks them back (elites / bosses are immune and get staggered instead,
// set on their Status Effect component).
//   TAP Q  : strikes right away toward the crosshair.
//   HOLD Q : a cone shows the hit area (you can still move, the Warrior faces the camera). Release strikes.
// Rooted for the wind-up and the recovery, so it's a committed heavy hit.
//
// Timing: the hit lands Hit Delay seconds after the cast. Once the animation exists, tick Use Strike
// Notify and add a Montage Notify named "Strike" at the impact frame; the hit then lands exactly there.
//
// DT_SkillsCPP row (Basic_Warrior):
//   Cooldown 8, Damage 40, Attack Damage Scaling 1, Can Crit,
//   Radius              : cone depth in cm (400)        - Radius skill modifiers apply
//   Spread Angle        : cone width in degrees (90)
//   Magnitude           : knockback force, cm/s (900)
//   Secondary Magnitude : knockback lift, cm/s (300)
//   Montage             : the overhead strike animation (optional for now)
//   Hold To Aim         : ticked
// Blueprint child (BP_Skill_OverheadStrike_Warrior): Target Indicator Class = BP_ConeIndicator.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_OverheadStrike.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Animation/AnimInstance.h"
#include "Skill_OverheadStrike.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_OverheadStrike : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_OverheadStrike();

	virtual void ActivateSkill_Implementation() override;

	/** Lands the hit now (called by the timer or the "Strike" montage notify). Safe to call more than once. */
	UFUNCTION(BlueprintCallable, Category = "Overhead Strike")
	void TriggerStrike();

protected:
	virtual void NativeOnSkillEnded() override;

	/** Blueprint hooks for FX / sound / camera shake. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Overhead Strike")
	void OnWindupStarted(FVector Direction);

	/** The weapon hit the ground (impact FX at Impact Location, in front of the Warrior). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Overhead Strike")
	void OnStrikeLanded(FVector ImpactLocation, int32 EnemiesHit);

	UFUNCTION(BlueprintImplementableEvent, Category = "Overhead Strike")
	void OnStrikeHit(AActor* HitActor, float FinalDamage, bool bWasKnockedBack);

	/** Seconds from cast to impact (when not using the montage notify). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Overhead Strike", meta = (ClampMin = "0.0", Units = "s"))
	float HitDelay = 0.4f;

	/** Seconds still rooted after impact. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Overhead Strike", meta = (ClampMin = "0.0", Units = "s"))
	float RecoveryTime = 0.2f;

	/** Wait for a Montage Notify named Strike Notify Name instead of Hit Delay. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Overhead Strike")
	bool bUseStrikeNotify = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Overhead Strike", meta = (EditCondition = "bUseStrikeNotify"))
	FName StrikeNotifyName = TEXT("Strike");

	/** How far above / below the Warrior's center the cone still hits (slopes, stairs). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Overhead Strike", meta = (ClampMin = "50.0", Units = "cm"))
	float ConeHalfHeight = 200.f;

private:
	void FinishStrike();
	void SetRooted(bool bRooted);
	void UnbindNotify();

	UFUNCTION()
	void HandleMontageNotify(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload);

	FVector StrikeDirection = FVector::ForwardVector;
	bool bHasStruck = false;
	bool bRootApplied = false;

	FTimerHandle StrikeTimer;
	FTimerHandle RecoveryTimer;
	TWeakObjectPtr<AController> RootedController;
	TWeakObjectPtr<UAnimInstance> BoundAnimInstance;
};
