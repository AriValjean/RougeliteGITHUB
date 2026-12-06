// Skill_Dash.h
// Configurable movement dash using a Root Motion Source (fixed distance over fixed time,
// unaffected by friction). Make one Blueprint child per class / subclass and only change the values:
//   Rogue     Shadowstep : Toward Aim + Side Input Angle 90, 600 cm, 0.2 s
//   Ranger    Evade      : Away From Aim, ~450 cm, 0.18 s
//   Daredevil Flourish   : Shadowstep + Deals Damage + Pass Through Enemies
// (The Wizard's Blink and the Warrior's Charge are separate skill classes.)
//
// Damage dashes (Deals Damage ticked) sweep a sphere along the path every frame and hit each enemy once per dash.
// Numbers come from the skill's DT_SkillsCPP row:
//   Damage                : damage per enemy hit (Damage skill modifiers apply)
//   Attack Damage Scaling : how much the Attack Damage stat counts (1 = fully)
//   Can Crit              : allowed to crit (still needs Skill.CanCrit from an accessory)
//   Magnitude             : seconds cut from this dash's cooldown for every enemy hit (Flourish: 0.5). 0 = none
// Knockback goes through the target's Status Effect component, so elites / bosses resist it.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Dash.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Engine/EngineTypes.h"
#include "Skill_Dash.generated.h"

UENUM(BlueprintType)
enum class EDashDirection : uint8
{
	MovementInput UMETA(DisplayName = "Movement Input (forward if idle)"),
	AwayFromAim   UMETA(DisplayName = "Away From Aim (step back)"),
	TowardAim     UMETA(DisplayName = "Toward Aim (charge)")
};

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_Dash : public USkillBase
{
	GENERATED_BODY()

public:
	virtual bool CanActivate_Implementation() const override;
	virtual void ActivateSkill_Implementation() override;

	/** The direction this dash would go right now (flat, normalized). */
	UFUNCTION(BlueprintPure, Category = "Dash")
	FVector GetDashDirection() const;

protected:
	virtual void NativeOnSkillEnded() override;

	/** Blueprint hook for FX / sound when the dash starts. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dash")
	void OnDashStarted(FVector DashDirection);

	/** Blueprint hook for hit FX / sound / hit-stop when a damage dash hits an enemy. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dash|Damage")
	void OnDashHit(AActor* HitActor, float FinalDamage, bool bWasCritical);

	// ------------------------------------------------------------------
	// Movement
	// ------------------------------------------------------------------

	/** Base distance. Skill modifiers (Distance) from accessories change it at runtime. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash", meta = (ClampMin = "0.0", Units = "cm"))
	float DashDistance = 600.f;

	/** Base duration. Skill modifiers (Duration) from accessories change it at runtime. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash", meta = (ClampMin = "0.05", Units = "s"))
	float DashDuration = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash")
	EDashDirection Direction = EDashDirection::MovementInput;

	/** Adds State.Invincible for the whole dash. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash")
	bool bInvincibleDuringDash = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash")
	bool bAllowInAir = false;

	/**
	 * Away From Aim / Toward Aim only: while the player holds left or right (A / D), angle the dash
	 * this many degrees toward that side (e.g. step back-left at 30 deg). 0 = always straight.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash", meta = (ClampMin = "0.0", ClampMax = "90.0", Units = "deg"))
	float SideInputAngle = 30.f;

	/** Turn the character to face the dash (a step back keeps facing the crosshair instead). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash")
	bool bRotateToDashDirection = true;

	/** Dash through enemies instead of being blocked by them (needed for a pass-through charge). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash")
	bool bPassThroughEnemies = false;

	// ------------------------------------------------------------------
	// Damage (charge-style dashes)
	// ------------------------------------------------------------------

	/** Hit enemies along the path. Damage / scaling / crit / cooldown refund come from the DT_SkillsCPP row. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash|Damage")
	bool bDealsDamage = false;

	/** Width of the hit sweep around the character. Radius skill modifiers apply. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash|Damage", meta = (EditCondition = "bDealsDamage", ClampMin = "1.0", Units = "cm"))
	float HitRadius = 100.f;

	/** Launch speed pushed onto hit enemies along the dash direction (resisted by elites / bosses). 0 = no knockback. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash|Damage", meta = (EditCondition = "bDealsDamage", ClampMin = "0.0"))
	float Knockback = 600.f;

private:
	void FinishDash();
	void SweepForHits();
	void RestoreCollision();

	FTimerHandle DashTimer;
	FTimerHandle HitTimer;
	uint16 RootMotionID = 0;

	FVector CurrentDashDirection = FVector::ForwardVector;
	FVector LastSweepLocation = FVector::ZeroVector;

	/** Enemies already hit this dash (each enemy is hit once per dash). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> HitActorsThisDash;

	bool bChangedCollision = false;
	TEnumAsByte<ECollisionResponse> SavedPawnResponse = ECR_Block;
};
