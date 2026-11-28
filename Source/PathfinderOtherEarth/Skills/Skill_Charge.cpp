// Skill_Charge.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Charge.cpp

#include "Skills/Skill_Charge.h"
#include "Skills/SkillComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"

namespace
{
	const FName ChargeDamageSource(TEXT("Charge"));
	constexpr float ChargeTickRate = 1.f / 60.f;
	constexpr float WallCheckGrace = 0.15f; // seconds before a slowdown can count as a wall
}

USkill_Charge::USkill_Charge()
{
	bCooldownStartsOnEnd = true;
	bEndOnAttackInput = true;
}

bool USkill_Charge::CanActivate_Implementation() const
{
	if (!Super::CanActivate_Implementation())
	{
		return false;
	}
	const ACharacter* Character = GetOwningCharacter();
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	return Movement && !Movement->IsFalling(); // no charging in the air
}

void USkill_Charge::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Character || !World || !Movement || !OwningComponent)
	{
		EndSkill();
		return;
	}

	// Start in the direction the Warrior is facing.
	ChargeDirection = Character->GetActorForwardVector().GetSafeNormal2D();
	bHoldMode = false;
	bReleased = false;
	StartTime = World->GetTimeSeconds();
	HitThisCharge.Reset();
	PendingEndReason = EChargeEndReason::Interrupted;

	TapDuration = FMath::Max(0.1f, GetModifiedValue(ESkillStat::Duration, Definition.EffectDuration));
	MaxHold = FMath::Max(TapDuration, GetModifiedValue(ESkillStat::Duration,
		Definition.SecondaryMagnitude > 0.f ? Definition.SecondaryMagnitude : 5.f));

	// Speed boost, WASD ignored, pass through enemies, damage reduction.
	SavedMaxWalkSpeed = Movement->MaxWalkSpeed;
	ChargeSpeed = SavedMaxWalkSpeed * (1.f + FMath::Max(0.f, Definition.Magnitude));
	Movement->MaxWalkSpeed = ChargeSpeed;
	Movement->Velocity = ChargeDirection * ChargeSpeed; // full speed instantly, no wind-up

	if (AController* Controller = Character->GetController())
	{
		Controller->SetIgnoreMoveInput(true);
		LockedController = Controller;
	}
	if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
	{
		SavedPawnResponse = Capsule->GetCollisionResponseToChannel(ECC_Pawn);
		Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	}
	if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(Character))
	{
		Health->SetDamageTakenModifier(ChargeDamageSource, -FMath::Clamp(DamageReduction, 0.f, 1.f));
	}
	bCharacterModified = true;

	PlaySkillMontage();
	OnChargeStarted(ChargeDirection);

	World->GetTimerManager().SetTimer(TickTimer, this, &USkill_Charge::TickCharge, ChargeTickRate, true);
}

void USkill_Charge::NativeOnInputReleased()
{
	bReleased = true;

	// Released during a hold charge: stop now. (Released inside the tap window: the tap keeps going.)
	if (bHoldMode)
	{
		EndCharge(EChargeEndReason::Finished);
	}
}

void USkill_Charge::TickCharge()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!IsActive() || !Character || !World || !Movement)
	{
		return;
	}

	const float Elapsed = static_cast<float>(World->GetTimeSeconds() - StartTime);

	// Tap window over with Shift still held: becomes a steerable hold charge.
	if (!bHoldMode && !bReleased && Elapsed >= TapWindow)
	{
		bHoldMode = true;
		OnHoldChargeStarted();
	}

	// Time limits.
	if ((!bHoldMode && Elapsed >= TapDuration) || (bHoldMode && Elapsed >= MaxHold))
	{
		EndCharge(EChargeEndReason::Finished);
		return;
	}

	// Ran off a ledge.
	if (Movement->IsFalling())
	{
		EndCharge(EChargeEndReason::LeftGround);
		return;
	}

	// Ran into a wall: speed collapsed after the start-up.
	const float HorizontalSpeed = FVector(Movement->Velocity.X, Movement->Velocity.Y, 0.f).Size();
	if (Elapsed > WallCheckGrace && HorizontalSpeed < ChargeSpeed * WallStopSpeedFraction)
	{
		EndCharge(EChargeEndReason::HitWall);
		return;
	}

	// Hold charge: turn toward the camera direction at Turn Rate.
	if (bHoldMode)
	{
		const float CurrentYaw = ChargeDirection.Rotation().Yaw;
		const float TargetYaw = Character->GetControlRotation().Yaw;
		const float MaxStep = TurnRate * ChargeTickRate;
		const float Delta = FMath::Clamp(FMath::FindDeltaAngleDegrees(CurrentYaw, TargetYaw), -MaxStep, MaxStep);
		ChargeDirection = FRotator(0.f, CurrentYaw + Delta, 0.f).Vector();
	}

	// Drive forward (forced, since WASD is ignored) and face the charge.
	Movement->MaxWalkSpeed = ChargeSpeed;
	Character->AddMovementInput(ChargeDirection, 1.f, /*bForce*/ true);
	Character->SetActorRotation(FRotator(0.f, ChargeDirection.Rotation().Yaw, 0.f));

	HitEnemiesAround();
}

