// AnimNotify_WeaponProjectile.cpp
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotify_WeaponProjectile.cpp

#include "Items/AnimNotify_WeaponProjectile.h"
#include "Items/WeaponBase.h"
#include "Components/SkeletalMeshComponent.h"

UAnimNotify_WeaponProjectile::UAnimNotify_WeaponProjectile()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(205, 220, 255); // silver in the montage timeline
#endif
}

void UAnimNotify_WeaponProjectile::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	// The montage editor preview has no weapon, so this simply does nothing there.
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(MeshComp ? MeshComp->GetOwner() : nullptr))
	{
		Weapon->MarkMeleeHitFrame();
		Weapon->CastMeleeProjectile(CastSettings);
	}
}

FString UAnimNotify_WeaponProjectile::GetNotifyName_Implementation() const
{
	return TEXT("Weapon Projectile (M2)");
}
