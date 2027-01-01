// SkillBase.h
// Parent of every class skill (dash, basic, ultimate).
// USkillComponent creates one instance per equipped skill and calls CanActivate / ActivateSkill.
// Children: C++ (e.g. USkill_Dash, USkill_MarkedDagger) or Blueprint. A skill must call End Skill
// when its action is finished (lasting effects like a mark can outlive the skill being "active").
//
// Hold To Aim (ticked in the skill's DT_SkillsCPP row):
//   - Tap Threshold 0   : the indicator shows as soon as the key is pressed (Rain of Arrows).
//   - Tap Threshold > 0 : releasing before it is a TAP = quick cast with no indicator (Blink, Arcane Bolt).
//                         Holding past it shows the indicator; releasing casts there.
//   - Indicator Shape   : Circle = ground spot under the crosshair, Line = rectangle from the player,
//                         Cone = wedge from the player (depth = row Radius, width = row Spread Angle).
//   - Lock Movement While Aiming / Face Aim While Aiming: per skill, in the Blueprint child's Class Defaults.
//
// Drop into: Source/PathfinderOtherEarth/Skills/SkillBase.h

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Items/PathfinderTypes.h"
#include "Combat/PathfinderCombatTypes.h"
#include "Combat/CombatFX.h"
#include "SkillBase.generated.h"

class ACharacter;
class AController;
class USkillComponent;
class ASkillTargetIndicator;

/** Where the Hold To Aim indicator is drawn. */
UENUM(BlueprintType)
enum class EAimIndicatorShape : uint8
{
	Circle UMETA(DisplayName = "Circle (ground spot under crosshair)"),
	Line   UMETA(DisplayName = "Line (rectangle from the player)"),
	Cone   UMETA(DisplayName = "Cone (wedge from the player)")
};

UCLASS(Abstract, Blueprintable, BlueprintType)
class PATHFINDEROTHEREARTH_API USkillBase : public UObject
{
	GENERATED_BODY()

public:
	/** Called by USkillComponent right after it creates this skill. */
	void InitSkill(USkillComponent* InComponent, FName InSkillRow, ESkillSlot InSlot, const FSkillDefinition& InDefinition);

	/** Gives Blueprint children a world, so Delay, timers and Spawn Actor work inside skills. */
	virtual UWorld* GetWorld() const override;

	/** Extra checks before the skill can start (cooldown is already checked by the component). */
	UFUNCTION(BlueprintNativeEvent, Category = "Skill")
	bool CanActivate() const;

	/** Runs the skill. The cooldown has already started. Call End Skill when the skill is finished. */
	UFUNCTION(BlueprintNativeEvent, Category = "Skill")
	void ActivateSkill();

	/** EventPoint is in world space. Mesh anchors resolve the equipped weapon at playback. */
	UFUNCTION(BlueprintCallable, Category="Skill|FX")
	void PlaySkillFX(ECombatFXEvent Event, FVector EventPoint) const;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> CombatFXTable;

	/**
	 * Called by the Skill Component on every key press BEFORE the cooldown check. Return true if this press was
	 * used as a recast (e.g. Death's Embrace teleport): then no charge is spent and the skill isn't cast again.
	 * Default: false (no recast).
	 */
	virtual bool TryRecast() { return false; }

	/** Marks the skill as finished. Safe to call more than once. */
	UFUNCTION(BlueprintCallable, Category = "Skill")
	void EndSkill();

	/** Plays the Montage from this skill's DT_SkillsCPP row, if one is set. Returns its length (0 if none). */
	UFUNCTION(BlueprintCallable, Category = "Skill")
	float PlaySkillMontage(float PlayRate = 1.f);

	/** Row value with this slot's skill modifiers applied: (Base + Flat) x (1 + Percent). */
	UFUNCTION(BlueprintPure, Category = "Skill")
	float GetModifiedValue(ESkillStat Stat, float BaseValue) const;

	// ------------------------------------------------------------------
	// Damage
	// ------------------------------------------------------------------

