// Skill_LastRites.h
// Dark Knight Ultimate: refuse to die.
//   For Effect Duration seconds:
//   - Health can't drop below 1 (State.Undying, checked by the Health component).
//   - Magnitude of ALL damage the Dark Knight deals (weapons and skills) heals them (0.25 = 25% lifesteal).
//     Weaken (healing reduction) lowers it.
//   - +Secondary Magnitude Attack Damage (0.3 = +30%; the Attack Damage stat is a multiplier, base 1.0).
//   Cooldown starts when it ends. Death / class change end it early.
//
// DT_SkillsCPP row (Ultimate_Darkknight):
//   Cooldown, Montage (optional)
//   Effect Duration     : seconds. Duration skill modifiers apply
//   Magnitude           : lifesteal fraction
//   Secondary Magnitude : Attack Damage bonus
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_LastRites.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_LastRites.generated.h"

class UHealthComponent;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_LastRites : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_LastRites();

	virtual void ActivateSkill_Implementation() override;

protected:
	virtual void NativeOnSkillEnded() override;

	/** Last Rites started (dark aura FX / sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Last Rites")
	void OnRitesStarted(float RitesSeconds);

	/** Last Rites ended (aura off). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Last Rites")
	void OnRitesEnded();

	/** Healed by lifesteal (small red pulse). Heal Amount is before healing reductions. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Last Rites")
	void OnLifesteal(float HealAmount);

private:
	UFUNCTION()
	void HandleDealtDamage(AActor* Target, const FDamageInfo& DamageInfo, float FinalDamage);

	void FinishRites();

	FTimerHandle RitesTimer;
	TWeakObjectPtr<UHealthComponent> BoundHealth;
	bool bStatsApplied = false;
};
