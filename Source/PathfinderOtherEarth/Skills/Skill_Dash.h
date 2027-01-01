// Skill_Dash.h
// Configurable dash. Two ways to move:
//   - Code-driven (default): a Root Motion Source moves the character a fixed distance over a fixed time
//     (unaffected by friction). Distance / Duration skill modifiers apply.
//   - Animation-driven (Use Root Motion ticked): the dodge montage's own root motion moves the character,
//     so speed, stop and recovery match the animation exactly. The distance is the animation's
//     (x Root Motion Scale), always the same length. Distance / Duration modifiers do NOT apply.
//
// Make one Blueprint child per class / subclass and only change the values:
//   Rogue     Shadowstep : Toward Aim + Side Input Angle 90, 600 cm, 0.2 s
//   Ranger    Evade      : Away From Aim + Side Input Angle 45, Use Root Motion,
//                          back / back-left / back-right montages, Invincible Window notify in each montage
//   Daredevil Flourish   : Shadowstep + Deals Damage + Pass Through Enemies
// (Wizard uses Blink. Warrior, Paladin, Void Walker, Nataraja and Zephyr use the shared dash.)
//
// Root motion montage choice: holding A uses Root Motion Montage Left, holding D uses Root Motion Montage Right,
// otherwise Root Motion Montage (empty = the row's Montage). An empty Left / Right falls back to the straight one.
// Invincibility: Invincible During Dash = the whole dash. For a timed window instead, untick it and place the
// "Invincible Window" notify state (AnimNotifyState_Invincible) on the dodge montages.
//
// Damage dashes (Deals Damage ticked) sweep a sphere along the path every frame and hit each enemy once per dash.
// Numbers come from the skill's DT_SkillsCPP row:
//   Damage                : damage per enemy hit (Damage skill modifiers apply)
//   Attack Damage Scaling : how much the Attack Damage stat counts (1 = fully)
//   Can Crit              : allowed to crit (still needs Skill.CanCrit from an accessory)
//   Magnitude             : seconds cut from this dash's cooldown for every enemy hit (Flourish: 0.5). 0 = none
// Knockback goes through the target's Status Effect component, so elites / bosses resist it.
//
// Auto-target (Dash Assist columns in the DT_SkillsCPP row, Range 0 = off): when an enemy is close to the dash
// direction, the dash bends straight at it. It stops in front of the enemy, unless Pass Through Enemies is ticked
// (then only the direction changes). The dash always takes the same time, so the invincibility doesn't get shorter.
// Code-driven dashes only. Console: Dash.DebugAssist 1 draws the chosen enemy and the dash.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Dash.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Engine/EngineTypes.h"
#include "Skill_Dash.generated.h"

class UAnimMontage;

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
	bool CanExitDash() const;

	UPROPERTY(EditDefaultsOnly, Category = "Dash", meta = (ClampMin = "0", ClampMax = "1"))
	float CancelStartFraction = 0.75f;

	virtual bool CanActivate_Implementation() const override;
	virtual void ActivateSkill_Implementation() override;

	/** The direction this dash would go right now (flat, normalized). */
	UFUNCTION(BlueprintPure, Category = "Dash")
	FVector GetDashDirection() const;

	/**
	 * Auto-target rule: how good an enemy is for this dash (lower = better, closer and more centered wins).
	 * Negative = not allowed (off, too far, too close or outside the angle). EdgeDistance is between the collision edges.
	 */
	static float ScoreAssistTarget(const FSkillDefinition& Rules, const FVector& DashDirection, const FVector& ToTarget, float EdgeDistance);

	/** Auto-target rule: how far to dash so it ends in front of the enemy. Never farther than the normal dash. */
	static float GetAssistedDistance(const FSkillDefinition& Rules, float FullDistance, float EdgeDistance);

