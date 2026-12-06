// Skill_Ricochet.h
// Daredevil Basic: an instant pistol shot at the crosshair that bounces from enemy to enemy.
//   - The first shot hits the first enemy under the crosshair (small aim assist: Shot Radius), up to Range.
//   - Then it jumps to the nearest enemy the last one can see, within Radius, never hitting one twice.
//   - Every bounce deals more: Damage x (1 + Secondary Magnitude x bounce number). 0.15 = +15% per bounce.
//   - Misses still fire (tracer to the aim point) and still use the cooldown.
//
// DT_SkillsCPP row (Basic_Daredevil):
//   Cooldown, Damage, Attack Damage Scaling, Can Crit
//   Range               : first shot length (cm)
//   Radius              : bounce search range (cm). Radius skill modifiers apply
//   Projectile Count    : max bounces after the first hit (4 = 5 enemies total)
//   Secondary Magnitude : extra damage per bounce (0.15 = +15%)
//
// Visuals: On Ricochet Segment fires for every leg (muzzle -> first enemy, enemy -> next enemy) so the
// Blueprint can draw a tracer; On Ricochet Hit fires per enemy for impact FX.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Ricochet.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_Ricochet.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_Ricochet : public USkillBase
{
	GENERATED_BODY()

public:
	virtual void ActivateSkill_Implementation() override;

protected:
	virtual void NativeOnSkillEnded() override;

	/**
	 * One leg of the shot, for the tracer FX. Bounce Index 0 = the first shot from the gun
	 * (End is the aim point if it missed), 1+ = enemy to enemy.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Ricochet")
	void OnRicochetSegment(FVector Start, FVector End, int32 BounceIndex);

	/** An enemy was hit (Bounce Index 0 = the first one). Impact FX / sound. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Ricochet")
	void OnRicochetHit(AActor* HitActor, float FinalDamage, bool bWasCritical, int32 BounceIndex);

	/** Seconds between bounces, so the eye can follow the chain. 0 = every bounce in the same frame. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ricochet", meta = (ClampMin = "0.0", Units = "s"))
	float BounceDelay = 0.05f;

	/** Thickness of the first shot (a little aim assist). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ricochet", meta = (ClampMin = "0.0", Units = "cm"))
	float ShotRadius = 25.f;

private:
	/** First enemy under the crosshair (None on a miss). OutEnd = where the shot ends (enemy or wall / max range). */
	AActor* TraceFirstTarget(FVector& OutEnd) const;

	void HitTarget(AActor* Target);
	void DoNextBounce();
	void ScheduleNextBounce();

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> HitActors;

	FVector LastHitLocation = FVector::ZeroVector;
	int32 CurrentBounce = 0;
	FTimerHandle BounceTimer;
};
