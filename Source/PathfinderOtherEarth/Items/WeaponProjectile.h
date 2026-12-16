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
// PULL (Dark Knight's Reaping Chain): tick Pull Target. The enemy hit is dragged to a spot Pull Stop Distance in
// front of the character over Pull Duration, then staggered briefly. Elites / bosses (Immune To Displacement)
// are only staggered. The row's Knockback is ignored while Pull Target is on. On Pull Target fires for the chain FX.
//
// Drop into: Source/PathfinderOtherEarth/Items/WeaponProjectile.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Items/PathfinderTypes.h"
#include "WeaponProjectile.generated.h"

class UNiagaraComponent;

class AWeaponBase;
class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;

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
	void InitFromWeapon(AWeaponBase* InWeapon, const FAttackSlot& InSlot, const FVector& InDirection, bool bInFromMeleeSlot = false);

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

	/** How long the drag takes. Short = snappy. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile|Pull", meta = (EditCondition = "bPullTarget", ClampMin = "0.05", ClampMax = "1.0", Units = "s"))
	float PullDuration = 0.25f;

	/**
	 * Stagger after the pull lands, so the enemy can't hit back instantly. Elites / bosses that can't be pulled get
	 * this stagger instead. 0 = none.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Projectile|Pull", meta = (EditCondition = "bPullTarget", ClampMin = "0.0", ClampMax = "2.0", Units = "s"))
	float PullStaggerDuration = 0.4f;

	// ------------------------------------------------------------------
	// Blueprint hooks (FX / sounds)
	// ------------------------------------------------------------------

	/** Damaged an enemy (for a pierce projectile, once per enemy). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon Projectile")
	void OnHitTarget(AActor* HitActor, float FinalDamage, bool bIsCritical);

	/** Stopped: hit an enemy (non-pierce) or a wall. Hit Actor is None for walls. Spawn impact FX here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon Projectile")
	void OnImpact(FVector ImpactLocation, AActor* HitActor);

	/**
	 * Pull Target: the chain caught an enemy. bPulled = it's being dragged to Destination (false = immune, staggered
	 * only, or already close). Draw the chain from the character to the enemy here.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon Projectile")
	void OnPullTarget(AActor* PulledActor, FVector Destination, bool bPulled);

	/** Reached its max distance without stopping (e.g. fade the sword wave out). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon Projectile")
	void OnExpired();

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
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
	void DamageTarget(AActor* Target);

	/** Pull Target: drags Target in front of the owner (or staggers it if it can't be moved). */
	void PullTarget(AActor* Target);

	TWeakObjectPtr<AWeaponBase> Weapon;
	FAttackSlot SlotData;
	FVector Direction = FVector::ForwardVector;
	bool bFromMeleeSlot = false;
	bool bInitialized = false;
	bool bFinished = false;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> HitActors;

	/** The slot's Trail FX following this projectile. Owned by the world, not this actor, so it can fade after we're gone. */
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> TrailComponent;
};
