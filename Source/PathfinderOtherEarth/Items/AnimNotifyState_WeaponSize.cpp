// AnimNotifyState_WeaponSize.cpp
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotifyState_WeaponSize.cpp

#include "Items/AnimNotifyState_WeaponSize.h"

#include "Items/WeaponBase.h"
#include "Components/SkeletalMeshComponent.h"

UAnimNotifyState_WeaponSize::UAnimNotifyState_WeaponSize()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(120, 220, 160); // light green bar in the montage timeline
#endif
}

FString UAnimNotifyState_WeaponSize::GetNotifyName_Implementation() const
{
	return TEXT("Weapon Size");
}

void UAnimNotifyState_WeaponSize::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	// The editor preview has no weapon attached, so this simply does nothing there.
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(MeshComp ? MeshComp->GetOwner() : nullptr))
	{
		Weapon->SetMeleeWeaponSize(Size, GrowTime);
	}
}

void UAnimNotifyState_WeaponSize::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(MeshComp ? MeshComp->GetOwner() : nullptr))
	{
		Weapon->SetMeleeWeaponSize(1.f, ShrinkTime);
	}

	Super::NotifyEnd(MeshComp, Animation, EventReference);
}
