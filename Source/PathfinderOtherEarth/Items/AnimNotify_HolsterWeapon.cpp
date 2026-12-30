// AnimNotify_HolsterWeapon.cpp
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotify_HolsterWeapon.cpp

#include "Items/AnimNotify_HolsterWeapon.h"
#include "Items/WeaponBase.h"
#include "Components/SkeletalMeshComponent.h"

UAnimNotify_HolsterWeapon::UAnimNotify_HolsterWeapon()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(255, 170, 60);
#endif
}

void UAnimNotify_HolsterWeapon::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	// The montage editor preview has no weapon, so this simply does nothing there.
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(MeshComp ? MeshComp->GetOwner() : nullptr))
	{
		Weapon->NotifyHolsterPoint(GlideTime, GlideArc);
	}
}

FString UAnimNotify_HolsterWeapon::GetNotifyName_Implementation() const
{
	return TEXT("Holster Weapon");
}
