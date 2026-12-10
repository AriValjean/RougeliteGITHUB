// AnimNotify_HolsterWeapon.h
// "Holster Weapon": place it on the put-away montage at the frame where the hand reaches the back / hip.
// The equipped weapon then snaps to its holster sockets at that exact moment (AWeaponBase::NotifyHolsterPoint).
// Only does something while an auto-holster is in progress, so it is safe on any montage.
//
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotify_HolsterWeapon.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_HolsterWeapon.generated.h"

UCLASS(meta = (DisplayName = "Holster Weapon"))
class PATHFINDEROTHEREARTH_API UAnimNotify_HolsterWeapon : public UAnimNotify
{
	GENERATED_BODY()

public:
	UAnimNotify_HolsterWeapon();

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;
};