	/**
	 * Skill damage with the owner's stats:
	 *   BaseDamage x (1 + (Attack Damage - 1) x AttackDamageScaling) x variance roll
	 *   (Roll Damage Variance, e.g. 0.9 - 1.1, Project Settings > Game > Balance)
	 *   then a crit roll (Critical Rate chance, Critical Damage multiplier) ONLY if Can Crit is true
	 *   AND the player has the Skill.CanCrit tag (abilities never crit by default).
	 * Returns raw damage before the target's Defense / marks.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skill|Damage")
	float ComputeSkillDamage(float BaseDamage, float AttackDamageScaling, bool bCanCrit, bool& bIsCritical);

	/**
	 * Computes skill damage (see Compute Skill Damage) and sends it to the target's Health Component.
	 * Returns false if the target can't be damaged (no health component, dead, invincible).
	 * Final Damage is after the target's marks and Defense.
	 * If the row has Heal Per Hit, the player heals that share of their max health for every enemy damaged.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skill|Damage")
	bool ApplySkillDamage(AActor* Target, float BaseDamage, float AttackDamageScaling, bool bCanCrit,
		EDamageResponse Response, float& FinalDamage, bool& bIsCritical);

	// ------------------------------------------------------------------
	// Aiming
	// ------------------------------------------------------------------

	/** World point under the crosshair: camera trace up to Range (end of the trace if nothing is hit). */
	UFUNCTION(BlueprintPure, Category = "Skill|Aim")
	FVector GetCrosshairAimPoint(float Range) const;

	/**
	 * Ground point under the crosshair, clamped to Range from the player (pointing past it or at the sky
	 * gives the point at max range in that direction). Used by ground-targeted skills and the aim indicator.
	 */
	UFUNCTION(BlueprintPure, Category = "Skill|Aim")
	FVector GetGroundTargetLocation(float Range) const;

	/**
	 * Where the equipped weapon's ranged mesh fires from: its "Muzzle" socket, else the mesh itself, else
	 * the character's chest. Use as the start of tracers / shots fired "from the gun" (Ricochet, Curtain Call).
	 */
	UFUNCTION(BlueprintPure, Category = "Skill|Aim")
	FVector GetRangedMuzzleLocation() const;

	// ------------------------------------------------------------------
	// Targeting
	// ------------------------------------------------------------------

	/** A living enemy: has a Health component, isn't dead, isn't the player (or anything player-controlled). */
	UFUNCTION(BlueprintPure, Category = "Skill|Targeting")
	bool IsValidEnemy(const AActor* Actor) const;

	/**
	 * The closest living enemy within Range of Origin that Origin can see (walls block, other characters don't).
	 * Enemies in Exclude are skipped (e.g. ones a chain already hit). None if there is none.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skill|Targeting", meta = (AutoCreateRefTerm = "Exclude"))
	AActor* FindNearestVisibleEnemy(FVector Origin, float Range, const TArray<AActor*>& Exclude) const;

	/**
	 * The living enemy with the LEAST health within Range of Origin that Origin can see (walls block).
	 * Use Health Percent: compare health as a share of max health instead of raw health points.
	 * Enemies in Exclude are skipped. None if there is none. (Open Season retargets with this.)
	 */
	UFUNCTION(BlueprintCallable, Category = "Skill|Targeting", meta = (AutoCreateRefTerm = "Exclude"))
	AActor* FindLowestHealthVisibleEnemy(FVector Origin, float Range, bool bUseHealthPercent, const TArray<AActor*>& Exclude) const;

	/**
	 * The living enemy closest to the CROSSHAIR (smallest angle from the camera's view direction), within
	 * Range of the player and at most Max Angle degrees off the crosshair, that the player can see.
	 * None if there is none. (Open Season's lock-on uses this.)
	 */
	UFUNCTION(BlueprintCallable, Category = "Skill|Targeting")
	AActor* FindEnemyNearestCrosshair(float Range, float MaxAngle) const;

	/** True when movement input deliberately asks to dash backward or sideways relative to the camera. */
	static bool IsDashEscapeInput(const FVector& MovementInput, const FVector& CameraForward);

	/** A living, visible enemy near camera center and within this dash's travel distance. */
	AActor* FindCameraDashAssistTarget(float MaxTravelDistance, float& OutEdgeDistance) const;