void USkill_Charge::HitEnemiesAround()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World)
	{
		return;
	}

	const float Radius = FMath::Max(10.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChargeHit), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, Character->GetActorLocation(), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius), Params);

	const float BaseDamage = GetModifiedValue(ESkillStat::Damage, Definition.Damage);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target || HitThisCharge.Contains(Target))
		{
			continue;
		}
		if (const APawn* Pawn = Cast<APawn>(Target); Pawn && Pawn->IsPlayerControlled())
		{
			continue;
		}
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
		if (!Health || Health->IsDead())
		{
			continue;
		}
		HitThisCharge.Add(Target);

		float FinalDamage = 0.f;
		bool bCrit = false;
		if (BaseDamage > 0.f)
		{
			ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit,
				EDamageResponse::DefaultReaction, FinalDamage, bCrit);
		}

		// Shove aside: away from the charge line, a bit forward. Elites / bosses resist (stagger instead).
		if (ShoveForce > 0.f && !Health->IsDead())
		{
			if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target))
			{
				const FVector ToTarget = Target->GetActorLocation() - Character->GetActorLocation();
				const FVector Right = FVector::CrossProduct(FVector::UpVector, ChargeDirection);
				const float Side = FVector::DotProduct(ToTarget, Right) >= 0.f ? 1.f : -1.f;
				const FVector ShoveDirection = (Right * Side + ChargeDirection * 0.5f).GetSafeNormal();
				Status->ApplyKnockback(Target->GetActorLocation() - ShoveDirection * 100.f, ShoveForce, ShoveLift);
			}
		}

		OnChargeHit(Target, FinalDamage);
	}
}

void USkill_Charge::EndCharge(EChargeEndReason Reason)
{
	if (!IsActive())
	{
		return;
	}
	PendingEndReason = Reason;
	EndSkill(); // -> NativeOnSkillEnded, then the cooldown starts
}

void USkill_Charge::NativeOnSkillEnded()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TickTimer);
	}

	const EChargeEndReason Reason = PendingEndReason;
	PendingEndReason = EChargeEndReason::Interrupted; // anything not ended by Tick Charge counts as interrupted

	RestoreCharacter();

	// Animation: stop the loop; blend out with the end animation unless an attack cut it.
	if (ACharacter* Character = GetOwningCharacter())
	{
		if (UAnimMontage* Loop = Definition.Montage.Get())
		{
			Character->StopAnimMontage(Loop);
		}
		if (Reason != EChargeEndReason::Interrupted && ChargeEndMontage)
		{
			Character->PlayAnimMontage(ChargeEndMontage);
		}
	}

	OnChargeEnded(Reason);
}

void USkill_Charge::RestoreCharacter()
{
	if (!bCharacterModified)
	{
		return;
	}
	bCharacterModified = false;

	ACharacter* Character = GetOwningCharacter();
	if (UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr)
	{
		Movement->MaxWalkSpeed = SavedMaxWalkSpeed;
		// Drop back to normal speed right away (the end animation sells the slowdown).
		const FVector Horizontal(Movement->Velocity.X, Movement->Velocity.Y, 0.f);
		if (Horizontal.Size() > SavedMaxWalkSpeed)
		{
			const FVector Clamped = Horizontal.GetSafeNormal() * SavedMaxWalkSpeed;
			Movement->Velocity = FVector(Clamped.X, Clamped.Y, Movement->Velocity.Z);
		}
	}
	if (LockedController.IsValid())
	{
		LockedController->SetIgnoreMoveInput(false);
	}
	LockedController.Reset();

	if (UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr)
	{
		Capsule->SetCollisionResponseToChannel(ECC_Pawn, SavedPawnResponse);
	}
	if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(Character))
	{
		Health->RemoveDamageTakenModifier(ChargeDamageSource);
	}
	HitThisCharge.Reset();
}
