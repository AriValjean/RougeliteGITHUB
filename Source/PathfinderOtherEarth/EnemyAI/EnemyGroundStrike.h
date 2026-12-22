// EnemyGroundStrike.h
// The Bomber's attack: marks a circle on the ground, waits, then hits everything of the player's inside it.
// Spawned by an enemy attack of kind Ground Mark. The strike still lands if the bomber dies first.
// The mark is a decal, so it follows slopes and shows on top of grass. Its material gets a "Progress" parameter that goes
// from 0 to 1 during the warning (the circle fills up; full = hit).
// Blueprint child: pick the Mark Material and add extra effects in On Marked and On Strike.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/PathfinderCombatTypes.h"
#include "EnemyGroundStrike.generated.h"

class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API AEnemyGroundStrike : public AActor
{
	GENERATED_BODY()

public:
	AEnemyGroundStrike();

	/** Called by the enemy before spawning finishes. */
	void InitStrike(const FDamageInfo& Hit, float InRadius, float InDelay);

	/** The warning started. Radius in cm, Delay in seconds until the hit. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Ground Strike")
	void OnMarked(float InRadius, float InDelay);

	/** The hit landed (whether or not it caught anyone). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Ground Strike")
	void OnStrike(float InRadius);

	UPROPERTY(BlueprintReadOnly, Category = "Ground Strike")
	float Radius = 300.f;

	UPROPERTY(BlueprintReadOnly, Category = "Ground Strike")
	float Delay = 1.5f;

	/** Someone this far above or below the mark is safe (cm), so ledges and bridges work as expected. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ground Strike", meta = (ClampMin = "50.0", Units = "cm"))
	float HitHeight = 250.f;

	/** Seconds the actor stays after the hit, so blast FX can finish. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ground Strike", meta = (ClampMin = "0.0", Units = "s"))
	float LingerTime = 1.5f;

	/** Decal material of the mark (domain Deferred Decal), with a scalar parameter "Progress". */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ground Strike")
	TObjectPtr<UMaterialInterface> MarkMaterial;

	/** Development builds: also draw the mark as a red debug circle. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ground Strike")
	bool bDrawDebugMark = false;

	/** True if a target standing at Location (its center) with this body radius is caught by a mark at Center. */
	static bool IsInsideMark(const FVector& Center, float MarkRadius, float MaxHeight, const FVector& Location, float BodyRadius);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ground Strike")
	TObjectPtr<UDecalComponent> Mark;

private:
	void Strike();

	UPROPERTY(Transient)
	FDamageInfo HitInfo;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MarkMID;

	float Elapsed = 0.f;
	FTimerHandle StrikeTimer;
};