	/** True if nothing solid (level geometry) is between From and the target's center. */
	bool HasLineOfSight(const FVector& From, const AActor* Target) const;

	/**
	 * Teleports the player right behind Target (on the ground, facing it; the camera turns to face it too).
	 * Tries behind first, then the sides, then the front; skips spots behind a wall or with no room.
	 * Returns false if no spot works (the player stays put).
	 */
	UFUNCTION(BlueprintCallable, Category = "Skill|Targeting")
	bool TeleportBehindTarget(AActor* Target);

	/** Hold To Aim: true while the key is held and the indicator is showing. */
	UFUNCTION(BlueprintPure, Category = "Skill|Aim")
	bool IsTargeting() const { return bIsTargeting; }

	/**
	 * Hold To Aim: seconds the key has been held so far (the tap window counts). 0 when not aiming.
	 * For charge-up skills and their UI (Marksman's Shot).
	 */
	UFUNCTION(BlueprintPure, Category = "Skill|Aim")
	float GetCurrentAimHoldTime() const;

	/**
	 * Where the hold-to-aim indicator was when the key was released. Returns false (and leaves
	 * OutLocation untouched) if the skill wasn't aimed (a tap / quick cast). Call once in Activate Skill; it clears itself.
	 * Circle skills get the ground spot. Line skills get the crosshair point the line was aimed at.
	 */
	UFUNCTION(BlueprintCallable, Category = "Skill|Aim")
	bool ConsumeAimedLocation(FVector& OutLocation);

	/** Seconds the key must be held before the indicator shows. 0 = shows right away (no tap cast). */
	float GetTapThreshold() const { return TapThreshold; }

	/** True = the cooldown starts when the skill ENDS (summons, buffs), not when it is cast. */
	bool StartsCooldownOnEnd() const { return bCooldownStartsOnEnd; }

	/** True = pressing M1 / M2 ends this skill early (e.g. the Warrior's charge). */
	bool EndsOnAttackInput() const { return bEndOnAttackInput; }

	/** Internal (Skill Component): the skill's key was released while the skill is running (held skills). */
	void NotifyInputReleased();

	/** Internal (Skill Component): show / hide the aim indicator. */
	void BeginTargeting();
	void EndTargeting(bool bKeepAimedLocation);

	// ------------------------------------------------------------------
	// Getters
	// ------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Skill")
	bool IsActive() const { return bIsActive; }

	UFUNCTION(BlueprintPure, Category = "Skill")
	ACharacter* GetOwningCharacter() const;

	UFUNCTION(BlueprintPure, Category = "Skill")
	USkillComponent* GetSkillComponent() const { return OwningComponent; }

	UFUNCTION(BlueprintPure, Category = "Skill")
	ESkillSlot GetSlot() const { return Slot; }

	UFUNCTION(BlueprintPure, Category = "Skill")
	FName GetSkillRow() const { return SkillRow; }

	UFUNCTION(BlueprintPure, Category = "Skill")
	const FSkillDefinition& GetDefinition() const { return Definition; }

	/** Internal: the component calls this right before ActivateSkill. */
	void MarkActive() { bIsActive = true; }

	/** Internal: the component calls this before throwing the skill away (kit rebuilt, player removed). */
	void NotifyRemoved();

protected:
	/** Blueprint hook: runs whenever the skill ends (finished normally or cut short). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Skill")
	void OnSkillEnded();

	/** Blueprint hook: Hold To Aim started (e.g. bow-draw sound, hand glow). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Skill|Aim")
	void OnTargetingStarted();

	/** Blueprint hook: Hold To Aim ended. Confirmed = released to cast; false = cancelled. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Skill|Aim")
	void OnTargetingEnded(bool bConfirmed);

	/** C++ hook for children: clean up (timers, tags, movement) when the skill ends. */
	virtual void NativeOnSkillEnded() {}

	/** C++ hook for children: clean up lasting effects (e.g. remove a mark) when the skill is removed. */
	virtual void NativeOnRemoved() {}

