// AccessoryEffects_Damage.h
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffects_Damage.h
//
// Accessories that change how hard the player hits. All numbers are in DT_AccessoriesCPP; Magnitude is a fraction (0.15 = +15%)
// and Per Stack is what each extra copy adds. They work on weapon and skill hits.
//   Healthy Target (Herald's Signet)      above Threshold health
//   Wounded Target (Mercy-Taker's Band)   below Threshold health
//   Close Range (Brawler's Wraps)         within Radius
//   Weave (Duelist's Grips)               a melee hit raises the next ranged hit within Duration, and the other way round
//   After Skill (Echoing Bracer)          the next Count weapon hits within Duration of using a skill. The dash counts as one
//   Damage Multiplier (Glass Pact)        always, multiplied on top of everything else. Its cost is a Stat Modifier in the row
// Put the class in the row's Effect column.

#pragma once

#include "CoreMinimal.h"
#include "Accessory/AccessoryEffect.h"
#include "Items/PathfinderTypes.h"
#include "AccessoryEffects_Damage.generated.h"

UCLASS(Blueprintable, meta = (DisplayName = "Healthy Target Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_HealthyTarget : public UAccessoryEffect
{
	GENERATED_BODY()

public:
	virtual float GetDamageBonus(const FDamageInfo& Hit, const AActor* Target) const override;
};

UCLASS(Blueprintable, meta = (DisplayName = "Wounded Target Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_WoundedTarget : public UAccessoryEffect
{
	GENERATED_BODY()

public:
	virtual float GetDamageBonus(const FDamageInfo& Hit, const AActor* Target) const override;
};

UCLASS(Blueprintable, meta = (DisplayName = "Close Range Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_CloseRange : public UAccessoryEffect
{
	GENERATED_BODY()

public:
	virtual float GetDamageBonus(const FDamageInfo& Hit, const AActor* Target) const override;
};

UCLASS(Blueprintable, meta = (DisplayName = "Weave Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_Weave : public UAccessoryEffect
{
	GENERATED_BODY()

public:
	virtual float GetDamageBonus(const FDamageInfo& Hit, const AActor* Target) const override;

protected:
	virtual void NativeOnHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage) override;

private:
	double MeleeReadyUntil = -1.0;
	double RangedReadyUntil = -1.0;
};

UCLASS(Blueprintable, meta = (DisplayName = "After Skill Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_AfterSkill : public UAccessoryEffect
{
	GENERATED_BODY()

public:
	virtual float GetDamageBonus(const FDamageInfo& Hit, const AActor* Target) const override;

protected:
	virtual void NativeOnAcquired() override;
	virtual void NativeOnHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage) override;

private:
	UFUNCTION()
	void HandleSkillActivated(ESkillSlot Slot);

	int32 HitsLeft = 0;
	double ReadyUntil = -1.0;
};

UCLASS(Blueprintable, meta = (DisplayName = "Damage Multiplier Effect"))
class PATHFINDEROTHEREARTH_API UAccessoryEffect_DamageMultiplier : public UAccessoryEffect
{
	GENERATED_BODY()

public:
	virtual float GetDamageMultiplier(const FDamageInfo& Hit, const AActor* Target) const override;
};
