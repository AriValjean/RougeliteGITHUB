// AnimNotify_WeaponProjectile.h
// "Weapon Projectile": place it on a MELEE attack montage at the frame the spell leaves (the Wizard's star crescents). The
// equipped weapon then sends the melee slot's Projectile Class from the character's chest toward the crosshair.
// Use it with a melee slot whose Delivery = Projectile. The slot holds the base numbers (Damage, Knockback, Trace Range);
// Cast Settings say how this one cast differs: slant, size, damage and push. Several of these in one montage = several projectiles.
// Ranged montages use "Release Shot" instead.
//
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotify_WeaponProjectile.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Items/WeaponProjectile.h"
#include "AnimNotify_WeaponProjectile.generated.h"

UCLASS(meta = (DisplayName = "Weapon Projectile"))
class PATHFINDEROTHEREARTH_API UAnimNotify_WeaponProjectile : public UAnimNotify
{
	GENERATED_BODY()

public:
	UAnimNotify_WeaponProjectile();

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

	/** How this cast differs from the melee slot's numbers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon Projectile", meta = (ShowOnlyInnerProperties))
	FProjectileCast CastSettings;
};
