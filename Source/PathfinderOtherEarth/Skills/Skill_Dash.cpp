// Skill_Dash.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Dash.cpp

#include "Skills/Skill_Dash.h"
#include "Skills/SkillComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "TimerManager.h"

bool USkill_Dash::CanActivate_Implementation() const
{
	if (!Super::CanActivate_Implementation())
	{
		return false;
	}
	const ACharacter* Character = GetOwningCharacter();
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement || Movement->MovementMode == MOVE_None)
	{
		return false;
	}
	return bAllowInAir || !Movement->IsFalling();
}

float USkill_Dash::GetSideInputSign() const
{
	const ACharacter* Character = GetOwningCharacter();
	if (!Character)
	{
		return 0.f;
	}

	const FRotator AimYaw(0.f, Character->GetControlRotation().Yaw, 0.f);
	const FVector AimRight = FRotationMatrix(AimYaw).GetUnitAxis(EAxis::Y);

	FVector Input = Character->GetLastMovementInputVector();
	Input.Z = 0.f;
	if (Input.SizeSquared() <= KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}
	const float Side = FVector::DotProduct(Input.GetSafeNormal(), AimRight);
	return Side > 0.3f ? 1.f : (Side < -0.3f ? -1.f : 0.f);
}

FVector USkill_Dash::GetDashDirection() const
{
	const ACharacter* Character = GetOwningCharacter();
	if (!Character)
	{
		return FVector::ForwardVector;
	}

	// Flat camera/crosshair forward and right (yaw only).
	const FRotator AimYaw(0.f, Character->GetControlRotation().Yaw, 0.f);
	const FVector AimForward = AimYaw.Vector();
	const FVector AimRight = FRotationMatrix(AimYaw).GetUnitAxis(EAxis::Y);

	// Holding left/right (A/D) relative to the camera: -1 = left, +1 = right, 0 = neither.
	const float SideSign = GetSideInputSign();
	const float SideRadians = FMath::DegreesToRadians(SideInputAngle);

	switch (Direction)
	{
	case EDashDirection::AwayFromAim:
		// Straight back, tilted toward A/D by Side Input Angle.
		return (-AimForward * FMath::Cos(SideRadians * FMath::Abs(SideSign))
			+ AimRight * SideSign * FMath::Sin(SideRadians)).GetSafeNormal();
	case EDashDirection::TowardAim:
		return (AimForward * FMath::Cos(SideRadians * FMath::Abs(SideSign))
			+ AimRight * SideSign * FMath::Sin(SideRadians)).GetSafeNormal();
	case EDashDirection::MovementInput:
	default:
	{
		FVector Input = Character->GetLastMovementInputVector();
		Input.Z = 0.f;
		if (Input.SizeSquared() > KINDA_SMALL_NUMBER)
		{
			return Input.GetSafeNormal();
		}
		return Character->GetActorForwardVector().GetSafeNormal2D();
	}
	}
}

UAnimMontage* USkill_Dash::PickRootMotionMontage(float SideSign)
{
	// Straight: the Blueprint's montage, else the row's Montage.
	UAnimMontage* Straight = RootMotionMontage ? RootMotionMontage.Get() : Definition.Montage.LoadSynchronous();

	if (SideSign < 0.f && RootMotionMontageLeft)
	{
		return RootMotionMontageLeft;
	}
	if (SideSign > 0.f && RootMotionMontageRight)
	{
		return RootMotionMontageRight;
	}
	return Straight;
}

bool USkill_Dash::StartRootMotionDash(ACharacter* Character, float SideSign)
{
	UAnimMontage* Montage = PickRootMotionMontage(SideSign);
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	UAnimInstance* AnimInstance = Mesh ? Mesh->GetAnimInstance() : nullptr;
	if (!Montage || !AnimInstance)
	{
		return false;
	}

	// Shorter / longer than the animation, but always the same length.
	Character->SetAnimRootMotionTranslationScale(RootMotionScale);
	bAppliedRootMotionScale = true;

	const float PlayRate = FMath::Max(0.1f, RootMotionPlayRate);
	const float Length = Character->PlayAnimMontage(Montage, PlayRate);
	if (Length <= 0.f)
	{
		Character->SetAnimRootMotionTranslationScale(1.f);
		bAppliedRootMotionScale = false;
		return false;
	}
	ActiveDashMontage = Montage;

	// The dash ends when the montage starts blending out (finished or interrupted),
	// so the player can act again during the blend back to normal.
	FOnMontageBlendingOutStarted BlendingOut;
	BlendingOut.BindUObject(this, &USkill_Dash::OnDashMontageBlendingOut);
	AnimInstance->Montage_SetBlendingOutDelegate(BlendingOut, Montage);

	// Safety net in case the montage never reports back (e.g. the anim instance was replaced).
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(DashTimer, this, &USkill_Dash::FinishDash, Length + 0.5f, false);
	}
	return true;
}

