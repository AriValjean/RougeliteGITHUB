// AnimNotify_FoldWeapon.cpp
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotify_FoldWeapon.cpp

#include "Items/AnimNotify_FoldWeapon.h"
#include "Items/WeaponBase.h"
#include "Components/SkeletalMeshComponent.h"

UAnimNotify_FoldWeapon::UAnimNotify_FoldWeapon()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(255, 210, 120);
#endif
}

void UAnimNotify_FoldWeapon::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	// The montage editor preview has no weapon, so this simply does nothing there.
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(MeshComp ? MeshComp->GetOwner() : nullptr))
	{
		Weapon->NotifyFoldPoint();
	}
}

FString UAnimNotify_FoldWeapon::GetNotifyName_Implementation() const
{
	return TEXT("Fold Weapon");
}
