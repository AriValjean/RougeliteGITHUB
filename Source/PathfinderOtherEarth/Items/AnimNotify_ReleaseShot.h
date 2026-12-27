// AnimNotify_ReleaseShot.h
// "Release Shot": place it on a ranged attack montage at the frame the shot leaves the hand (the palm is out, the string is
// let go). The equipped weapon then runs Release Shot: attack sound, muzzle flash and the projectile / hitscan / strike.
// A ranged montage without one fires on the click, like before.
//
// The shot still waits until the character faces the aim. If something cuts the montage before this frame (dash, stagger),
// no shot leaves and the weapon is ready again.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Items/PathfinderTypes.h"
#include "AnimNotify_ReleaseShot.generated.h"

UCLASS(meta = (DisplayName = "Release Shot"))
class PATHFINDEROTHEREARTH_API UAnimNotify_ReleaseShot : public UAnimNotify
{
	GENERATED_BODY()

public:
	UAnimNotify_ReleaseShot();

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

	/** Where the shot leaves from. Main Hand = the weapon (or right hand), Off Hand = the off-hand weapon (or left hand), Both Hands = between them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Release Shot")
	EWeaponHand Hand = EWeaponHand::MainHand;
};
