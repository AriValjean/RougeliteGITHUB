// AnimNotifyState_WeaponTrail.cpp
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotifyState_WeaponTrail.cpp

#include "AnimNotifyState_WeaponTrail.h"

#include "Items/WeaponBase.h"
#include "Components/SkeletalMeshComponent.h"

UAnimNotifyState_WeaponTrail::UAnimNotifyState_WeaponTrail()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(120, 180, 255); // light blue bar in the montage timeline
#endif
}

FString UAnimNotifyState_WeaponTrail::GetNotifyName_Implementation() const
{
	return TEXT("Weapon Trail");
}

void UAnimNotifyState_WeaponTrail::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	// The editor preview has no weapon attached, so this simply does nothing there.
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(MeshComp ? MeshComp->GetOwner() : nullptr))
	{
		Weapon->BeginWeaponTrail(Hand);
	}
}

void UAnimNotifyState_WeaponTrail::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(MeshComp ? MeshComp->GetOwner() : nullptr))
	{
		Weapon->EndWeaponTrail();
	}

	Super::NotifyEnd(MeshComp, Animation, EventReference);
}
