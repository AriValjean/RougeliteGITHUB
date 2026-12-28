// PlayerAnimInstance.cpp

#include "Core/PlayerAnimInstance.h"
#include "Core/ClassLayersAnimInstance.h"
#include "Combat/AimStanceComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

void UPlayerAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	OwnerCharacter = Cast<ACharacter>(GetOwningActor());
	bHasFeetYaw = false;
	bTurnInPlace = false;
	LowerBodyYaw = 0.f;
	StandingLegs = 0.f;
	StandingAlpha = 0.f;
}

void UPlayerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const ACharacter* Character = OwnerCharacter.Get();
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement) // also the Anim Blueprint editor's preview
	{
		LowerBodyYaw = 0.f;
		bTurnInPlace = false;
		StandingLegs = 0.f;
		return;
	}

	const float ActorYaw = Character->GetActorRotation().Yaw;
	if (!bHasFeetYaw)
	{
		FeetYaw = LastActorYaw = ActorYaw;
		bHasFeetYaw = true;
	}
	const float ActorYawDelta = FMath::FindDeltaAngleDegrees(LastActorYaw, ActorYaw);
	LastActorYaw = ActorYaw;

	const bool bStanding = Movement->IsMovingOnGround()
		&& Character->GetVelocity().SizeSquared2D() < FMath::Square(10.f)
		&& Movement->GetCurrentAcceleration().IsNearlyZero();

	const float StanceWeight = GetStanceWeight();
	StandingAlpha = FMath::FInterpTo(StandingAlpha, bStanding ? 1.f : 0.f, DeltaSeconds, StanceLegsSpeed);
	StandingLegs = StandingAlpha * StanceWeight;

	const UAimStanceComponent* AimStance = Character->FindComponentByClass<UAimStanceComponent>();
	const bool bFastTurn = AimStance && AimStance->IsFastTurning();

	if (!bStanding || bFastTurn || StanceWeight > 0.01f || IsSlotActive(FullBodySlot))
	{
		// The legs belong to running / falling / the montage, or spin with the body: put them straight, quickly but not in one frame.
		bTurnInPlace = false;
		const float Twist = FMath::FindDeltaAngleDegrees(FeetYaw, ActorYaw) - ActorYawDelta;
		FeetYaw = FRotator::NormalizeAxis(ActorYaw - FMath::FInterpTo(Twist, 0.f, DeltaSeconds, StraightenSpeed));
	}
	else
	{
		const bool bFacingAim = Movement->bUseControllerDesiredRotation && Character->GetController();

		// Not aiming: anything else that turns the character takes the feet along.
		if (!bFacingAim)
		{
			FeetYaw += ActorYawDelta;
			TurnStartYaw += ActorYawDelta;
		}

		if (!bTurnInPlace)
		{
			// While aiming, measure to the camera: the character still has to catch up after a flick, and the size of
			// the turn picks the clip.
			const float TargetYaw = bFacingAim ? Character->GetControlRotation().Yaw : ActorYaw;
			const float ToTarget = FMath::FindDeltaAngleDegrees(FeetYaw, TargetYaw);
			if (FMath::Abs(ToTarget) >= (bFacingAim ? TurnAngle : FMath::Max(1.f, SettleAngle)))
			{
				StartTurn(ToTarget);
			}
			else if (!bFacingAim)
			{
				FeetYaw += FMath::FInterpTo(0.f, ToTarget, DeltaSeconds, StraightenSpeed);
			}
		}

		if (bTurnInPlace)
		{
			AdvanceTurn(DeltaSeconds);
		}

		// The waist can only twist so far.
		const float Twist = FMath::FindDeltaAngleDegrees(FeetYaw, ActorYaw);
		FeetYaw = FRotator::NormalizeAxis(ActorYaw - FMath::Clamp(Twist, -MaxTwist, MaxTwist));
	}

	LowerBodyYaw = FMath::FindDeltaAngleDegrees(ActorYaw, FeetYaw);
}

float UPlayerAnimInstance::GetStanceWeight() const
{
	float Weight = 0.f;
	for (const FAnimMontageInstance* Instance : MontageInstances)
	{
		if (!Instance || !Instance->Montage)
		{
			continue;
		}
		for (const auto& Data : Instance->Montage->GetMetaData())
		{
			if (Data && Data->IsA<UAnimMetaData_FullBodyStance>())
			{
				Weight += Instance->GetWeight(); // two at once while one blends into the next (throw to yank)
				break;
			}
		}
	}
	return FMath::Clamp(Weight, 0.f, 1.f);
}

void UPlayerAnimInstance::StartTurn(float DegreesToTurn)
{
	const bool bRight = DegreesToTurn > 0.f;
	const bool bBig = FMath::Abs(DegreesToTurn) >= BigTurnAngle;
	UAnimSequence* Clip = PickTurnClip(bRight, bBig);
	if (!Clip)
	{
		return; // no clip set: the feet stay planted and Max Twist pulls them along
	}

	TurnClip = Clip;
	TurnClipTime = 0.f;
	TurnStartYaw = FeetYaw;
	TurnDegrees = DegreesToTurn;
	TurnPlayRate = Clip->GetPlayLength() / FMath::Max(0.1f, bBig ? TurnTime180 : TurnTime90);
	bTurnInPlace = true;
}

UAnimSequence* UPlayerAnimInstance::PickTurnClip(bool bRight, bool bBig) const
{
	const UClassLayersAnimInstance* Layers = Cast<UClassLayersAnimInstance>(
		GetLinkedAnimLayerInstanceByClass(UClassLayersAnimInstance::StaticClass(), /*bCheckForChildClass*/ true));
	if (Layers)
	{
		const FTurnInPlaceClips& Set = Layers->TurnClips;
		if (UAnimSequence* Clip = bBig ? (bRight ? Set.Right180.Get() : Set.Left180.Get()) : (bRight ? Set.Right90.Get() : Set.Left90.Get()))
		{
			return Clip;
		}
	}
	return bBig ? (bRight ? TurnRight180.Get() : TurnLeft180.Get()) : (bRight ? TurnRight90.Get() : TurnLeft90.Get());
}

void UPlayerAnimInstance::AdvanceTurn(float DeltaSeconds)
{
	const float Length = TurnClip ? TurnClip->GetPlayLength() : 0.f;
	TurnClipTime = FMath::Min(TurnClipTime + DeltaSeconds * TurnPlayRate, Length);

	const bool bDone = TurnClipTime >= Length - KINDA_SMALL_NUMBER;
	FeetYaw = FRotator::NormalizeAxis(TurnStartYaw + TurnDegrees * (bDone ? 1.f : GetTurnFraction(TurnClipTime)));
	if (bDone)
	{
		bTurnInPlace = false;
	}
}

float UPlayerAnimInstance::GetTurnFraction(float Time) const
{
	const float Length = TurnClip ? TurnClip->GetPlayLength() : 0.f;
	if (Length <= 0.f)
	{
		return 1.f;
	}

	// Absolute values: a full 180 can read as +180 or -180.
	FAnimExtractContext Context;
	const float Total = FMath::Abs(TurnClip->ExtractRootMotionFromRange(0.0, Length, Context).Rotator().Yaw);
	if (Total < 5.f)
	{
		return FMath::SmoothStep(0.f, Length, Time); // the clip's root doesn't turn: an even turn instead
	}
	const float Done = FMath::Abs(TurnClip->ExtractRootMotionFromRange(0.0, Time, Context).Rotator().Yaw);
	return FMath::Clamp(Done / Total, 0.f, 1.f);
}
