// AnimNotify_FoldWeapon.h
// "Fold Weapon": place it on a put-away montage at the frame where the hand flicks the weapon shut (the Deadeye's war fan).
// The weapon then shows its Holstered Mesh (DT_WeaponDataCPP) while it is still in the hand; Holster Weapon puts it away later on.
// If the put-away is cut short (attack, stagger), the weapon opens again by itself.
// Only does something while an auto-holster is in progress, so it is safe on any montage.
//
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotify_FoldWeapon.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_FoldWeapon.generated.h"

UCLASS(meta = (DisplayName = "Fold Weapon"))
class PATHFINDEROTHEREARTH_API UAnimNotify_FoldWeapon : public UAnimNotify
{
	GENERATED_BODY()

public:
	UAnimNotify_FoldWeapon();

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;
};
