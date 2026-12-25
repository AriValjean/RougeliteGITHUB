// AccessoryEffects_Kill.h
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffects_Kill.h
//
// Accessories that react to kills: weapon, skill and accessory kills all count. All numbers are in DT_AccessoriesCPP:
//   Kill Heal (Sanguine Locket)         Magnitude, Per Stack = share of max health healed per kill
//   Kill Frenzy (Frenzy Band)           Count kills within Threshold seconds: Magnitude = attack speed, Second Magnitude = move speed, for Duration
//   Kill Cooldown (Reaper's Hourglass)  Magnitude = seconds off the Basic's cooldown, at most once per Internal Cooldown
// Put the class in the row's Effect column.

#pragma once

#include "CoreMinimal.h"
#include "Accessory/AccessoryEffect.h"
#include "AccessoryEffects_Kill.generated.h"

UCLASS(Blueprintable, meta = (DisplayName = "Kill Heal Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_KillHeal : public UAccessoryEffect
{
	GENERATED_BODY()

protected:
	virtual void NativeOnKill(AActor* Victim) override;
};

UCLASS(Blueprintable, meta = (DisplayName = "Kill Frenzy Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_KillFrenzy : public UAccessoryEffect
{
	GENERATED_BODY()

protected:
	virtual void NativeOnKill(AActor* Victim) override;

private:
	TArray<double> KillTimes;
};

UCLASS(Blueprintable, meta = (DisplayName = "Kill Cooldown Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_KillCooldown : public UAccessoryEffect
{
	GENERATED_BODY()

protected:
	virtual void NativeOnKill(AActor* Victim) override;
};
