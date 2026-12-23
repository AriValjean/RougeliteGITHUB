// AccessoryEffect_MisersTooth.h
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffect_MisersTooth.h
//
// Miser's Tooth: the more unspent gold the player carries, the more damage they deal. Spending gold lowers it right away.
// All numbers are in its DT_AccessoriesCPP row:
//   Magnitude = bonus per 100 gold (0.02 = 2%), Per Stack = extra per additional copy, Max Magnitude = highest bonus (0.3 = 30%).
// The bonus goes on the Attack Damage stat, so it works on weapons and skills and shows on the Stats page.
// Put this class in the row's Effect column.

#pragma once

#include "CoreMinimal.h"
#include "Accessory/AccessoryEffect.h"
#include "AccessoryEffect_MisersTooth.generated.h"

class UCurrencyManagerComponent;

UCLASS(Blueprintable, meta = (DisplayName = "Miser's Tooth Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_MisersTooth : public UAccessoryEffect
{
	GENERATED_BODY()

public:
	/** Damage bonus as a fraction (0.1 = +10%). Only whole hundreds of gold count. MaxBonus 0 = no limit. */
	static float ComputeBonus(int32 Gold, float BonusPer100Gold, float MaxBonus);

protected:
	virtual void NativeOnAcquired() override;
	virtual void NativeOnStackChanged(int32 NewStackCount) override;

private:
	UFUNCTION()
	void HandleGoldChanged(int32 NewGold);

	TWeakObjectPtr<UCurrencyManagerComponent> Wallet;
	float CurrentBonus = 0.f;
};
