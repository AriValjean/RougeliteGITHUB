// EnemyProjectile.h
// A shot fired by an enemy (attack kind Projectile). Flies straight, can be dodged, and stops on walls.
// It never hits other enemies. Damage comes from the enemy that fired it.
// Blueprint child: pick a mesh / trail in the reserved enemy color (red), set Speed, and add FX in On Impact.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/PathfinderCombatTypes.h"
#include "EnemyProjectile.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API AEnemyProjectile : public AActor
{
	GENERATED_BODY()

public:
	AEnemyProjectile();

	/** Called by the enemy before spawning finishes. Hit = the damage dealt to the player. */
	void InitShot(const FDamageInfo& Hit, const FVector& Direction);

	/** Slow enough to see and dodge: 15 m away at 1600 = just under a second. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Projectile", meta = (ClampMin = "100.0", Units = "cm/s"))
	float Speed = 1600.f;

	/** Size of the hit sphere. Keep it a little smaller than the visible shot, so near misses feel fair. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Projectile", meta = (ClampMin = "1.0", Units = "cm"))
	float HitRadius = 18.f;

	/** How far it flies before it disappears. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy Projectile", meta = (ClampMin = "100.0", Units = "cm"))
	float MaxDistance = 4000.f;

	/** It stopped. Hit Actor is the player, or None for a wall. Spawn impact FX here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy Projectile")
	void OnImpact(FVector ImpactLocation, AActor* HitActor);

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy Projectile")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleStop(const FHitResult& ImpactResult);

	void Finish(AActor* HitActor);

	UPROPERTY(Transient)
	FDamageInfo HitInfo;

	FVector ShotDirection = FVector::ForwardVector;
	bool bInitialized = false;
	bool bFinished = false;
};
