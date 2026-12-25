// AccessoryEffects_Hit.h
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffects_Hit.h
//
// Accessories that react to a hit, given or taken. All numbers are in DT_AccessoriesCPP:
//   Crit Frenzy (Predator's Monocle)     every weapon or skill crit: Magnitude attack speed for Duration, adds up to Count times
//   Hurt Barrier (Stubborn Heart Choker) a hit above Threshold of max health gives a barrier of Magnitude x max health, once per Internal
//                                        Cooldown. It fades like every barrier (Health Component)
//   Weapon Explosion (Oculus of Ruin)    weapon hits deal Magnitude of their damage to everything within Radius, the enemy hit too.
//                                        Internal Cooldown keeps one swing through a crowd from exploding once per enemy
//   Chain Lightning (Thalvorn's Sigil)   melee hits jump to Count more enemies, each at most Radius from the last, for Magnitude of the
//                                        damage. Internal Cooldown as above
// Put the class in the row's Effect column.

#pragma once

#include "CoreMinimal.h"
#include "Accessory/AccessoryEffect.h"
#include "AccessoryEffects_Hit.generated.h"

UCLASS(Blueprintable, meta = (DisplayName = "Crit Frenzy Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_CritFrenzy : public UAccessoryEffect
{
	GENERATED_BODY()

protected:
	virtual void NativeOnHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage) override;
	virtual void NativeOnTimedStatsEnded() override;

private:
	int32 Stacks = 0;
};

UCLASS(Blueprintable, meta = (DisplayName = "Hurt Barrier Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_HurtBarrier : public UAccessoryEffect
{
	GENERATED_BODY()

protected:
	virtual void NativeOnAcquired() override;

private:
	UFUNCTION()
	void HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage);
};

UCLASS(Blueprintable, meta = (DisplayName = "Weapon Explosion Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_WeaponExplosion : public UAccessoryEffect
{
	GENERATED_BODY()

protected:
	virtual void NativeOnHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage) override;
};

UCLASS(Blueprintable, meta = (DisplayName = "Chain Lightning Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_ChainLightning : public UAccessoryEffect
{
	GENERATED_BODY()

protected:
	virtual void NativeOnHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage) override;
};
