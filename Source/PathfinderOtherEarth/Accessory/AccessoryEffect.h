// AccessoryEffect.h
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffect.h
//
// Base for accessory behaviour objects (the row's Effect column).
// Blueprint children override On Acquired / On Stack Changed.
// C++ children override NativeOnAcquired / NativeOnStackChanged (e.g. UAccessoryEffect_MomentumSigil).
//
// Combat:
//   Get Damage Bonus / Multiplier   changes a hit just before it lands. Must not change anything itself: the hit can still be blocked.
//   On Hit Landed                   a weapon or skill hit did damage. Never fires for damage dealt by an accessory, so no endless chains.
//   On Kill                         the player killed something, no matter how.
// Helpers for C++ children: the row's numbers, buffs that end on their own, damage, nearby enemies, effect and sound.

#pragma once

#include "CoreMinimal.h"
#include "Accessory/AccessoryTypes.h"
#include "Combat/PathfinderCombatTypes.h"
#include "TimerManager.h"
#include "UObject/Object.h"
#include "AccessoryEffect.generated.h"

class UAccessoryManagerComponent;
class UHealthComponent;
class UNiagaraSystem;
class USkillComponent;
class USoundBase;
class UStatsManagerComponent;

UCLASS(Abstract, Blueprintable, BlueprintType)
class PATHFINDEROTHEREARTH_API UAccessoryEffect : public UObject
{
	GENERATED_BODY()

public:
	/** Called by the manager right after construction, before NotifyAcquired. */
	void InitializeEffect(UAccessoryManagerComponent* InManager, FName InAccessoryID);

	/** Internal (Accessory Manager): first pickup. Runs the C++ hook, then the Blueprint event. */
	void NotifyAcquired();

	/** Internal (Accessory Manager): another copy picked up. Runs the C++ hook, then the Blueprint event. */
	void NotifyStackChanged(int32 NewStackCount);

	/** First time the player picks up this accessory. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Accessory Effect")
	void OnAcquired();

	/** Player picked up another copy. NewStackCount includes the new copy. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Accessory Effect")
	void OnStackChanged(int32 NewStackCount);

	// ------------------------------------------------------------------
	// Combat
	// ------------------------------------------------------------------

	/** "+X% damage" for this hit as a fraction. The bonuses of all accessories are added together. */
	virtual float GetDamageBonus(const FDamageInfo& Hit, const AActor* Target) const { return 0.f; }

	/** A multiplier of its own on top of the bonuses. Only for trade-offs (Glass Pact). */
	virtual float GetDamageMultiplier(const FDamageInfo& Hit, const AActor* Target) const { return 1.f; }

	/** Internal (Accessory Manager). Runs the C++ hook, then the Blueprint event. */
	void NotifyHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage);
	void NotifyKill(AActor* Victim);

	/** A weapon or skill hit of the player did damage. Final Damage is after the target's Defense. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Accessory Effect")
	void OnHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage);

	/** The player killed something: weapon, skill or accessory. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Accessory Effect")
	void OnKill(AActor* Victim);

	/** Magnitude + Per Stack for each extra copy, never above Max Magnitude (0 = no limit). */
	static float ComputeAmount(float Magnitude, float PerStack, float MaxMagnitude, int32 Stacks);

	UFUNCTION(BlueprintPure, Category = "Accessory Effect")
	UAccessoryManagerComponent* GetAccessoryManager() const { return OwningManager; }

	/** The actor that owns the accessory manager (the player). */
	UFUNCTION(BlueprintPure, Category = "Accessory Effect")
	AActor* GetOwningActor() const;

	UFUNCTION(BlueprintPure, Category = "Accessory Effect")
	FName GetAccessoryID() const { return AccessoryID; }

	/** Current stack count of this accessory. */
	UFUNCTION(BlueprintPure, Category = "Accessory Effect")
	int32 GetStackCount() const;

	/** Gives Blueprint children world context (timers, spawning, traces). */
	virtual UWorld* GetWorld() const override;

protected:
	/** C++ children: first pickup. */
	virtual void NativeOnAcquired() {}

	/** C++ children: another copy picked up. */
	virtual void NativeOnStackChanged(int32 NewStackCount) {}

	/** C++ children: see On Hit Landed / On Kill. */
	virtual void NativeOnHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage) {}
	virtual void NativeOnKill(AActor* Victim) {}

	/** C++ children: the buff from Start Timed Stats ran out. */
	virtual void NativeOnTimedStatsEnded() {}

	// ------------------------------------------------------------------
	// Helpers
	// ------------------------------------------------------------------

	/** This accessory's row. An empty one if it is missing, so every number reads 0. */
	const FAccessoryData& GetRow() const;

	/** The row's Magnitude for the copies held now. */
	float GetAmount() const;

	double Now() const;
	USkillComponent* GetSkills() const;
	UStatsManagerComponent* GetStats() const;
	UHealthComponent* GetHealth() const;

	/** True, and the wait starts again, if the row's Internal Cooldown has passed since the last time. */
	bool TryStartCooldown();

	bool IsDashing() const;

	/**
	 * Stat changes (Base Value) that end by themselves. Calling it again replaces the old ones and restarts the time.
	 * They never start or end during a dash: the Warrior's Charge puts back the speed it started with, which would undo or keep the buff.
	 */
	void StartTimedStats(const TArray<FStatModifier>& Changes, float Duration);

	/** Living enemies around a point, nearest first. */
	TArray<AActor*> FindEnemies(const FVector& Origin, float Radius) const;

	/** Damage from the accessory itself. Defense applies; no crit, no accessory bonuses, hardly any stagger. */
	bool DealDamage(AActor* Target, float Amount) const;

	/** The row's Trigger FX and Trigger Sound. */
	void PlayTrigger(const FVector& Location);

private:
	void ApplyTimedStats();
	void EndTimedStats();

	TArray<FStatModifier> TimedStats;
	float TimedDuration = 0.f;
	bool bTimedStatsActive = false;
	bool bTimedStatsChanged = false;
	FTimerHandle ApplyTimer;
	FTimerHandle EndTimer;
	double CooldownEnds = 0.0;

	UPROPERTY()
	TObjectPtr<UNiagaraSystem> LoadedFX = nullptr;

	UPROPERTY()
	TObjectPtr<USoundBase> LoadedSound = nullptr;

	UPROPERTY()
	TObjectPtr<UAccessoryManagerComponent> OwningManager = nullptr;

	UPROPERTY()
	FName AccessoryID;
};
