// StatusEffectComponent.h
// Timed status effects and crowd control on a character (enemies). Every effect has a Source name:
// the same source refreshes its own timer (keeping the stronger value); different sources don't stack,
// the strongest active one wins.
//
//   Slow        : moves slower (0.2 = 20% slower)
//   Stun        : can't move or act. Pauses the AI (behavior tree) and interrupts its current attack montage
//   Root        : can't move, CAN still attack (AI keeps running)
//   Stagger     : short flinch: interrupts the current attack and pauses the AI briefly (plays Stagger Montage)
//   Taunt       : forced to target the taunter (writes it into the Taunt Target Key blackboard key)
//   Armor Break : Defense lowered by a percent (Health component)
//   Weaken      : healing received lowered by a percent (Health component)
//   Knockback   : instant launch away from a point, stunned until it lands
//
// Immunities (tick on the component in BP_EliteEnemyBase / BP_BossEnemyBase): Displacement (knockback,
// pulls), Stun, Root, Stagger, Taunt. With Stagger When Immune ticked, a blocked knockback / stun
// becomes a short stagger instead (the usual way to give elites and bosses a lighter reaction).
//
// Movement speed: this component owns the character's speed while effects are active.
//   Max Walk Speed = Base Move Speed x (0 if stunned / rooted, else 1 - strongest slow).
//   Anything that changes the character's normal speed (Start / Stop Sprint) must call Set Base Move
//   Speed instead of setting Max Walk Speed directly.
//
// Needs "AIModule" and "GameplayTasks" in the module's Build.cs (for the AI controller / blackboard).
//
// Drop into: Source/PathfinderOtherEarth/Combat/StatusEffectComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "StatusEffectComponent.generated.h"

class ACharacter;
class UCharacterMovementComponent;
class UAnimMontage;

UENUM(BlueprintType)
enum class EStatusEffect : uint8
{
	Slow,
	Stun,
	Root,
	Stagger,
	Taunt,
	ArmorBreak UMETA(DisplayName = "Armor Break"),
	Weaken
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStatusEffectsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStatusEffectEvent, EStatusEffect, Effect, FName, Source);

