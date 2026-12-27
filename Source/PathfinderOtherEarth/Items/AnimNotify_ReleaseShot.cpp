// AnimNotify_ReleaseShot.cpp

#include "Items/AnimNotify_ReleaseShot.h"
#include "Items/WeaponBase.h"
#include "Components/SkeletalMeshComponent.h"

UAnimNotify_ReleaseShot::UAnimNotify_ReleaseShot()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(255, 140, 40); // orange in the montage timeline
#endif
}

void UAnimNotify_ReleaseShot::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	// The montage editor preview has no weapon, so this simply does nothing there.
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(MeshComp ? MeshComp->GetOwner() : nullptr))
	{
		Weapon->NotifyShotReleasePoint(Hand);
	}
}

FString UAnimNotify_ReleaseShot::GetNotifyName_Implementation() const
{
	return TEXT("Release Shot");
}
