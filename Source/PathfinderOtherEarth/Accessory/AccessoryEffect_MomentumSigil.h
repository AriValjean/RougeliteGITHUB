// AccessoryEffect_MomentumSigil.h
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffect_MomentumSigil.h
//
// Momentum Sigil: when a skill crits, every OTHER skill slot (Dash included) gets its cooldown cut.
//   Seconds cut = the accessory row's Magnitude (+ PerStack for each extra copy).
//   Triggers at most once per Internal Cooldown, so multi-hit skills (Volley, Rain of Arrows) don't wipe cooldowns.
// Put this class (or a Blueprint child of it, to tune Internal Cooldown) in the row's Effect column.

#pragma once

#include "CoreMinimal.h"
#include "Accessory/AccessoryEffect.h"
#include "Items/PathfinderTypes.h"
#include "AccessoryEffect_MomentumSigil.generated.h"

class USkillComponent;

UCLASS(Blueprintable, meta = (DisplayName = "Momentum Sigil Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_MomentumSigil : public UAccessoryEffect
{
	GENERATED_BODY()

protected:
	virtual void NativeOnAcquired() override;

	/** Seconds between triggers. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Momentum Sigil", meta = (ClampMin = "0.0", Units = "s"))
	float InternalCooldown = 1.f;

	/** Blueprint hook for FX / sound: a crit just cut the other cooldowns. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Momentum Sigil")
	void OnMomentumTriggered(ESkillSlot CritSlot, float SecondsCut);

private:
	UFUNCTION()
	void HandleSkillCrit(ESkillSlot CritSlot);

	TWeakObjectPtr<USkillComponent> SkillComponent;
	double LastTriggerTime = -1000.0;
};
