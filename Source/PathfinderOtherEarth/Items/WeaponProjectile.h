// WeaponProjectile.h
// C++ parent for every weapon projectile (M1 / left click with Delivery = Projectile):
// Ranger arrow, Wizard staff bolt, Warrior sword wave. Replaces BP_ProjectileBase.
//
// How it's used: the weapon's Spawn Attack Projectile spawns the slot's Projectile Class at the ranged
// mesh's "Muzzle" socket, aimed at whatever is under the crosshair, and hands it the slot's data.
//
// Damage uses the WEAPON rules (same as the hitscan): slot Damage x Attack Damage stat, crit from the slot's
// Crit Rate / Crit damage modifier (Compute Hit Damage). Each enemy is hit at most once per projectile.
// Every hit is reported back to the weapon (Handle Hit Landed: on-hit empowerment, On Weapon Hit / Kill).
// Skills can swap which projectile M1 fires (Weapon Empowerment: Enlightenment's chi fist, Sniper's Nest round).
// Collision sweeps along the path every frame (Projectile Movement), so fast projectiles can't skip
// through thin enemies.
//
// Row (DT_WeaponDataCPP, Ranged Slot): Damage, Crit Rate, Crit damage modifier, Trace Range (max travel
// distance, 0 = Default Range below), Knockback (0 = none), Projectile Class, Stagger Power (poise damage),
// Impact Sound / Critical Impact Sound and Impact FX / Critical Impact FX (played where it hits an enemy,
// so don't also play them in On Hit Target), Trail FX (follows the projectile, fades where it lands).
// Blueprint child (e.g. BP_WeaponProjectile_Arrow): Speed, Pierce Targets, Hit Radius, Default Range,
// Knockback Lift, the Mesh component's look, and the On Hit Target / On Impact / On Expired FX events.
// TARGET RADIUS: a bigger hit size for enemies only. Walls still use Hit Radius, so a forgiving shot doesn't catch on corners.
// PULL (Dark Knight's Reaping Chain): tick Pull Target. On a hit the projectile stays stuck in the enemy and the character
// plays Catch Montage (the yank). After Pull Delay the enemy is dragged to a spot Pull Stop Distance in front of the
// character over Pull Duration, then stays staggered briefly. Elites / bosses (Immune To Displacement) are only staggered.
// The next shot waits until the chain is back. The row's Knockback is ignored while Pull Target is on.
// MELEE SPELLS (the Wizard's star crescents, M2): sent by the "Weapon Projectile" notify through AWeaponBase::CastMeleeProjectile.
// Projectile Cast says how one cast differs from the slot: roll, size, damage, knockback.
// RETURN (the Crossbowman's chakrams): tick Return To Owner. At its max distance, or at a wall, the projectile turns around and
// flies back to the hand that threw it, through walls. It can hit each enemy once on the way out and once on the way back.
// The weapon hides that hand's mesh until it's back, and calls it back early for a melee swing (see Thrown weapons in WeaponBase.h).
// Speed goes up with the Attack Speed stat, so it is always back in time for that hand's next throw.
// Chain FX (optional): a beam from the throwing hand to the projectile, updated every frame until the pull is over.
//
// Drop into: Source/PathfinderOtherEarth/Items/WeaponProjectile.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Items/PathfinderTypes.h"
#include "WeaponProjectile.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;
class UAnimMontage;

class AWeaponBase;
struct FPassiveAttackGroup;
class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;

/** How one cast differs from its slot's numbers. The defaults change nothing. */
USTRUCT(BlueprintType)
struct FProjectileCast
{
	GENERATED_BODY()

	/** x the slot's Damage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Cast", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.f;

	/** x the slot's Knockback. 0 = this cast doesn't push. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Cast", meta = (ClampMin = "0.0"))
	float KnockbackMultiplier = 1.f;

	/** x the projectile's look and Target Radius. Hit Radius (walls) stays the same. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Cast", meta = (ClampMin = "0.1"))
	float SizeMultiplier = 1.f;

	/** Tilts the projectile around its flight direction. 0 = flat, positive = its right side down. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile Cast", meta = (ClampMin = "-180.0", ClampMax = "180.0", Units = "deg"))
	float Roll = 0.f;
};

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API AWeaponProjectile : public AActor
{
	GENERATED_BODY()

public:
	AWeaponProjectile();

	/**
	 * Called by the weapon before the projectile finishes spawning. Stores the slot data; the projectile
	 * launches in Begin Play. You normally never call this yourself (Spawn Attack Projectile does).
	 */
	void InitFromWeapon(AWeaponBase* InWeapon, const FAttackSlot& InSlot, const FVector& InDirection, bool bInFromMeleeSlot = false,
		const FProjectileCast& InCast = FProjectileCast());

