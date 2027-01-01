// HitReactionComponent.h
// How an enemy reacts to being hit: a light FLINCH most of the time, and a full STAGGER when its POISE breaks.
// Add it to BP_EnemyBase (elites and bosses inherit it, tune their numbers in their own Blueprints).
//
// POISE (industry-standard stagger meter, like Elden Ring / most action games):
//   Every hit removes poise: the hit's Poise Damage (weapons: the attack slot's Stagger Power) or, when the
//   hit has none (skills), Default Poise Damage. When poise reaches 0 the enemy STAGGERS through the Status
//   Effect component (Apply Stagger): its current attack is cancelled, its AI pauses for Stagger Duration and
//   the Status Effect component's Stagger Montage plays. Poise then refills to full.
//   Poise also refills to full after Poise Regen Delay seconds without being hit, so only sustained pressure
//   or heavy hits break it. While already stunned / staggered no poise builds up (no stagger-lock).
//   Hyper armor: while the enemy is mid-attack it only takes Attacking Poise Multiplier of the poise damage
//   (0 = can't be staggered out of its attacks at all).
//   A hit with Damage Response = Stagger breaks poise right away.
//   Tiers: grunts low Max Poise, elites / bosses high (and lower Attacking Poise Multiplier).
//   Immune To Stagger on the Status Effect component still wins (the poise breaks, nothing plays).
//
// FLINCH (light reaction, poise held):
//   Plays the Flinch montage for the side the hit came from (Front = hit came from in front of the enemy).
//   Left / Right / Back fall back to Front when empty. Limited by Flinch Cooldown so rapid hits don't restart it.
//   Skipped while the enemy is attacking unless Flinch While Attacking is ticked.
//   ANIMATION SETUP (when the montages exist): put flinch montages in their OWN slot group, layered on the
//   upper body or additive in the enemy's Anim Blueprint. A montage in the same slot group as the attacks
//   would cancel the attack, and a full-body slot would freeze the legs while the enemy is chasing.
//   No montages yet = everything still runs (poise, stagger, events); empty montage fields are skipped.
//
// Events (bind in Blueprint for hit flash, VFX, sounds, a poise bar): On Flinched, On Poise Broken, On Poise Changed.
//
// Drop into: Source/PathfinderOtherEarth/Combat/HitReactionComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/PathfinderCombatTypes.h"
#include "Engine/DataTable.h"
#include "HitReactionComponent.generated.h"

class UAnimMontage;
class UHealthComponent;

/** Which side of the enemy a hit came from. */
UENUM(BlueprintType)
enum class EHitDirection : uint8
{
	Front,
	Back,
	Left,
	Right
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHitFlinchedSignature, EHitDirection, Direction, AActor*, Attacker);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPoiseBrokenSignature, EHitDirection, Direction, AActor*, Attacker);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPoiseChangedSignature, float, CurrentPoise, float, MaxPoise);

/** Optional per enemy reaction montage overrides. Empty fields retain Blueprint defaults. */
USTRUCT(BlueprintType)
struct FEnemyReactionRow : public FTableRowBase
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reaction")
	TObjectPtr<UAnimMontage> Front;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reaction")
	TObjectPtr<UAnimMontage> Back;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reaction")
	TObjectPtr<UAnimMontage> Left;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reaction")
	TObjectPtr<UAnimMontage> Right;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Reaction")
	TObjectPtr<UAnimMontage> Stagger;
};