	/** C++ hook for held skills (not Hold To Aim): the key was released while the skill runs. */
	virtual void NativeOnInputReleased() {}

	/** Blueprint hook: the key was released while the skill runs. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Skill")
	void OnInputReleased();

	/**
	 * Where the indicator goes while aiming (called 60x a second). Default:
	 *   Circle = Get Ground Target Location (row Range), Line = Get Crosshair Aim Point (row Range).
	 * Children override it to add rules (Blink stops the circle at walls).
	 */
	virtual FVector ComputeAimLocation() const;

	/** Line indicator: how long the rectangle is in Direction (row Range, shortened by walls). */
	virtual float ComputeLineLength(const FVector& FlatDirection) const;

	/**
	 * Charge-up skills: how long the key was held before the aimed release (the tap window counts).
	 * Returns it once, then 0. A tap (no indicator) returns 0. Call in Activate Skill.
	 */
	float ConsumeAimHoldTime();

	/**
	 * Makes a trace ignore the player AND everything they carry: actors attached to them and actors
	 * they own (weapons). Use for every aim / path trace so the player's own weapons never block it.
	 */
	void IgnoreOwnerAndGear(FCollisionQueryParams& Params) const;

	/**
	 * Settings for "world" traces (ground, walls, landing spots): hits whatever the player's capsule
	 * would bump into (static AND movable level geometry, any Blueprint floor), skips triggers,
	 * enemies and the player's own gear. Returns the trace channel to use with Params / Responses.
	 */
	ECollisionChannel GetWorldTraceSettings(FCollisionQueryParams& Params, FCollisionResponseParams& Responses) const;

	/**
	 * Off (default): the cooldown starts the moment the skill is cast.
	 * On: the cooldown starts when the skill ends (End Skill), for lasting skills like summons. The skill
	 * can't be cast again while it is still running.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill")
	bool bCooldownStartsOnEnd = false;

	/** Pressing M1 / M2 (Notify Attack Input on the Skill Manager) ends this skill early. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill")
	bool bEndOnAttackInput = false;

	/**
	 * Hold To Aim: marker shown while aiming. Circle: sized to the row's Radius. Line: Radius x 2 wide.
	 * Cone: Radius deep, Spread Angle wide.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Aim")
	TSubclassOf<ASkillTargetIndicator> TargetIndicatorClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Aim")
	EAimIndicatorShape IndicatorShape = EAimIndicatorShape::Circle;

	/**
	 * Hold To Aim: release before this many seconds = tap (quick cast, no indicator).
	 * 0 = the indicator shows the moment the key is pressed.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Aim", meta = (ClampMin = "0.0", Units = "s"))
	float TapThreshold = 0.f;

	/** While the indicator shows, WASD does nothing (the mouse still turns the camera and character). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Aim")
	bool bLockMovementWhileAiming = false;

	/** While the indicator shows, the character turns to face where the camera looks. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill|Aim")
	bool bFaceAimWhileAiming = false;

	UPROPERTY(Transient)
	TObjectPtr<USkillComponent> OwningComponent;

	UPROPERTY(Transient)
	FName SkillRow;

	UPROPERTY(Transient)
	ESkillSlot Slot = ESkillSlot::Dash;

	UPROPERTY(Transient)
	FSkillDefinition Definition;

private:
	void UpdateTargeting();
	void SetAimMovementMode(bool bEnable);

	bool bIsActive = false;

	bool bIsTargeting = false;
	bool bHasAimedLocation = false;
	FVector AimedLocation = FVector::ZeroVector;
	FTimerHandle TargetingTimer;

	/** World time the indicator appeared, and how long the last aimed cast was held (charge-up skills). */
	double TargetingStartTime = 0.0;
	float LastAimHoldTime = 0.f;

	// Movement settings changed while aiming, restored when aiming ends.
	bool bAimModeApplied = false;
	bool bSavedOrientRotationToMovement = false;
	bool bSavedUseControllerDesiredRotation = false;
	TWeakObjectPtr<AController> LockedController;

	UPROPERTY(Transient)
	TObjectPtr<ASkillTargetIndicator> TargetIndicator;
};
