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
// Attack kinds (per attack):
//   Melee       - the montage's Enemy Hit Window hurts whatever the socket sweeps through.
//   Projectile  - after Fire Delay (the warning), fires a Projectile Class at the target. Needs a clear line of sight.
//   Ground Mark - after Fire Delay, marks a circle under the target that hits a moment later (Bomber).
//   The last two run on timers, so the montage is optional and only visual.
//
// Attack turns: only a few standard enemies may attack at once (Project Settings > Game > Enemy Combat). Choose Attack
//   returns nothing while all turns are taken, so the others keep moving. Elites and bosses ignore the limits.
//
// Keep distance: with Preferred Max Distance above 0, the Chase task holds the enemy between the two Preferred
//   Distances instead of running into the target (Shooter, Bomber).
//
// Bosses: with a Boss Fight component, the Attacks list is ignored and the component's patterns run instead. The StateTree
//   doesn't notice the difference: one pattern, its opening included, is one attack.
//
// Champions: Make Champion turns any enemy into a tougher, bigger version (used by the wave director).
//
// Hit detection (melee):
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
#include "EnemyAI/EnemyAttackTypes.h"
#include "EnemyCharacterBase.generated.h"

class AEnemyGroundStrike;
class AEnemyProjectile;
class UBossFightComponent;
class UAnimMontage;
class UHealthComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UStatsManagerComponent;

