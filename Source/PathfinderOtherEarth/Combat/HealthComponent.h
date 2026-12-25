// HealthComponent.h
// Health, Defense and death for anything that can be hit (player and enemies).
// Replaces the health half of BPC_CombatSystem; BPC_CombatSystem becomes a data-only child of this class.
//
// Max Health and Defense are NOT stored here as base values: they are read from the owner's
// StatsManagerComponent (BPC_StatsManager / BPC_EnemyStatsManager) and refreshed automatically
// whenever that component fires On Stats Changed.
//
// Death Defiance: when Can Use Death Defiance is ticked (player only) and a lethal hit lands,
// one charge from the Meta subsystem is used instead of dying. Heal amount and the short
// invulnerability window are set in Project Settings > Game > Meta Progression.
//
// Barrier: a temporary shield on top of health (Paladin's Radiant Strike, future accessories). Damage hits the
// barrier first (after Defense), then health. Capped at Max Barrier Fraction x Max Health; starts fading
// Barrier Decay Delay seconds after the last gain. Cleared on death.
//
// Drop into: Source/PathfinderOtherEarth/Combat/HealthComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PathfinderCombatTypes.h"
#include "HealthComponent.generated.h"

class UHealthComponent;
class UStatsManagerComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHealthChangedSignature, UHealthComponent*, HealthComponent, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDamagedSignature, const FDamageInfo&, DamageInfo, float, FinalDamage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeathSignature, AActor*, Killer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeathDefiedSignature, int32, ChargesRemaining);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDamageTakenModifiersChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDamageBlockedSignature, const FDamageInfo&, DamageInfo, float, BlockedDamage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBarrierChangedSignature, float, CurrentBarrier, float, MaxBarrier);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnDealtDamageSignature, AActor*, Target, const FDamageInfo&, DamageInfo, float, FinalDamage);

