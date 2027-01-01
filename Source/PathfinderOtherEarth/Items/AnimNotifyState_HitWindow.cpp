// AnimNotifyState_HitWindow.cpp
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotifyState_HitWindow.cpp

#include "AnimNotifyState_HitWindow.h"

#include "Items/WeaponBase.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotifyState_HitWindow::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	// A new hit: every enemy can be hit again, with this bar's damage and push.
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(MeshComp ? MeshComp->GetOwner() : nullptr))
	{
		Weapon->BeginMeleeHitWindow(DamageMultiplier, KnockbackMultiplier);
	}
}

void UAnimNotifyState_HitWindow::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(MeshComp ? MeshComp->GetOwner() : nullptr))
	{
		if (!Weapon->IsMeleeBusy()) return;
		Weapon->MarkMeleeHitFrame();
		Weapon->MeleeTraceAndDamage(TraceRadius, Hand);
	}
}
