// Skill_Charge.h
// Warrior Dash: a charge. On press the Warrior surges forward at boosted speed, takes reduced damage,
// passes through enemies, and damages each enemy once while shoving it aside.
//   TAP Shift  (released within Tap Window): locked straight ahead for Tap Duration seconds.
//   HOLD Shift : keeps charging while held (up to Max Hold), steering toward where the camera looks at
//                Turn Rate. Release ends it.
// Ends early on: hitting a wall, running off a ledge, M1 / M2 (Notify Attack Input), death.
// WASD is ignored while charging. The cooldown starts when the charge ends.
//
// Animation: the row's Montage loops while charging (give it a looping section). Charge End Montage
// plays when the charge finishes on its own or on release (not when cut by an attack, whose own
// animation takes over).
//
// DT_SkillsCPP row (Dash_Warrior):
//   Cooldown            : 6 (starts when the charge ends)
//   Damage              : per enemy (20), Attack Damage Scaling 1, Can Crit
//   Magnitude           : speed bonus (0.6 = +60% of normal speed)
//   Effect Duration     : tap charge length in s (1.0)        - Duration skill modifiers apply
//   Secondary Magnitude : max hold length in s (5)            - Duration skill modifiers apply
//   Radius              : hit radius around the Warrior in cm (120)
//   Montage             : looping charge animation (optional)
//   Hold To Aim         : UNTICKED (the charge starts on press)
// Blueprint child (BP_Skill_Charge_Warrior): Damage Reduction, Turn Rate, Shove, Charge End Montage.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Charge.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Engine/EngineTypes.h"
#include "Skill_Charge.generated.h"

class UAnimMontage;

UENUM(BlueprintType)
enum class EChargeEndReason : uint8
{
	Finished     UMETA(DisplayName = "Finished (time / release)"),
	HitWall      UMETA(DisplayName = "Hit Wall"),
	LeftGround   UMETA(DisplayName = "Left Ground"),
	Interrupted  UMETA(DisplayName = "Interrupted (attack, death, class change)")
};

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_Charge : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_Charge();

	virtual bool CanActivate_Implementation() const override;
	virtual void ActivateSkill_Implementation() override;

	UFUNCTION(BlueprintPure, Category = "Charge")
	bool IsHoldCharge() const { return bHoldMode; }

	UFUNCTION(BlueprintPure, Category = "Charge")
	FVector GetChargeDirection() const { return ChargeDirection; }

protected:
	virtual void NativeOnInputReleased() override;
	virtual void NativeOnSkillEnded() override;

	/** Blueprint hooks for FX / sound (dust trail, war cry, camera shake...). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Charge")
	void OnChargeStarted(FVector Direction);

	/** Fired once the Tap Window passes with Shift still held (the charge became a steerable hold). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Charge")
	void OnHoldChargeStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Charge")
	void OnChargeHit(AActor* HitActor, float FinalDamage);

	UFUNCTION(BlueprintImplementableEvent, Category = "Charge")
	void OnChargeEnded(EChargeEndReason Reason);

	/** Damage taken while charging is reduced by this (0.5 = 50% less, from every source). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charge", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DamageReduction = 0.5f;

	/** Releasing Shift sooner than this = tap charge. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charge", meta = (ClampMin = "0.05", Units = "s"))
	float TapWindow = 0.2f;

	/** Hold charge: how fast the Warrior turns toward the camera direction (degrees per second). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charge", meta = (ClampMin = "0.0"))
	float TurnRate = 180.f;

	/** Enemies hit are shoved aside (sideways + forward) with this force / lift (cm/s). 0 = no shove. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charge", meta = (ClampMin = "0.0"))
	float ShoveForce = 600.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charge", meta = (ClampMin = "0.0"))
	float ShoveLift = 150.f;

	/** Played when the charge ends on its own or on release, to blend back to normal movement. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charge")
	TObjectPtr<UAnimMontage> ChargeEndMontage;

	/** Below this fraction of charge speed (after the start-up) counts as running into a wall. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charge", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WallStopSpeedFraction = 0.35f;

private:
	void TickCharge();
	void EndCharge(EChargeEndReason Reason);
	void HitEnemiesAround();
	void RestoreCharacter();

	FVector ChargeDirection = FVector::ForwardVector;
	bool bHoldMode = false;
	bool bReleased = false;
	double StartTime = 0.0;
	float ChargeSpeed = 0.f;
	float TapDuration = 1.f;
	float MaxHold = 5.f;

	// Saved character settings, restored at the end.
	bool bCharacterModified = false;
	float SavedMaxWalkSpeed = 0.f;
	TEnumAsByte<ECollisionResponse> SavedPawnResponse = ECR_Block;
	TWeakObjectPtr<AController> LockedController;

	EChargeEndReason PendingEndReason = EChargeEndReason::Interrupted;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> HitThisCharge;

	FTimerHandle TickTimer;
};