UCLASS(Blueprintable, ClassGroup = (Pathfinder), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	// ------------------------------------------------------------------
	// Lookup (replaces the BPI_Damageable interface)
	// ------------------------------------------------------------------

	/** Returns the actor's health component, or None if it can't be damaged. Use Is Valid on the result. */
	UFUNCTION(BlueprintPure, Category = "Health")
	static UHealthComponent* FindHealthComponent(const AActor* Actor);

	// ------------------------------------------------------------------
	// Damage & healing
	// ------------------------------------------------------------------

	/**
	 * Applies one hit. Final Damage = Amount x Damage Taken Multiplier x 100 / (Defense + 100).
	 * The attacker's accessories can raise Amount first, and hear about the hit (and the kill) afterwards.
	 * Does nothing (returns false) if already dead or invincible.
	 * Fires On Damaged, On Health Changed, and On Death when health reaches 0
	 * (or On Death Defied instead, if a Death Defiance charge was used).
	 */
	UFUNCTION(BlueprintCallable, Category = "Health", meta = (ReturnDisplayName = "Was Damaged"))
	bool TakeDamage(const FDamageInfo& DamageInfo, float& FinalDamage);

	/**
	 * Adds health, capped at Max Health. Healing reductions (Weaken) lower the amount first.
	 * Does nothing when dead. Returns the new current health. Enemy heal skills should call this.
	 */
	UFUNCTION(BlueprintCallable, Category = "Health", meta = (ReturnDisplayName = "New Health"))
	float Heal(float Amount);

	/**
	 * Re-reads Max Health and Defense from the stats component. Gaining Max Health also heals
	 * by the same amount; losing it never kills. Runs automatically on On Stats Changed.
	 */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void RecalculateDefensiveStats();

	/**
	 * Pays health as a COST (Dark Knight skills): ignores Defense, marks and invincibility, never kills (stops at
	 * 1 HP) and doesn't fire On Damaged (no hit reaction / damage number). Returns the new current health.
	 */
	UFUNCTION(BlueprintCallable, Category = "Health", meta = (ReturnDisplayName = "New Health"))
	float SpendHealth(float Amount);

	// ------------------------------------------------------------------
	// Barrier (temporary shield on top of health)
	// ------------------------------------------------------------------

	/** Adds barrier (capped at Get Max Barrier) and restarts the fade delay. Does nothing when dead. Returns the new barrier. */
	UFUNCTION(BlueprintCallable, Category = "Health|Barrier", meta = (ReturnDisplayName = "New Barrier"))
	float AddBarrier(float Amount);

	/** Removes all barrier. */
	UFUNCTION(BlueprintCallable, Category = "Health|Barrier")
	void ClearBarrier();

	UFUNCTION(BlueprintPure, Category = "Health|Barrier")
	float GetBarrier() const { return Barrier; }

	/** Max Barrier Fraction x Max Health. */
	UFUNCTION(BlueprintPure, Category = "Health|Barrier")
	float GetMaxBarrier() const;

	/** Barrier / Max Health (0..1), so a HUD overlay lines up with the health bar. */
	UFUNCTION(BlueprintPure, Category = "Health|Barrier")
	float GetBarrierPercentOfHealth() const;

	/** Barrier went up or down (gain, absorbed a hit, fading, cleared). The HUD binds this. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FOnBarrierChangedSignature OnBarrierChanged;

	/** Sets current health directly (run-state load). Call AFTER the stats component is initialized. */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void RestoreCurrentHealth(float NewCurrentHealth);

	/**
	 * Kills instantly: ignores Defense, invincibility and Death Defiance. Fires On Death (Killer may be None)
	 * like a normal death. For debug commands and kill zones.
	 */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void Kill(AActor* Killer);

	/** Invincible actors ignore Take Damage (dodge i-frames, cutscenes, debug). */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void SetInvincible(bool bNewInvincible);

	// ------------------------------------------------------------------
	// Damage taken modifiers (marks, vulnerability...)
	// ------------------------------------------------------------------

	/**
	 * Adds or replaces a "takes extra damage" effect from one source (e.g. "MarkedDagger").
	 * Bonus is a fraction: 0.2 = +20% damage taken. Cleared automatically on death.
	 */
	UFUNCTION(BlueprintCallable, Category = "Health|Modifiers")
	void SetDamageTakenModifier(FName Source, float Bonus);

	UFUNCTION(BlueprintCallable, Category = "Health|Modifiers")
	void RemoveDamageTakenModifier(FName Source);

	UFUNCTION(BlueprintPure, Category = "Health|Modifiers")
	bool HasDamageTakenModifier(FName Source) const;

	/** 1 + every active bonus (never below 0). Take Damage multiplies incoming damage by this. */
	UFUNCTION(BlueprintPure, Category = "Health|Modifiers")
	float GetDamageTakenMultiplier() const;

	/** A mark / vulnerability was added or removed. Overhead icons can bind this. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FOnDamageTakenModifiersChanged OnDamageTakenModifiersChanged;

	// ------------------------------------------------------------------
	// Defense reduction (Armor Break) and healing reduction (Weaken)
	// Usually set by the Status Effect component, which handles the timers.
	// Different sources don't stack: the strongest one wins (same rule as slows).
	// ------------------------------------------------------------------

	/** Lowers Defense by Percent (0.3 = 30% less Defense, like armor reduction in LoL). */
	UFUNCTION(BlueprintCallable, Category = "Health|Modifiers")
	void SetDefenseReduction(FName Source, float Percent);

	UFUNCTION(BlueprintCallable, Category = "Health|Modifiers")
	void RemoveDefenseReduction(FName Source);

	/** Defense after reductions: Defense x (1 - strongest reduction). This is what Take Damage uses. */
	UFUNCTION(BlueprintPure, Category = "Health|Modifiers")
	float GetEffectiveDefense() const;

	/** Lowers all healing received by Percent (0.4 = heals 40% less, like Grievous Wounds). */
	UFUNCTION(BlueprintCallable, Category = "Health|Modifiers")
	void SetHealingReduction(FName Source, float Percent);

	UFUNCTION(BlueprintCallable, Category = "Health|Modifiers")
	void RemoveHealingReduction(FName Source);

	/** 1 - strongest healing reduction. Heal multiplies by this. */
	UFUNCTION(BlueprintPure, Category = "Health|Modifiers")
	float GetHealingMultiplier() const;

	// ------------------------------------------------------------------
	// Getters
	// ------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetMaxHealth() const { return MaxHealth; }

	/** Current / Max (0..1), for progress bars. 0 when Max Health is 0. */
	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetDefense() const { return Defense; }

	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsDead() const { return bIsDead; }

	/** True while manually invincible OR inside the post-revive invulnerability window. */
	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsInvincible() const { return bIsInvincible || bDefianceInvulnerable; }

	// ------------------------------------------------------------------
	// Events
	// ------------------------------------------------------------------

	/** Any change to current or max health (damage, heal, stat change, load). Health bars bind this. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FOnHealthChangedSignature OnHealthChanged;

	/** A hit landed. Final Damage is after Defense. Damage numbers and hit reactions bind this. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FOnDamagedSignature OnDamaged;

	/**
	 * A hit was blocked by invincibility (dash i-frames, Divine Shield, revive window...). Blocked Damage is what
	 * it WOULD have done after marks and Defense. Divine Shield adds these up for its explosion.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FOnDamageBlockedSignature OnDamageBlocked;

	/**
	 * Fires on the ATTACKER's health component whenever something it hit took damage (Target = who was hit,
	 * Final Damage after their Defense). Lifesteal (Last Rites) binds this on the player.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FOnDealtDamageSignature OnDealtDamage;

	/** Health reached 0. Killer is the damage's Instigator (may be None). Fires once. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FOnDeathSignature OnDeath;

	/** A lethal hit was cancelled by Death Defiance. Hook revive VFX, sound and HUD charge icons here. */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FOnDeathDefiedSignature OnDeathDefied;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Tick on the PLAYER's health component only. Lets lethal hits use a Death Defiance charge instead of killing. */
	UPROPERTY(EditAnywhere, Category = "Health")
	bool bCanUseDeathDefiance = false;

	/** Most barrier you can hold, as a fraction of Max Health (0.25 = a quarter of your health bar). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Barrier", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float MaxBarrierFraction = 0.25f;

	/** Seconds after the last barrier gain before it starts fading. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Barrier", meta = (ClampMin = "0.0", Units = "s"))
	float BarrierDecayDelay = 3.f;

	/** How fast barrier fades once it starts, as a fraction of Max Health per second (0.05 = 5% per second). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Barrier", meta = (ClampMin = "0.0"))
	float BarrierDecayPerSecond = 0.05f;

private:
	UFUNCTION()
	void HandleStatsChanged();

	void BroadcastHealthChanged();

	/** Called when health hits 0. Uses a charge and revives if possible; returns true if death was prevented. */
	bool TryDeathDefiance();

	/** If this is the player: tells Room Flow how the run ended, before anything reacts to the death. */
	void ReportPlayerDeath(const AActor* Killer, bool bGaveUp) const;

	void EndDefianceInvulnerability();

	/** Barrier fade tick (every Barrier Decay Interval once the delay has passed). */
	void TickBarrierDecay();
	void SetBarrier(float NewBarrier);

	UPROPERTY(Transient)
	TObjectPtr<UStatsManagerComponent> StatsComponent;

	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	float CurrentHealth = 0.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	float MaxHealth = 0.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	float Defense = 0.f;

	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	bool bIsDead = false;

	/** Tick in the Details panel to test without taking damage. */
	UPROPERTY(EditAnywhere, Category = "Health")
	bool bIsInvincible = false;

	/** Separate from bIsInvincible so the revive window never clears a manual/debug invincibility. */
	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	bool bDefianceInvulnerable = false;

	/** False until the stats component has loaded a real base Max Health. Before that, stat changes are ignored. */
	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	bool bHealthInitialized = false;

	/** Source -> bonus fraction (e.g. MarkedDagger -> 0.2). */
	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	TMap<FName, float> DamageTakenModifiers;

	/** Source -> fraction of Defense removed (Armor Break). */
	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	TMap<FName, float> DefenseReductions;

	/** Source -> fraction of healing removed (Weaken). */
	UPROPERTY(VisibleInstanceOnly, Category = "Health")
	TMap<FName, float> HealingReductions;

	static float GetStrongest(const TMap<FName, float>& Map);
	void ClearModifiersOnDeath();

	/** A Restore Current Health that arrived before the stats loaded. Applied on initialization. -1 = none. */
	float PendingRestoredHealth = -1.f;

	FTimerHandle DefianceInvulnerabilityTimer;

	UPROPERTY(VisibleInstanceOnly, Category = "Health|Barrier")
	float Barrier = 0.f;

	FTimerHandle BarrierDecayTimer;
	static constexpr float BarrierDecayInterval = 0.1f;
};
