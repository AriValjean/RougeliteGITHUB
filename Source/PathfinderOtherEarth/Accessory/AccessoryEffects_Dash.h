// AccessoryEffects_Dash.h
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffects_Dash.h
//
// Accessories that react to the dash of any class (Blink, Charge and Guardian Leap too). All numbers are in DT_AccessoriesCPP:
//   Dash Speed (Windcaller's Anklet)    Magnitude = move speed, for Duration (+ Duration Per Stack), from the end of the dash
//   Dash Dodge (Hairsbreadth Anklet)    dodging an attack: the next weapon hit within Duration is a crit and Magnitude seconds come off
//                                       the dash cooldown, at most once per Internal Cooldown
//   Dash Shockwave (Thrice-Struck Bell) every Count dashes, where the dash ends: Magnitude x a melee hit in Radius, Second Magnitude = knockback
// Put the class in the row's Effect column.

#pragma once

#include "CoreMinimal.h"
#include "Accessory/AccessoryEffect.h"
#include "Items/PathfinderTypes.h"
#include "AccessoryEffects_Dash.generated.h"

/** Shared: hears when a dash starts and when it is over. */
UCLASS(Abstract)
class PATHFINDEROTHEREARTH_API UAccessoryEffect_DashBase : public UAccessoryEffect
{
	GENERATED_BODY()

protected:
	virtual void NativeOnAcquired() override;

	virtual void NativeOnDashStarted() {}

	/** The dash is over. A Blink that found no room and gave its charge back doesn't count. */
	virtual void NativeOnDashEnded() {}

private:
	UFUNCTION()
	void HandleSkillActivated(ESkillSlot Slot);

	void CheckDashEnded();

	FTimerHandle DashTimer;
	FVector DashStart = FVector::ZeroVector;
};

UCLASS(Blueprintable, meta = (DisplayName = "Dash Speed Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_DashSpeed : public UAccessoryEffect_DashBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnDashEnded() override;
};

UCLASS(Blueprintable, meta = (DisplayName = "Dash Dodge Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_DashDodge : public UAccessoryEffect_DashBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnAcquired() override;
	virtual void NativeOnDashStarted() override;

private:
	UFUNCTION()
	void HandleDamageBlocked(const FDamageInfo& DamageInfo, float BlockedDamage);

	double LastDashTime = -1000.0;
};

UCLASS(Blueprintable, meta = (DisplayName = "Dash Shockwave Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_DashShockwave : public UAccessoryEffect_DashBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnDashEnded() override;

private:
	int32 Dashes = 0;
};