	// ------------------------------------------------------------------
	// Tuning (Class Defaults of each projectile Blueprint)
	// ------------------------------------------------------------------

	/** Travel speed. Arrow ~6000, staff bolt ~3000, sword wave ~2500. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile", meta = (ClampMin = "1.0", Units = "cm/s"))
	float Speed = 5000.f;

	/** On: passes through enemies, hitting each once (sword wave). Off: stops on the first enemy (arrow, bolt). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile")
	bool bPierceTargets = false;

	/** Pierce: stops after hitting this many enemies (chi fist: 3). 0 = no limit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile", meta = (EditCondition = "bPierceTargets", ClampMin = "0"))
	int32 MaxPierceTargets = 0;

	/** Size of the hit sphere. Small for arrows / bolts, big for a wave. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile", meta = (ClampMin = "1.0", Units = "cm"))
	float HitRadius = 12.f;

	/** Hit size for enemies only, so thin projectiles are forgiving without catching on walls. 0 = same as Hit Radius. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile", meta = (ClampMin = "0.0", Units = "cm"))
	float TargetRadius = 0.f;

	/** Max travel distance when the row's Trace Range is 0. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile", meta = (ClampMin = "100.0", Units = "cm"))
	float DefaultRange = 3000.f;

	/** Upward push used with the row's Knockback (only when Knockback > 0). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile", meta = (ClampMin = "0.0"))
	float KnockbackLift = 150.f;

	/** Pull the enemy hit to the front of the character (Reaping Chain). Use with Pierce Targets off. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile|Pull")
	bool bPullTarget = false;

	/** Where pulled enemies end up: this far in front of the character's center (scythe range). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile|Pull", meta = (EditCondition = "bPullTarget", ClampMin = "50.0", Units = "cm"))
	float PullStopDistance = 150.f;

	/**
	 * Time between the catch and the drag, so the yank is seen before the enemy moves. Match it to the frame in Catch Montage
	 * where the arm pulls. This and Pull Duration get shorter with the Attack Speed stat, like the montage does.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile|Pull", meta = (EditCondition = "bPullTarget", ClampMin = "0.0", ClampMax = "1.0", Units = "s"))
	float PullDelay = 0.f;

	/** Played on the character when an enemy is caught (the yank), UpperBody slot. A miss doesn't play it. None = no animation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile|Pull", meta = (EditCondition = "bPullTarget"))
	TObjectPtr<UAnimMontage> CatchMontage;

	/** How long the drag takes. Short = snappy. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile|Pull", meta = (EditCondition = "bPullTarget", ClampMin = "0.05", ClampMax = "1.0", Units = "s"))
	float PullDuration = 0.25f;

	/**
	 * Stagger after the pull lands, so the enemy can't hit back instantly. Elites / bosses that can't be pulled get
	 * this stagger instead. 0 = none.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile|Pull", meta = (EditCondition = "bPullTarget", ClampMin = "0.0", ClampMax = "2.0", Units = "s"))
	float PullStaggerDuration = 0.4f;

	/**
	 * The chain itself: a beam effect from the throwing hand to this projectile. Niagara user parameters: BeamStart and BeamEnd
	 * (Vector, world space, set every frame) and Color (the row's FX Color). None = no chain.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile|Pull")
	TObjectPtr<UNiagaraSystem> ChainFX;

	/** Come back to the hand that threw it, instead of ending at max distance or at a wall (chakram). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile|Return")
	bool bReturnToOwner = false;

	/** The last part of the way out where it slows down before turning around (0.15 = the last 15%). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile|Return", meta = (EditCondition = "bReturnToOwner", ClampMin = "0.0", ClampMax = "0.5"))
	float TurnSlowdown = 0.15f;

	/** Spins the Mesh around the projectile's up axis. Tilt the Mesh component so it lies the way it should spin. 0 = no spin. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile", meta = (Units = "deg/s"))
	float SpinSpeed = 0.f;

	// ------------------------------------------------------------------
	// Blueprint hooks (FX / sounds)
	// ------------------------------------------------------------------

	/** Damaged an enemy (for a pierce projectile, once per enemy). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon Projectile")
	void OnHitTarget(AActor* HitActor, float FinalDamage, bool bIsCritical);

	/** Stopped: hit an enemy (non-pierce) or a wall. Hit Actor is None for walls. Spawn impact FX here. Return To Owner: it turns around here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon Projectile")
	void OnImpact(FVector ImpactLocation, AActor* HitActor);

	/**
	 * Pull Target: the yank (Pull Delay after the hit). bPulled = the enemy is being dragged to Destination (false = immune,
	 * staggered only, or already close). For a sound or a burst; the chain itself is Chain FX.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon Projectile")
	void OnPullTarget(AActor* PulledActor, FVector Destination, bool bPulled);

	/** Reached its max distance without stopping (e.g. fade the sword wave out). Not used with Return To Owner. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon Projectile")
	void OnExpired();

	/** Internal (Weapon Base): it's back in the hand now, wherever it was. */
	void FinishReturn();

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void LifeSpanExpired() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon Projectile")
	TObjectPtr<USphereComponent> Collision;

