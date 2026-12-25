// BossStrike.h
// One hit of a boss move: shows its shape on the ground, waits for the warning, then hits the player if they are inside it.
// What you see is what hits you: the hit test uses the same shape and never the animation.
//
// The mark is a decal. Its material gets these parameters:
//   Progress  0 to 1 during the warning (the shape fills up; full = hit)
//   Shape     0 circle, 1 line, 2 ring
//   Inner     ring only: inner radius / outer radius
// Blueprint child: pick the Mark Material and add effects in On Warning Started and On Hit Moment.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/PathfinderCombatTypes.h"
#include "EnemyAI/BossTypes.h"
#include "BossStrike.generated.h"

class ACharacter;
class UDecalComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

/** The warning is over. True if the player was hit. A Growing Ring reports as soon as it starts to grow. */
DECLARE_DELEGATE_OneParam(FOnBossStrikeResolved, bool);

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API ABossStrike : public AActor
{
	GENERATED_BODY()

public:
	ABossStrike();

	/** Called by the boss before spawning finishes. LinkFrom = the mark before this one, for Link Marks. */
	void InitStrike(const FBossMoveRow& InMove, const FDamageInfo& InHit, const FVector* LinkFrom);

	FOnBossStrikeResolved OnResolved;

	/** The player was hurt by it. For a Growing Ring this can be long after On Resolved. */
	FSimpleDelegate OnPlayerHit;

	/** True until the warning is over. The boss removes these when its pattern is interrupted. */
	bool IsWarning() const { return !bResolved; }

	/** True if a target at Location with this body radius is inside the shape. Origin and Direction are the strike's; Ring uses RingRadius. */
	static bool IsInsideShape(const FBossMoveRow& Move, const FVector& Origin, const FVector& Direction, const FVector& Location, float BodyRadius,
		float RingFrom = 0.f, float RingTo = 0.f);

	/** Throws a character away from a point so it lands about Distance away. Lift = upward speed: higher means longer in the air. */
	static void Push(ACharacter* Character, const FVector& From, float Distance, float Lift = 350.f);

	/** Someone this far above or below the strike is safe (cm). High enough that jumping doesn't help: dashing does. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss Strike", meta = (ClampMin = "50.0", Units = "cm"))
	float HitHeight = 350.f;

	/** Seconds the actor stays after the hit, so effects can finish. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss Strike", meta = (ClampMin = "0.0", Units = "s"))
	float LingerTime = 1.5f;

	/** Decal material of the mark (domain Deferred Decal). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss Strike")
	TObjectPtr<UMaterialInterface> MarkMaterial;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Boss Strike")
	void OnWarningStarted(EBossStrikeShape Shape, float Reach, float Warning);

	/** The hit landed, whether or not it caught anyone. A ring starts to grow now. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Boss Strike")
	void OnHitMoment(EBossStrikeShape Shape, float Reach);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss Strike")
	TObjectPtr<UDecalComponent> Mark;

	/** The thin line to the mark before this one. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss Strike")
	TObjectPtr<UDecalComponent> Link;

private:
	/** Swings follow the boss; everything else stays where its mark is. */
	void GetOrigin(FVector& OutOrigin, FVector& OutDirection) const;
	bool HitPlayer(float RingFrom, float RingTo);
	void SizeRing(float Radius);
	void Finish();

	UPROPERTY(Transient)
	FBossMoveRow Move;

	UPROPERTY(Transient)
	FDamageInfo HitInfo;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MarkMID;

	FVector LinkStart = FVector::ZeroVector;
	bool bHasLink = false;
	bool bResolved = false;
	bool bFinished = false;
	bool bPlayerHit = false;
	float Elapsed = 0.f;
};
