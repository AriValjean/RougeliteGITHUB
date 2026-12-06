// Skill_SnipersNest.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_SnipersNest.cpp

#include "Skills/Skill_SnipersNest.h"
#include "Skills/SkillComponent.h"
#include "Items/WeaponBase.h"
#include "Items/WeaponProjectile.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	/** Weapon Empowerment source (removed when the nest ends). */
	const FName SnipersNestSource(TEXT("SnipersNest"));
	constexpr float ZoomStep = 1.f / 60.f;
}

USkill_SnipersNest::USkill_SnipersNest()
{
	// Lasting skill: the cooldown starts when the nest ends.
	bCooldownStartsOnEnd = true;
}

void USkill_SnipersNest::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World || !OwningComponent)
	{
		EndSkill();
		return;
	}

	SetNestLock(true);

	// M1 becomes the sniper shot.
	FWeaponEmpowerment Empowerment;
	Empowerment.RangedProjectileOverride = SniperProjectileClass;
	Empowerment.RangedDamageMultiplier = Definition.Magnitude > 0.f ? Definition.Magnitude : 3.f;
	Empowerment.FireRateMultiplier = Definition.SecondaryMagnitude > 0.f ? Definition.SecondaryMagnitude : 0.5f;
	OwningComponent->SetWeaponEmpowerment(SnipersNestSource, Empowerment);

	// Dashing leaves the nest.
	OwningComponent->OnSkillActivated.AddUniqueDynamic(this, &USkill_SnipersNest::HandleSkillActivated);

	// Zoom in.
	if (UCameraComponent* Camera = Character->FindComponentByClass<UCameraComponent>())
	{
		ZoomCamera = Camera;
		if (!bFieldOfViewSaved)
		{
			SavedFieldOfView = Camera->FieldOfView;
			bFieldOfViewSaved = true;
		}
		StartZoom(ZoomedFieldOfView);
	}

	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(Character); Weapon && !Weapon->IsDrawn())
	{
		Weapon->Draw();
	}

	PlaySkillMontage();
	const float NestTime = FMath::Max(0.5f, GetModifiedValue(ESkillStat::Duration,
		Definition.EffectDuration > 0.f ? Definition.EffectDuration : 8.f));
	OnNestStarted(NestTime);

	World->GetTimerManager().SetTimer(NestTimer, FTimerDelegate::CreateWeakLambda(this, [this]() { EndSkill(); }), NestTime, false);
}

bool USkill_SnipersNest::TryRecast()
{
	// Second R press while nested: leave (no charge spent, cooldown starts now).
	if (IsActive())
	{
		EndSkill();
		return true;
	}
	return false;
}

void USkill_SnipersNest::HandleSkillActivated(ESkillSlot ActivatedSlot)
{
	if (IsActive() && ActivatedSlot == ESkillSlot::Dash)
	{
		EndSkill();
	}
}

void USkill_SnipersNest::SetNestLock(bool bLock)
{
	ACharacter* Character = GetOwningCharacter();
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;

	if (bLock)
	{
		if (bNestLocked || !Character)
		{
			return;
		}
		bNestLocked = true;

		// Rooted: WASD ignored (the mouse still turns the camera).
		if (AController* Controller = Character->GetController())
		{
			Controller->SetIgnoreMoveInput(true);
			LockedController = Controller;
		}
		// Face where the camera looks (the standard aim-mode swap).
		if (Movement)
		{
			if (!Movement->IsFalling())
			{
				Movement->StopMovementImmediately();
			}
			bSavedOrientRotationToMovement = Movement->bOrientRotationToMovement;
			bSavedUseControllerDesiredRotation = Movement->bUseControllerDesiredRotation;
			Movement->bOrientRotationToMovement = false;
			Movement->bUseControllerDesiredRotation = true;
		}
		return;
	}

	if (!bNestLocked)
	{
		return;
	}
	bNestLocked = false;

	if (LockedController.IsValid())
	{
		LockedController->SetIgnoreMoveInput(false);
	}
	LockedController.Reset();
	if (Movement)
	{
		Movement->bOrientRotationToMovement = bSavedOrientRotationToMovement;
		Movement->bUseControllerDesiredRotation = bSavedUseControllerDesiredRotation;
	}
}

void USkill_SnipersNest::StartZoom(float NewTargetFOV)
{
	TargetFieldOfView = NewTargetFOV;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(ZoomTimer, this, &USkill_SnipersNest::UpdateZoom, ZoomStep, true);
	}
}

void USkill_SnipersNest::UpdateZoom()
{
	UCameraComponent* Camera = ZoomCamera.Get();
	UWorld* World = GetWorld();
	if (!Camera || !World)
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(ZoomTimer);
		}
		return;
	}

	const float NewFOV = FMath::FInterpTo(Camera->FieldOfView, TargetFieldOfView, ZoomStep, ZoomSpeed);
	if (FMath::IsNearlyEqual(NewFOV, TargetFieldOfView, 0.1f))
	{
		Camera->SetFieldOfView(TargetFieldOfView);
		World->GetTimerManager().ClearTimer(ZoomTimer);

		// Back to normal: forget the saved value so the next nest reads the current one.
		if (!IsActive())
		{
			bFieldOfViewSaved = false;
		}
		return;
	}
	Camera->SetFieldOfView(NewFOV);
}

void USkill_SnipersNest::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(NestTimer);
	}

	SetNestLock(false);

	if (OwningComponent)
	{
		OwningComponent->RemoveWeaponEmpowerment(SnipersNestSource);
		OwningComponent->OnSkillActivated.RemoveDynamic(this, &USkill_SnipersNest::HandleSkillActivated);
	}

	// Zoom back out smoothly.
	if (bFieldOfViewSaved)
	{
		StartZoom(SavedFieldOfView);
	}

	// Stop the nest pose (if the row has one).
	if (ACharacter* Character = GetOwningCharacter())
	{
		if (UAnimMontage* Pose = Definition.Montage.Get())
		{
			Character->StopAnimMontage(Pose);
		}
	}

	OnNestEnded();
}

void USkill_SnipersNest::NativeOnRemoved()
{
	// Kit rebuilt / player removed: snap the camera back right away.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ZoomTimer);
	}
	if (UCameraComponent* Camera = ZoomCamera.Get(); Camera && bFieldOfViewSaved)
	{
		Camera->SetFieldOfView(SavedFieldOfView);
	}
	bFieldOfViewSaved = false;
	Super::NativeOnRemoved();
}
