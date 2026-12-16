// AnimNotifyState_WeaponTrail.h
// "Weapon Trail" notify state for melee swing montages. Place it over the slash itself (from the wind-up's end
// to the follow-through), not the whole montage: the blade trail (the melee slot's Trail FX in DT_WeaponDataCPP)
// plays only while it's active, then fades out.
//
// The effect is chosen per weapon in the data table, so every weapon of a class can share the same montages and
// still have its own trail (e.g. a brighter trail on Rare / Legendary weapons).
//
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotifyState_WeaponTrail.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Items/PathfinderTypes.h" // EWeaponHand
#include "AnimNotifyState_WeaponTrail.generated.h"

UCLASS(meta = (DisplayName = "Weapon Trail"))
class PATHFINDEROTHEREARTH_API UAnimNotifyState_WeaponTrail : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UAnimNotifyState_WeaponTrail();

	virtual FString GetNotifyName_Implementation() const override;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	/** Dual wield: which blade gets the trail for this slash (right-hand slash = Main Hand). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Trail")
	EWeaponHand Hand = EWeaponHand::MainHand;
};