UCLASS(Blueprintable, ClassGroup = (Pathfinder), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API UHitReactionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHitReactionComponent();

	/** Returns the actor's hit reaction component, or None. */
	UFUNCTION(BlueprintPure, Category = "Hit Reaction")
	static UHitReactionComponent* FindHitReactions(const AActor* Actor);

	/** Which side of Victim the Attacker is on (Front when either is missing). */
	UFUNCTION(BlueprintPure, Category = "Hit Reaction")
	static EHitDirection GetHitDirection(const AActor* Victim, const AActor* Attacker);

	// ------------------------------------------------------------------
	// Poise (callable from skills / Blueprints)
	// ------------------------------------------------------------------

	/** Removes poise without dealing damage (e.g. a shield bash). Staggers if it breaks. Returns true if it broke. */
	UFUNCTION(BlueprintCallable, Category = "Hit Reaction|Poise", meta = (ReturnDisplayName = "Broke Poise"))
	bool ApplyPoiseDamage(float Amount, AActor* Attacker);

	/** Breaks poise right now: guaranteed stagger (unless immune to stagger), then poise refills. */
	UFUNCTION(BlueprintCallable, Category = "Hit Reaction|Poise")
	void BreakPoise(AActor* Attacker);

	/** Poise back to full. */
	UFUNCTION(BlueprintCallable, Category = "Hit Reaction|Poise")
	void ResetPoise();

	UFUNCTION(BlueprintPure, Category = "Hit Reaction|Poise")
	float GetPoise() const { return CurrentPoise; }

	UFUNCTION(BlueprintPure, Category = "Hit Reaction|Poise")
	float GetMaxPoise() const { return MaxPoise; }

	/** Current / Max (0..1). 1 when Max Poise is 0. */
	UFUNCTION(BlueprintPure, Category = "Hit Reaction|Poise")
	float GetPoisePercent() const;

	// ------------------------------------------------------------------
	// Events
	// ------------------------------------------------------------------

	/** A light hit reaction played (even with no montage set). Hook a hit flash or small VFX here. */
	UPROPERTY(BlueprintAssignable, Category = "Hit Reaction|Events")
	FOnHitFlinchedSignature OnFlinched;

	/** Poise broke and the enemy staggered. Hook a "BREAK" popup, a big hit sound or a camera shake here. */
	UPROPERTY(BlueprintAssignable, Category = "Hit Reaction|Events")
	FOnPoiseBrokenSignature OnPoiseBroken;

	/** Poise went down, broke or refilled. A poise bar under the health bar can bind this. */
	UPROPERTY(BlueprintAssignable, Category = "Hit Reaction|Events")
	FOnPoiseChangedSignature OnPoiseChanged;

	// ------------------------------------------------------------------
	// Flinch tuning
	// ------------------------------------------------------------------

	/** Off = never flinches (poise and stagger still work). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction|Flinch")
	bool bEnableFlinch = true;

	/** Hit from in front. Also used for any side that has no montage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction|Flinch")
	TObjectPtr<UAnimMontage> FlinchFront;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction|Flinch")
	TObjectPtr<UAnimMontage> FlinchBack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction|Flinch")
	TObjectPtr<UAnimMontage> FlinchLeft;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction|Flinch")
	TObjectPtr<UAnimMontage> FlinchRight;

	/** Shortest time between two flinches, so fast hits don't restart the animation every frame. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction|Flinch", meta = (ClampMin = "0.0", Units = "s"))
	float FlinchCooldown = 0.4f;

	/** On = hits can flinch the enemy mid-attack (only safe once flinches use their own slot group). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction|Flinch")
	bool bFlinchWhileAttacking = false;

	// ------------------------------------------------------------------
	// Poise tuning
	// ------------------------------------------------------------------

	/** Poise damage it can take before staggering. Grunt ~30, elite ~150, boss ~400. 0 = never staggers from hits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction|Poise", meta = (ClampMin = "0.0"))
	float MaxPoise = 30.f;

	/** Poise damage for hits that don't carry any (skills, Blueprint damage). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction|Poise", meta = (ClampMin = "0.0"))
	float DefaultPoiseDamage = 10.f;

	/** Seconds without being hit before poise refills to full. 0 = only refills when it breaks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction|Poise", meta = (ClampMin = "0.0", Units = "s"))
	float PoiseRegenDelay = 3.f;

	/** How long a poise-break stagger lasts (AI paused, attack cancelled). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction|Poise", meta = (ClampMin = "0.05", Units = "s"))
	float StaggerDuration = 0.8f;

	/** Hyper armor: share of poise damage taken while mid-attack. 1 = none, 0.5 = half, 0 = can't be broken while attacking. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction|Poise", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AttackingPoiseMultiplier = 0.5f;

	/** Optional table. Row name matches the enemy's Class Stats Row name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit Reaction|Data", meta=(RowType="/Script/PathfinderOtherEarth.EnemyReactionRow"))
	TObjectPtr<UDataTable> EnemyReactionTable;

	/** Load this enemy's reaction overrides from the table. */
	UFUNCTION(BlueprintCallable, Category="Hit Reaction|Data")
	void LoadEnemyReactionRow();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage);

	/** Removes poise (scaled by hyper armor). Returns true if it broke (the stagger already ran). */
	bool ApplyPoiseDamageInternal(float Amount, EHitDirection Direction, AActor* Attacker);
	void BreakPoiseInternal(EHitDirection Direction, AActor* Attacker);
	void TryFlinch(EHitDirection Direction, AActor* Attacker);
	void RefillPoise();
	void RestartRegenTimer();

	UAnimMontage* GetFlinchMontage(EHitDirection Direction) const;
	bool IsOwnerAttacking() const;
	bool IsOwnerIncapacitated() const;
	double Now() const;

	UPROPERTY(Transient)
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY(VisibleInstanceOnly, Category = "Hit Reaction|Poise")
	float CurrentPoise = 0.f;

	/** No flinch before this world time. */
	double NextFlinchTime = 0.0;

	FTimerHandle PoiseRegenTimer;
};