/** One attack an enemy can use. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FEnemyAttack
{
	GENERATED_BODY()

	/** For logs and events (e.g. Swipe, Slam). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	FName AttackName = TEXT("Attack");

	/** How it reaches the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	EEnemyAttackKind Kind = EEnemyAttackKind::Melee;

	/** Melee: required, with an "Enemy Hit Window" notify state where the hit should land. Other kinds: optional, visual only. */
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

	/**
	 * Melee: warning time before the swing can hurt. The montage is slowed down until its Enemy Hit Window starts, then
	 * plays at normal speed: a slow raise, a fast strike. 0 = play the montage as it is. Attack Speed shortens it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Hit", meta = (ClampMin = "0.0", Units = "s"))
	float WindUpTime = 0.f;

	/** Radius of the swept sphere (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Hit", meta = (ClampMin = "1.0", Units = "cm"))
	float TraceRadius = 80.f;

	/** Hit reaction passed in the Damage Info (future use). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Hit")
	EDamageResponse DamageResponse = EDamageResponse::None;

	/** Projectile / Ground Mark: warning time between the start of the attack and the shot. Attack Speed shortens it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Shot", meta = (ClampMin = "0.05", Units = "s"))
	float FireDelay = 0.7f;

	/** Projectile / Ground Mark: grows at the muzzle during Fire Delay, so the player sees the shot coming. Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Shot")
	TObjectPtr<UStaticMesh> ChargeMesh = nullptr;

	/** Size of the Charge Mesh when the shot fires (1 = the mesh's own size). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Shot", meta = (ClampMin = "0.01"))
	float ChargeScale = 0.4f;

	/** Projectile / Ground Mark: how long it stands still after the shot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Shot", meta = (ClampMin = "0.05", Units = "s"))
	float RecoverTime = 0.5f;

	/** Projectile: what it fires. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Shot")
	TSubclassOf<AEnemyProjectile> ProjectileClass;

	/** Mesh socket the projectile leaves from. Missing = chest height, just in front of the enemy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Shot")
	FName MuzzleSocket = TEXT("Muzzle");

	/** Ground Mark: the mark it places. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Shot")
	TSubclassOf<AEnemyGroundStrike> GroundStrikeClass;

	/** Ground Mark: size of the circle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Shot", meta = (ClampMin = "50.0", Units = "cm"))
	float StrikeRadius = 300.f;

	/** Ground Mark: seconds between the mark appearing and the hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Shot", meta = (ClampMin = "0.1", Units = "s"))
	float StrikeDelay = 1.5f;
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

	/** Starts Attacks[Index]. Returns false if it couldn't (bad index, no montage, dead, already attacking, no attack turn free). */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Attack")
	bool StartAttack(int32 AttackIndex);

	/** Stops the current attack right away (stun, stagger, death, lost target). Shots not fired yet are cancelled. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Attack")
	void CancelAttack();

	/** Called by the Boss Fight component when its pattern and opening are over. */
	void FinishBossPattern();

	/** A hit from this enemy: its Attack Damage (difficulty included) x Multiplier. */
	FDamageInfo MakeHitInfo(float Multiplier) const;

	/** Elites and bosses attack whenever they want. */
	bool IgnoresAttackLimits() const { return bIgnoresAttackLimits; }

	// ------------------------------------------------------------------
	// Movement (used by the Chase task)
	// ------------------------------------------------------------------

	bool KeepsDistance() const { return PreferredMaxDistance > 0.f; }
	float GetPreferredMinDistance() const { return PreferredMinDistance; }
	float GetPreferredMaxDistance() const { return PreferredMaxDistance; }

	/** True if a shot from this enemy wouldn't hit a wall or rock before the target. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Attack")
	bool HasClearShot(const AActor* Target) const;

	// ------------------------------------------------------------------
	// Champion
	// ------------------------------------------------------------------

	/** Tougher, stronger, bigger, glowing, and always gives extra gold. Values: Project Settings > Game > Enemy Combat. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Champion")
	void MakeChampion();

	UFUNCTION(BlueprintPure, Category = "Enemy|Champion")
	bool IsChampion() const { return bChampion; }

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
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Fired once on death, after XP and ragdoll. Hide the overhead bar, give gold, play death FX here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy", meta = (DisplayName = "On Enemy Died"))
	void OnEnemyDied(AActor* Killer);

	/** An attack began. Warning Time = seconds until the shot, or a melee attack's Wind Up Time. Show the wind-up glow or sound here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy", meta = (DisplayName = "On Attack Started"))
	void OnAttackStarted(FName AttackName, EEnemyAttackKind Kind, float WarningTime);

	/** A projectile left or a mark was placed. Muzzle flash and shot sound go here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy", meta = (DisplayName = "On Attack Fired"))
	void OnAttackFired(FName AttackName, FVector FireLocation);

	/** This enemy just became a Champion. Extra FX, name plate... */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy", meta = (DisplayName = "On Became Champion"))
	void OnBecameChampion();

	/** Backs away when the target is closer than this. Only used when Preferred Max Distance is above 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float PreferredMinDistance = 0.f;

	/** Moves closer when the target is farther than this. 0 = runs right up to the target (melee). Shooter: 1200 to 1800. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float PreferredMaxDistance = 0.f;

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

	/** Serial tells an old montage that is still blending out apart from the current attack. */
	void HandleAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted, int32 Serial);

	void FireAttack();
	void ShowCharge(const FEnemyAttack& Attack);
	void HideCharge();
	void FinishTimedAttack();
	void EndAttack(bool bInterrupted);
	bool CanUse(const FEnemyAttack& Attack) const;
	FVector GetMuzzleLocation(FName Socket) const;
	FDamageInfo MakeDamageInfo(const FEnemyAttack& Attack) const;
	void GrantChampionGold() const;

	void ApplyDifficulty();
	void GrantXP() const;
	float GetAttackDamage() const;
	bool IsTargetInRange(const FEnemyAttack& Attack, const AActor* Target) const;
	void SweepHit(const FVector& Start, const FVector& End);

	UPROPERTY(Transient)
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY(Transient)
	TObjectPtr<UStatsManagerComponent> Stats;

	/** Only on bosses and elites that fight in patterns. */
	UPROPERTY(Transient)
	TObjectPtr<UBossFightComponent> BossFight;

	/** World time each attack is ready again (same order as Attacks). */
	TArray<double> AttackReadyTimes;

	int32 CurrentAttackIndex = INDEX_NONE;
	bool bIsAttacking = false;
	bool bHitWindowOpen = false;
	bool bDead = false;
	bool bChampion = false;
	bool bIgnoresAttackLimits = false;

	int32 AttackSerial = 0;

	/** Montage speed of the current attack once its wind-up is over. */
	float CurrentPlayRate = 1.f;
	TWeakObjectPtr<AActor> CurrentTarget;

	/** The growing orb of the attack being charged. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Charge;
	FTimerHandle FireTimer;
	FTimerHandle RecoverTimer;

	float DifficultyHealthMultiplier = 1.f;
	float DifficultyDamageMultiplier = 1.f;

	FVector LastTraceLocation = FVector::ZeroVector;

	/** Actors already hit by the current swing. */
	TArray<TWeakObjectPtr<AActor>> HitThisSwing;
};
