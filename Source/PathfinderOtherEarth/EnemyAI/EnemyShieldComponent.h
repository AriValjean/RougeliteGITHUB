// EnemyShieldComponent.h
// The Tank's front shield. Add it to an enemy Blueprint and size / place the box in front of the enemy.
//
//   - Normal shots (weapon hitscans and projectiles that don't pierce) that come from the front are blocked.
//     The box is wider than the enemy, so it also catches shots aimed at enemies standing behind it.
//   - Melee hits, piercing shots and abilities go through.
//   - A heavy hit (enough poise damage, or a guaranteed stagger) or a broken poise bar breaks the shield for
//     Broken Duration seconds. Then it comes back.
//
// The box never blocks movement. Meshes attached to it are shown while the shield is up and hidden while it's broken.
// Play FX and sounds from On Shield Broken / Restored / Blocked.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Combat/PathfinderCombatTypes.h"
#include "Combat/HitReactionComponent.h"
#include "EnemyShieldComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEnemyShieldSignature);

UCLASS(Blueprintable, ClassGroup = (Pathfinder), meta = (BlueprintSpawnableComponent))
class PATHFINDEROTHEREARTH_API UEnemyShieldComponent : public UBoxComponent
{
	GENERATED_BODY()

public:
	UEnemyShieldComponent();

	/** Called by the Health component for every hit on the owner. True = the shield stopped it (no damage).
	 *  A heavy hit breaks the shield and still does its damage. */
	bool HandleIncomingHit(const FDamageInfo& DamageInfo);

	UFUNCTION(BlueprintPure, Category = "Shield")
	bool IsShieldUp() const { return bShieldUp; }

	/** Drops the shield for Broken Duration seconds. */
	UFUNCTION(BlueprintCallable, Category = "Shield")
	void BreakShield();

	UFUNCTION(BlueprintCallable, Category = "Shield")
	void RestoreShield();

	/** True if a point is inside the shield's front angle, seen from Forward. */
	static bool IsInFront(const FVector& Origin, const FVector& Forward, const FVector& Point, float HalfAngleDegrees);

	/** Blocked angle to each side of straight ahead (60 = a 120 degree arc). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shield", meta = (ClampMin = "10.0", ClampMax = "180.0", Units = "deg"))
	float BlockHalfAngle = 60.f;

	/** A hit with at least this much poise damage counts as heavy and breaks the shield. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shield", meta = (ClampMin = "1.0"))
	float HeavyHitPoise = 25.f;

	/** Seconds the shield stays down after it breaks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shield", meta = (ClampMin = "0.1", Units = "s"))
	float BrokenDuration = 5.f;

	UPROPERTY(BlueprintAssignable, Category = "Shield|Events")
	FOnEnemyShieldSignature OnShieldBroken;

	UPROPERTY(BlueprintAssignable, Category = "Shield|Events")
	FOnEnemyShieldSignature OnShieldRestored;

	/** A shot was stopped. Play a spark and a metal clang here, so the player understands. */
	UPROPERTY(BlueprintAssignable, Category = "Shield|Events")
	FOnEnemyShieldSignature OnShieldBlocked;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandlePoiseBroken(EHitDirection Direction, AActor* Attacker);

	UFUNCTION()
	void HandleOwnerDeath(AActor* Killer);

	bool bShieldUp = true;
	bool bOwnerDead = false;
	FTimerHandle RestoreTimer;
};
