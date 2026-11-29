// EnemyCharacterBase.h
// C++ parent for every enemy (BP_EnemyBase is reparented onto this; elites and bosses inherit it).
// Replaces BP_EnemyBase's attack, hit detection, death and XP logic. Visuals stay in Blueprint
// (overhead widget, damage numbers, boss bar) and react to On Enemy Died / the Health component events.
//
// Components are NOT created here: BP_EnemyBase already has them (BPC_CombatSystem = Health,
// BPC_EnemyStatsManager = Stats, EnemyInfo, StatusEffect). They are found at BeginPlay.
//
// Attacks:
//   Each enemy has a list of Attacks (montage, range, cooldown, damage multiplier, weight).
//   The StateTree's "Enemy: Chase Target" task moves until Choose Attack finds one that's ready and in range,
//   then "Enemy: Attack" plays it. Bosses just have more entries in the list.
//
// Hit detection:
//   Put an "Enemy Hit Window" notify state on the montage over the frames where the weapon/fist should hurt.
//   While it's open, a sphere is swept from the trace socket's last position to its current one every frame
//   (no tunnelling on fast swings), and each actor can only be hit once per swing.
//   When the window opens the enemy stops turning toward its target ("commits"), so the player can dodge.
//
// Damage = Attack Damage stat total x the attack's Damage Multiplier, then the target's Defense.
// Difficulty: on spawn, Max Health and Attack Damage get a "Difficulty" percent source modifier
// from the Difficulty Subsystem. XP reward is scaled by its Reward Multiplier.
//
// Drop into: Source/PathfinderOtherEarth/EnemyAI/EnemyCharacterBase.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Combat/PathfinderCombatTypes.h"
#include "EnemyCharacterBase.generated.h"

class UAnimMontage;
class UHealthComponent;
class UStatsManagerComponent;

/** One attack an enemy can use. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FEnemyAttack
{
	GENERATED_BODY()

	/** For logs and events (e.g. Swipe, Slam). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	FName AttackName = TEXT("Attack");

	/** Needs an "Enemy Hit Window" notify state where the hit should land. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TObjectPtr<UAnimMontage> Montage = nullptr;

	/** Closest the target may be to use this attack (edge to edge, cm). Use it to stop a lunge being used point-blank. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.0", Units = "cm"))
	float MinRange = 0.f;

	/** Farthest the target may be to use this attack (edge to edge: capsule surface to capsule surface, cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxRange = 150.f;

	/** Seconds before this attack can be used again (counted from when it starts). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.0", Units = "s"))
	float Cooldown = 2.f;

	/** When several attacks are ready and in range, the chance of each is its Weight / total Weight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	/** Damage = Attack Damage stat x this. Big slow attacks > 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.f;

	/** Mesh socket swept during the hit window (hand, weapon tip...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Hit")
	FName TraceSocket = TEXT("hand_r");

	/** Radius of the swept sphere (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Hit", meta = (ClampMin = "1.0", Units = "cm"))
	float TraceRadius = 80.f;

	/** Hit reaction passed in the Damage Info (future use). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Hit")
	EDamageResponse DamageResponse = EDamageResponse::None;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEnemyAttackFinishedSignature, FName, AttackName, bool, bInterrupted);

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API AEnemyCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyCharacterBase();

	// ------------------------------------------------------------------
	// Attacks (used by the StateTree tasks)
	// ------------------------------------------------------------------

	/** Index of a random attack (by Weight) that is off cooldown and in range of Target, or -1 if none. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Attack")
	int32 ChooseAttack(const AActor* Target) const;

	/** Plays Attacks[Index]. Returns false if it couldn't start (bad index, no montage, dead, already attacking). */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Attack")
	bool StartAttack(int32 AttackIndex);

	/** True from Start Attack until its montage ends or is interrupted (stun, stagger, death). */
	UFUNCTION(BlueprintPure, Category = "Enemy|Attack")
	bool IsAttacking() const { return bIsAttacking; }

	UFUNCTION(BlueprintPure, Category = "Enemy")
	bool IsDead() const { return bDead; }

	/** Fired when an attack's montage ends. Interrupted = cut short (stun, stagger, death). */
	UPROPERTY(BlueprintAssignable, Category = "Enemy|Events")
	FOnEnemyAttackFinishedSignature OnAttackFinished;

	// ------------------------------------------------------------------
	// Hit window (called by the Enemy Hit Window anim notify state)
	// ------------------------------------------------------------------

	void BeginHitWindow();
	void TickHitWindow();
	void EndHitWindow();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Fired once on death, after XP and ragdoll. Hide the overhead bar, give gold, play death FX here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy", meta = (DisplayName = "On Enemy Died"))
	void OnEnemyDied(AActor* Killer);

	/** Everything this enemy can do. Bosses have several; the grunt has one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Attack")
	TArray<FEnemyAttack> Attacks;

	/** Channel the hit sweep uses. Set to your EnemyAttack trace channel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Attack")
	TEnumAsByte<ECollisionChannel> AttackTraceChannel = ECC_Pawn;

	/** Development: draws the swept spheres (red) and hits (green). */
	UPROPERTY(EditAnywhere, Category = "Enemy|Attack")
	bool bDrawDebugHitTrace = false;

	/** XP given to the player on death, before the difficulty Reward Multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Rewards", meta = (ClampMin = "0.0"))
	float XPReward = 10.f;

	/** Seconds the body stays after death before it's destroyed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Death", meta = (ClampMin = "0.1", Units = "s"))
	float CorpseLifeSpan = 2.5f;

	/** Collision profile the mesh switches to when it ragdolls. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Death")
	FName RagdollProfileName = TEXT("Ragdoll");

private:
	UFUNCTION()
	void HandleDeath(AActor* Killer);

	void HandleAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	void ApplyDifficulty();
	void GrantXP() const;
	float GetAttackDamage() const;
	bool IsTargetInRange(const FEnemyAttack& Attack, const AActor* Target) const;
	void SweepHit(const FVector& Start, const FVector& End);

	UPROPERTY(Transient)
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY(Transient)
	TObjectPtr<UStatsManagerComponent> Stats;

	/** World time each attack is ready again (same order as Attacks). */
	TArray<double> AttackReadyTimes;

	int32 CurrentAttackIndex = INDEX_NONE;
	bool bIsAttacking = false;
	bool bHitWindowOpen = false;
	bool bDead = false;

	FVector LastTraceLocation = FVector::ZeroVector;

	/** Actors already hit by the current swing. */
	TArray<TWeakObjectPtr<AActor>> HitThisSwing;
};
