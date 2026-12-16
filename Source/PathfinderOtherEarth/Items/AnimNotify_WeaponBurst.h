// AnimNotify_WeaponBurst.h
// "Weapon Burst": place it on an attack montage at the frame the spell / slam goes off. The equipped weapon then
// runs Perform Area Burst for the chosen slot: every enemy in the slot's Burst Radius / Burst Angle cone in front
// of the character takes one weapon hit (damage, crit, impact FX, stagger, on-hit effects).
// Use it with Delivery = AreaBurst (e.g. the Battle Mage's melee spell). Several bursts in one montage = several hits.
//
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotify_WeaponBurst.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_WeaponBurst.generated.h"

UCLASS(meta = (DisplayName = "Weapon Burst"))
class PATHFINDEROTHEREARTH_API UAnimNotify_WeaponBurst : public UAnimNotify
{
	GENERATED_BODY()

public:
	UAnimNotify_WeaponBurst();

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

	/** On = the Melee slot's burst (M2). Off = the Ranged slot's (M1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Burst")
	bool bMeleeSlot = true;
};
