#include "CombatFX.h"
#include "Items/WeaponBase.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Engine/World.h"
#include "TimerManager.h"

void FCombatFXCue::Play(ACharacter* Hero, const FVector& Point, const FRotator& Facing) const
{
	if (!System || !Hero || !Hero->GetWorld() || Hero->GetNetMode() == NM_DedicatedServer) return;
	USceneComponent* Parent = nullptr;
	if (Anchor == ECombatFXAnchor::CharacterMesh) Parent = Hero->GetMesh();
	else if (Anchor != ECombatFXAnchor::EventPoint)
	{
		if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(Hero))
		{
			switch (Anchor)
			{
			case ECombatFXAnchor::RangedWeapon: Parent = Weapon->GetRangedMesh(); break;
			case ECombatFXAnchor::RangedOffHand: Parent = Weapon->GetRangedOffHandMesh(); break;
			case ECombatFXAnchor::MeleeWeapon: Parent = Weapon->GetMeleeMesh(); break;
			case ECombatFXAnchor::MeleeOffHand: Parent = Weapon->GetMeleeOffHandMesh(); break;
			default: break;
			}
		}
	}
	if (Anchor != ECombatFXAnchor::EventPoint && (!IsValid(Parent) || (!Socket.IsNone() && !Parent->DoesSocketExist(Socket))))
	{
		UE_LOG(LogTemp, Warning, TEXT("Combat FX %s: missing mesh or socket %s"), *GetNameSafe(System.Get()), *Socket.ToString());
		return;
	}
	UNiagaraComponent* FX = nullptr;
	if (Parent && bFollow)
	{
		FX = UNiagaraFunctionLibrary::SpawnSystemAttached(System, Parent, Socket, Offset, Rotation,
			FVector(Scale), EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::None, true);
	}
	else
	{
		const FTransform Base = Parent ? Parent->GetSocketTransform(Socket) : FTransform(Facing, Point);
		FX = UNiagaraFunctionLibrary::SpawnSystemAtLocation(Hero, System, Base.TransformPosition(Offset),
			(Base.GetRotation() * Rotation.Quaternion()).Rotator(), FVector(Scale));
	}
	if (FX && Lifetime > 0.f)
	{
		FTimerHandle Timeout;
		Hero->GetWorld()->GetTimerManager().SetTimer(Timeout, FTimerDelegate::CreateWeakLambda(FX,
			[FX](){ FX->DestroyComponent(); }), Lifetime, false);
	}
}
