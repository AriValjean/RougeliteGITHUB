// AnimNotify_WeaponBurst.cpp
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotify_WeaponBurst.cpp

#include "Items/AnimNotify_WeaponBurst.h"
#include "Items/WeaponBase.h"
#include "Components/SkeletalMeshComponent.h"

UAnimNotify_WeaponBurst::UAnimNotify_WeaponBurst()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(190, 90, 255); // purple in the montage timeline
#endif
}

void UAnimNotify_WeaponBurst::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	// The montage editor preview has no weapon, so this simply does nothing there.
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(MeshComp ? MeshComp->GetOwner() : nullptr))
	{
		if (bMeleeSlot) Weapon->MarkMeleeHitFrame();
		Weapon->PerformAreaBurst(bMeleeSlot);
	}
}

FString UAnimNotify_WeaponBurst::GetNotifyName_Implementation() const
{
	return bMeleeSlot ? TEXT("Weapon Burst (M2)") : TEXT("Weapon Burst (M1)");
}
