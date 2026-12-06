// Skill_MarksmansShot.h
// Deadeye Basic: a charged, long-range piercing shot.
//   - Hold Q: the line indicator shows and the shot charges. Release fires. A quick tap fires uncharged.
//   - Damage grows with the hold: Damage at no charge up to Damage x Magnitude at Secondary Magnitude seconds.
//   - Instant shot (no travel time): hits every enemy along the line once. Walls stop it (Blocked By Walls).
//   - Primed (Quickdraw dash): the next shot within the prime window fires at FULL charge, even on a tap.
//
// DT_SkillsCPP row (Basic_Deadeye):
//   Cooldown, Damage (no-charge damage), Attack Damage Scaling, Can Crit, Montage (optional), Hold To Aim (ticked)
//   Magnitude           : full-charge damage multiplier (4 = 30 -> 120)
//   Secondary Magnitude : seconds to full charge
//   Range               : shot length (cm), also the line indicator's length
//   Radius              : half the shot's width (cm); the line indicator is Radius x 2 wide
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_MarksmansShot.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_MarksmansShot.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_MarksmansShot : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_MarksmansShot();

	virtual void ActivateSkill_Implementation() override;

	/** The next shot within Duration seconds fires at full charge (Quickdraw). */
	UFUNCTION(BlueprintCallable, Category = "Marksman's Shot")
	void Prime(float Duration);

	UFUNCTION(BlueprintPure, Category = "Marksman's Shot")
	bool IsPrimed() const;

	/** 0..1 charge right now (1 while primed). For a charge bar / indicator glow. */
	UFUNCTION(BlueprintPure, Category = "Marksman's Shot")
	float GetChargePercent() const;

protected:
	/** The shot fired (tracer from Start to End, bigger FX for a higher Charge Percent). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Marksman's Shot")
	void OnMarksmanShot(FVector Start, FVector End, float ShotCharge);

	/** The shot went through an enemy. Final Damage is after its Defense. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Marksman's Shot")
	void OnMarksmanHit(AActor* HitActor, float FinalDamage, bool bWasCritical);

	/** Quickdraw primed the shot (true) or the prime ran out / was used (false). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Marksman's Shot")
	void OnPrimedChanged(bool bNowPrimed);

	/** Walls stop the shot (off = it goes through walls like Arcane Bolt). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Marksman's Shot")
	bool bBlockedByWalls = true;

private:
	float GetMaxChargeTime() const;
	void ClearPrime(bool bBroadcast);
	void HandlePrimeExpired();

	double PrimedUntil = 0.0;
	FTimerHandle PrimeTimer;
};