	/** Placeholder look: pick any mesh on the Blueprint child (arrow, glowing sphere, flat wave). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleStop(const FHitResult& ImpactResult);

	bool IsValidTarget(const AActor* Actor) const;

	/** One enemy hit: damage, then stop, pierce on, or hook into it (Pull Target). */
	void HitTarget(AActor* Target);
	void DamageTarget(AActor* Target);

	/** Target Radius: hits enemies near the path from the last sweep to End, unless scenery is in between. */
	void SweepForTargets(const FVector& End);

	/** Pull Target: sticks to the enemy, plays Catch Montage and starts the Pull Delay. */
	void HookInto(AActor* Target);

	/** Pull Target, after Pull Delay: drags the hooked enemy in front of the owner (nothing happens if it can't be moved). */
	void PullHookedTarget();

	/** The pull is over, or the enemy died on the hook. */
	void ReleaseHook();

	void UpdateChainFX();

	/** Return To Owner: slows down toward the end of the way out, and turns around there. */
	void TickWayOut();

	/** Return To Owner: turn around. Everyone can be hit once more. */
	void BeginReturn();

	/** Return To Owner: fly to the hand, wherever it is now. */
	void TickReturn(float DeltaSeconds);

	TWeakObjectPtr<AWeaponBase> Weapon;
	TSharedPtr<FPassiveAttackGroup> AttackGroup;
	FAttackSlot SlotData;
	FProjectileCast CastSettings;
	FVector Direction = FVector::ForwardVector;
	bool bFromMeleeSlot = false;
	bool bInitialized = false;
	bool bFinished = false;

	/** Return To Owner: on the way back, for this long. Flight Speed and Flight Range are this shot's own values. */
	bool bReturning = false;
	float ReturnTime = 0.f;
	float FlightSpeed = 0.f;
	float FlightRange = 0.f;

	/** Spin Speed: how the Mesh sits without the spin, and how far it has spun. */
	FQuat MeshBaseRotation = FQuat::Identity;
	float SpinAngle = 0.f;

	/** Where the projectile (or its way back) started, and where the last Target Radius sweep ended. */
	FVector StartLocation = FVector::ZeroVector;
	FVector LastSweepLocation = FVector::ZeroVector;

	/** The enemy on the hook, and the pull times for this throw (shorter with attack speed). */
	TWeakObjectPtr<AActor> HookedTarget;
	float HookedPullDuration = 0.f;
	FTimerHandle PullTimer;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> HitActors;

	/** Chain FX while it's out. Owned by the world, so it can fade after we're gone. */
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> ChainComponent;

	/** The slot's Trail FX following this projectile. Owned by the world, not this actor, so it can fade after we're gone. */
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> TrailComponent;
};