protected:
	virtual void NativeOnSkillEnded() override;
	virtual void NativeOnRemoved() override;

	/** Blueprint hook for FX / sound when the dash starts. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dash")
	void OnDashStarted(FVector DashDirection);

	/** Blueprint hook for hit FX / sound / hit-stop when a damage dash hits an enemy. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dash|Damage")
	void OnDashHit(AActor* HitActor, float FinalDamage, bool bWasCritical);

	// ------------------------------------------------------------------
	// Movement
	// ------------------------------------------------------------------

	/** Base distance (code-driven dashes only). Skill modifiers (Distance) from accessories change it at runtime. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash", meta = (EditCondition = "!bUseRootMotion", ClampMin = "0.0", Units = "cm"))
	float DashDistance = 600.f;

	/** Base duration (code-driven dashes only). Skill modifiers (Duration) from accessories change it at runtime. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash", meta = (EditCondition = "!bUseRootMotion", ClampMin = "0.05", Units = "s"))
	float DashDuration = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash")
	EDashDirection Direction = EDashDirection::MovementInput;

	/**
	 * Adds State.Invincible for the whole dash.
	 * Untick it to use a timed window instead: the "Invincible Window" notify state placed in the dodge montages.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash")
	bool bInvincibleDuringDash = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash")
	bool bAllowInAir = false;

	/**
	 * Away From Aim / Toward Aim only: while the player holds left or right (A / D), angle the dash
	 * this many degrees toward that side (e.g. step back-left at 45 deg). 0 = always straight.
	 * Root motion dashes: match the angle of the Left / Right montages so hit sweeps and FX line up.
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
	// Root motion (animation-driven dashes)
	// ------------------------------------------------------------------

	/**
	 * The dodge montage's own root motion moves the character instead of the code (fixed length, matches the
	 * animation). The montages' animations need Enable Root Motion ticked. Falls back to the code-driven dash
	 * if no montage is found.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash|Root Motion")
	bool bUseRootMotion = false;

	/** Played with no A / D held (or when Left / Right is empty). Empty = the Montage in the DT_SkillsCPP row. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash|Root Motion", meta = (EditCondition = "bUseRootMotion"))
	TObjectPtr<UAnimMontage> RootMotionMontage;

	/** Played while holding A (left). Empty = uses Root Motion Montage. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash|Root Motion", meta = (EditCondition = "bUseRootMotion"))
	TObjectPtr<UAnimMontage> RootMotionMontageLeft;

	/** Played while holding D (right). Empty = uses Root Motion Montage. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash|Root Motion", meta = (EditCondition = "bUseRootMotion"))
	TObjectPtr<UAnimMontage> RootMotionMontageRight;

	/** Multiplies how far the animation moves the character (0.6 = 60% of the animation's distance). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash|Root Motion", meta = (EditCondition = "bUseRootMotion", ClampMin = "0.1", ClampMax = "2.0"))
	float RootMotionScale = 1.f;

	/** Montage play speed. Above 1 = snappier and shorter in time (distance stays the same). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dash|Root Motion", meta = (EditCondition = "bUseRootMotion", ClampMin = "0.1", ClampMax = "3.0"))
	float RootMotionPlayRate = 1.f;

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
	void ConfigureDash();
	void ApplySpeedBonus();
	void ClearSpeedBonus();
	FTimerHandle SpeedBonusTimer;
	int32 EclipseStacks = 0;

	void FinishDash();
	void SweepForHits();
	void RestoreCollision();

	/** -1 = holding left (A), +1 = holding right (D), 0 = neither (relative to the camera). */
	float GetSideInputSign() const;

	/** The enemy this dash bends toward, or null. OutEdgeDistance = the space between the collision edges. */
	AActor* FindAssistTarget(const FVector& DashDirection, float& OutEdgeDistance) const;

	/** The root motion montage for the current input (Left / Right / straight / row Montage). Null if none. */
	UAnimMontage* PickRootMotionMontage(float SideSign);

	/** Starts the animation-driven dash. Returns false if the montage couldn't play (falls back to code). */
	bool StartRootMotionDash(ACharacter* Character, float SideSign);

	/** The dodge montage started blending out (finished or interrupted): the dash ends. */
	void OnDashMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);

	FTimerHandle DashTimer;
	FTimerHandle HitTimer;
	uint16 RootMotionID = 0;

	FVector CurrentDashDirection = FVector::ForwardVector;
	FVector LastSweepLocation = FVector::ZeroVector;

	/** Enemies already hit this dash (each enemy is hit once per dash). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> HitActorsThisDash;

	/** The root motion montage playing for this dash (null for code-driven dashes). */
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveDashMontage;

	bool bAppliedRootMotionScale = false;

	bool bChangedCollision = false;
	TEnumAsByte<ECollisionResponse> SavedPawnResponse = ECR_Block;
};
