// AnimNotify_HolsterWeapon.h
// "Holster Weapon": place it on the put-away montage at the frame where the hand reaches the back / hip.
// The equipped weapon then snaps to its holster sockets at that exact moment (AWeaponBase::NotifyHolsterPoint).
// With a Glide Time the weapon leaves the hand here and flies the rest of the way itself (the Crossbowman's chakrams, holstered where her hands can't reach).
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

	/** How long the weapon glides from the hand to its holster (at normal put-away speed). 0 = it snaps there. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Holster Weapon", meta = (ClampMin = "0.0", UIMax = "1.0", Units = "s"))
	float GlideTime = 0.f;

	/** How far the glide bends out behind the character, so the weapon doesn't cut through the back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Holster Weapon", meta = (ClampMin = "0.0", UIMax = "100.0", Units = "cm", EditCondition = "GlideTime > 0"))
	float GlideArc = 0.f;
};