void USkill_Dash::OnDashMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage && Montage == ActiveDashMontage)
	{
		FinishDash();
	}
}

void USkill_Dash::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	UWorld* World = GetWorld();
	if (!Movement || !World || !OwningComponent)
	{
		EndSkill();
		return;
	}

	const float SideSign = GetSideInputSign();
	CurrentDashDirection = GetDashDirection();

	// Facing: a step back keeps looking at the crosshair, other dashes face where they go.
	// (Root motion dashes need this: the animation moves the character relative to where it faces.)
	if (bRotateToDashDirection)
	{
		// A step back keeps facing the crosshair exactly (even when angled by A/D).
		const float FaceYaw = (Direction == EDashDirection::AwayFromAim)
			? Character->GetControlRotation().Yaw
			: CurrentDashDirection.Rotation().Yaw;
		Character->SetActorRotation(FRotator(0.f, FaceYaw, 0.f));
	}

	// State tags (damage checks State.Invincible, CanPerformAction checks State.Dashing).
	// Root motion dashes with Invincible During Dash unticked get State.Invincible from the
	// Invincible Window notify state in the montage instead.
	OwningComponent->AddStateTag(TAG_State_Dashing);
	if (bInvincibleDuringDash)
	{
		OwningComponent->AddStateTag(TAG_State_Invincible);
	}

	// Let the capsule slide through enemies (restored when the dash ends).
	if (bPassThroughEnemies)
	{
		if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			SavedPawnResponse = Capsule->GetCollisionResponseToChannel(ECC_Pawn);
			Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
			bChangedCollision = true;
		}
	}

	// Animation-driven: the montage's root motion moves the character and decides when the dash ends.
	const bool bRootMotionStarted = bUseRootMotion && StartRootMotionDash(Character, SideSign);

	if (!bRootMotionStarted)
	{
		if (bUseRootMotion)
		{
			UE_LOG(LogTemp, Warning, TEXT("Skill_Dash %s: Use Root Motion is on but no montage could play; using the code-driven dash."),
				*GetSkillRow().ToString());
		}

		// Accessories / ability cards can change these (e.g. +20% dash distance).
		const float FinalDistance = FMath::Max(0.f, OwningComponent->GetModifiedSkillValue(GetSlot(), ESkillStat::Distance, DashDistance));
		const float FinalDuration = FMath::Max(0.05f, OwningComponent->GetModifiedSkillValue(GetSlot(), ESkillStat::Duration, DashDuration));

		// Root Motion Source: fixed distance over fixed time.
		TSharedPtr<FRootMotionSource_ConstantForce> Force = MakeShared<FRootMotionSource_ConstantForce>();
		Force->InstanceName = TEXT("SkillDash");
		Force->AccumulateMode = ERootMotionAccumulateMode::Override;
		Force->Priority = 5;
		Force->Force = CurrentDashDirection * (FinalDistance / FinalDuration);
		Force->Duration = FinalDuration;
		// Keep some momentum after the dash, but never faster than normal run speed.
		Force->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
		Force->FinishVelocityParams.ClampVelocity = Movement->MaxWalkSpeed;
		RootMotionID = Movement->ApplyRootMotionSource(Force);

		PlaySkillMontage();
		World->GetTimerManager().SetTimer(DashTimer, this, &USkill_Dash::FinishDash, FinalDuration, false);
	}

	// Damage dashes: sweep the path every frame.
	if (bDealsDamage)
	{
		HitActorsThisDash.Reset();
		LastSweepLocation = Character->GetActorLocation();
		SweepForHits(); // catches enemies already touching us at the start
		World->GetTimerManager().SetTimer(HitTimer, this, &USkill_Dash::SweepForHits, 1.f / 60.f, true);
	}

	OnDashStarted(CurrentDashDirection);
}