UCLASS(Blueprintable, ClassGroup = (Pathfinder), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API UStatusEffectComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStatusEffectComponent();

	/** Returns the actor's status effect component, or None. */
	UFUNCTION(BlueprintPure, Category = "Status Effects")
	static UStatusEffectComponent* FindStatusEffects(const AActor* Actor);

	// ------------------------------------------------------------------
	// Applying effects (each returns false if resisted / immune)
	// ------------------------------------------------------------------

	/** Slows movement by Strength (0.2 = 20% slower) for Duration seconds. */
	UFUNCTION(BlueprintCallable, Category = "Status Effects")
	bool ApplySlow(FName Source, float Strength, float Duration);

	UFUNCTION(BlueprintCallable, Category = "Status Effects")
	bool ApplyStun(FName Source, float Duration);

	UFUNCTION(BlueprintCallable, Category = "Status Effects")
	bool ApplyRoot(FName Source, float Duration);

	/** Short flinch. Duration ~0.3 - 0.5 s. */
	UFUNCTION(BlueprintCallable, Category = "Status Effects")
	bool ApplyStagger(FName Source, float Duration = 0.4f);

	UFUNCTION(BlueprintCallable, Category = "Status Effects")
	bool ApplyTaunt(FName Source, AActor* Taunter, float Duration);

	/** Defense lowered by Percent (0.3 = 30%) for Duration seconds. */
	UFUNCTION(BlueprintCallable, Category = "Status Effects")
	bool ApplyArmorBreak(FName Source, float Percent, float Duration);

	/** Healing received lowered by Percent (0.4 = 40%) for Duration seconds. */
	UFUNCTION(BlueprintCallable, Category = "Status Effects")
	bool ApplyWeaken(FName Source, float Percent, float Duration);

	/**
	 * Launches the character away from From Location: Force = horizontal speed (cm/s), Lift = upward speed.
	 * Stunned while airborne (ends shortly after landing, or after Max Air Stun at most).
	 */
	UFUNCTION(BlueprintCallable, Category = "Status Effects")
	bool ApplyKnockback(FVector FromLocation, float Force, float Lift);

	UFUNCTION(BlueprintCallable, Category = "Status Effects")
	void RemoveEffect(EStatusEffect Effect, FName Source);

	/** Ends everything (death, debug). */
	UFUNCTION(BlueprintCallable, Category = "Status Effects")
	void ClearAllEffects();

	// ------------------------------------------------------------------
	// Queries
	// ------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Status Effects")
	bool HasEffect(EStatusEffect Effect) const;

	/** Strongest active value of an effect (slow / armor break / weaken percent; 0 if none). */
	UFUNCTION(BlueprintPure, Category = "Status Effects")
	float GetEffectStrength(EStatusEffect Effect) const;

	/** Stunned, staggered or in the air from a knockback: can't move or act. */
	UFUNCTION(BlueprintPure, Category = "Status Effects")
	bool IsIncapacitated() const;

	UFUNCTION(BlueprintPure, Category = "Status Effects")
	bool IsSlowed() const { return HasEffect(EStatusEffect::Slow); }

	UFUNCTION(BlueprintPure, Category = "Status Effects")
	AActor* GetTauntTarget() const { return TauntTarget.Get(); }

	/** 0 when stunned / rooted, else 1 - strongest slow. */
	UFUNCTION(BlueprintPure, Category = "Status Effects")
	float GetMoveSpeedMultiplier() const;

	// ------------------------------------------------------------------
	// Movement speed
	// ------------------------------------------------------------------

	/** Use this instead of setting Max Walk Speed directly (Start / Stop Sprint), so effects stay applied. */
	UFUNCTION(BlueprintCallable, Category = "Status Effects|Movement")
	void SetBaseMoveSpeed(float NewBaseSpeed);

	UFUNCTION(BlueprintPure, Category = "Status Effects|Movement")
	float GetBaseMoveSpeed() const { return BaseMoveSpeed; }

	// ------------------------------------------------------------------
	// Events
	// ------------------------------------------------------------------

	/** Anything was added, refreshed or ended. Overhead icons / tint can bind this. */
	UPROPERTY(BlueprintAssignable, Category = "Status Effects|Events")
	FOnStatusEffectsChanged OnStatusEffectsChanged;

	/** A new effect started (not a refresh). Hook "STUNNED!" text, stars, sounds here. */
	UPROPERTY(BlueprintAssignable, Category = "Status Effects|Events")
	FOnStatusEffectEvent OnEffectApplied;

	/** An effect ended or was removed. */
	UPROPERTY(BlueprintAssignable, Category = "Status Effects|Events")
	FOnStatusEffectEvent OnEffectEnded;

	/** Blocked by an immunity (e.g. a boss ignoring knockback). Hook an "IMMUNE" popup here. */
	UPROPERTY(BlueprintAssignable, Category = "Status Effects|Events")
	FOnStatusEffectEvent OnEffectResisted;

	// ------------------------------------------------------------------
	// Immunities (set per enemy Blueprint)
	// ------------------------------------------------------------------

	/** Knockback and pulls. Tick on elites and bosses. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status Effects|Immunity")
	bool bImmuneToDisplacement = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status Effects|Immunity")
	bool bImmuneToStun = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status Effects|Immunity")
	bool bImmuneToRoot = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status Effects|Immunity")
	bool bImmuneToStagger = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status Effects|Immunity")
	bool bImmuneToTaunt = false;

	/** A blocked knockback or stun becomes a short stagger instead (unless also immune to stagger). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status Effects|Immunity")
	bool bStaggerWhenImmune = true;

	// ------------------------------------------------------------------
	// Tuning
	// ------------------------------------------------------------------

	/** Optional flinch animation played on Stagger. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status Effects|Tuning")
	TObjectPtr<UAnimMontage> StaggerMontage;

	/** Stagger length used when a blocked knockback / stun turns into a stagger. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status Effects|Tuning", meta = (ClampMin = "0.05", Units = "s"))
	float ImmuneStaggerDuration = 0.3f;

	/** Longest a knockback can keep the enemy stunned in the air. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status Effects|Tuning", meta = (ClampMin = "0.1", Units = "s"))
	float MaxAirStun = 1.5f;

	/** Extra stun after landing from a knockback (a "getting up" beat). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status Effects|Tuning", meta = (ClampMin = "0.0", Units = "s"))
	float KnockbackLandingStun = 0.2f;

	/**
	 * Blackboard key (Object) the enemy's behavior tree uses as its target. While taunted it is set to the
	 * taunter and restored afterwards. Leave None if the AI doesn't use a blackboard target.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status Effects|Tuning")
	FName TauntTargetKey = NAME_None;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FActiveEffect
	{
		float Strength = 0.f;
		double ExpireTime = 0.0;
	};

	bool AddEffect(EStatusEffect Effect, FName Source, float Strength, float Duration);
	bool TryStaggerInstead(EStatusEffect Blocked, FName Source);

	ACharacter* GetCharacter() const;
	UCharacterMovementComponent* GetMovement() const;
	double Now() const;

	/** Re-applies everything derived from the active effects (speed, AI pause, defense, healing, taunt). */
	void RefreshState();
	void PurgeExpired();
	void ScheduleNextExpiry();

	void SetAIPaused(bool bPause);
	void InterruptCurrentAction(bool bPlayStagger);
	void SetTauntActive(bool bActive);

	UFUNCTION()
	void HandleLanded(const FHitResult& Hit);

	UFUNCTION()
	void HandleOwnerDeath(AActor* Killer);

	TMap<EStatusEffect, TMap<FName, FActiveEffect>> Effects;

	/** Normal Max Walk Speed (read at BeginPlay, then set via Set Base Move Speed). */
	float BaseMoveSpeed = 0.f;

	bool bAIPaused = false;
	bool bTauntApplied = false;
	bool bOwnerDead = false;
	TWeakObjectPtr<AActor> TauntTarget;
	TWeakObjectPtr<UObject> PreTauntTarget;

	FTimerHandle ExpireTimer;
};