void USkill_Dash::SweepForHits()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World || !OwningComponent)
	{
		return;
	}

	const FVector Current = Character->GetActorLocation();
	const float Radius = FMath::Max(1.f, OwningComponent->GetModifiedSkillValue(GetSlot(), ESkillStat::Radius, HitRadius));

	TArray<FHitResult> Hits;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillDashSweep), false, Character);
	World->SweepMultiByObjectType(Hits, LastSweepLocation, Current, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius), Params);
	LastSweepLocation = Current;

	const float BaseDamage = OwningComponent->GetModifiedSkillValue(GetSlot(), ESkillStat::Damage, Definition.Damage);

	for (const FHitResult& Hit : Hits)
	{
		AActor* Target = Hit.GetActor();
		if (!Target || Target == Character || HitActorsThisDash.Contains(Target))
		{
			continue;
		}

		// Only enemies: skip anything the player controls and anything without health.
		if (const APawn* TargetPawn = Cast<APawn>(Target); TargetPawn && TargetPawn->IsPlayerControlled())
		{
			continue;
		}
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
		if (!Health || Health->IsDead())
		{
			continue;
		}

		HitActorsThisDash.Add(Target);

		float FinalDamage = 0.f;
		bool bCrit = false;
		if (BaseDamage > 0.f)
		{
			const EDamageResponse Response = Knockback > 0.f ? EDamageResponse::Knockback : EDamageResponse::DefaultReaction;
			ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit, Response, FinalDamage, bCrit);
		}

		// Knockback along the dash, through the Status Effect component (elites / bosses resist or stagger).
		if (Knockback > 0.f && !Health->IsDead())
		{
			if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target))
			{
				Status->ApplyKnockback(Target->GetActorLocation() - CurrentDashDirection * 100.f, Knockback, Knockback * 0.25f);
			}
		}

		// Flourish: every enemy hit cuts the time left on this dash's cooldown (works with extra dash charges).
		if (Definition.Magnitude > 0.f)
		{
			OwningComponent->ReduceCooldown(GetSlot(), Definition.Magnitude);
		}

		OnDashHit(Target, FinalDamage, bCrit);
	}
}

void USkill_Dash::FinishDash()
{
	RootMotionID = 0; // the source already ended on its own
	EndSkill();
}

void USkill_Dash::RestoreCollision()
{
	if (!bChangedCollision)
	{
		return;
	}
	if (ACharacter* Character = GetOwningCharacter())
	{
		if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			Capsule->SetCollisionResponseToChannel(ECC_Pawn, SavedPawnResponse);
		}
	}
	bChangedCollision = false;
}

void USkill_Dash::NativeOnSkillEnded()
{
	UWorld* World = GetWorld();
	ACharacter* Character = GetOwningCharacter();

	// Last sweep for the final stretch of the dash, then stop sweeping.
	if (bDealsDamage && World && World->GetTimerManager().IsTimerActive(HitTimer))
	{
		SweepForHits();
	}
	if (World)
	{
		World->GetTimerManager().ClearTimer(DashTimer);
		World->GetTimerManager().ClearTimer(HitTimer);
	}
	HitActorsThisDash.Reset();

	// Cut short (e.g. class changed mid-dash): stop the movement too.
	if (RootMotionID != 0)
	{
		if (Character)
		{
			Character->GetCharacterMovement()->RemoveRootMotionSourceByID(RootMotionID);
		}
		RootMotionID = 0;
	}

	// Root motion dash: put the distance scale back, and stop the montage if it is still playing
	// (only when the dash was cut short; a finished dash is already blending out).
	if (bAppliedRootMotionScale && Character)
	{
		Character->SetAnimRootMotionTranslationScale(1.f);
	}
	bAppliedRootMotionScale = false;

	if (UAnimMontage* Montage = ActiveDashMontage)
	{
		ActiveDashMontage = nullptr;
		USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
		if (UAnimInstance* AnimInstance = Mesh ? Mesh->GetAnimInstance() : nullptr)
		{
			if (AnimInstance->Montage_IsPlaying(Montage))
			{
				AnimInstance->Montage_Stop(0.15f, Montage);
			}
		}
	}

	RestoreCollision();

	if (OwningComponent)
	{
		OwningComponent->RemoveStateTag(TAG_State_Dashing);
		OwningComponent->RemoveStateTag(TAG_State_Invincible);
	}
}
