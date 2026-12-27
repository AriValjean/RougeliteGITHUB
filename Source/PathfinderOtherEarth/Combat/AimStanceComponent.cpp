// AimStanceComponent.cpp

#include "Combat/AimStanceComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "TimerManager.h"

UAimStanceComponent::UAimStanceComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // only during a fast turn
}

void UAimStanceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HoldTimer);
	}
	StopFastTurn();
	Super::EndPlay(EndPlayReason);
}

UCharacterMovementComponent* UAimStanceComponent::GetMovement() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	return Character ? Character->GetCharacterMovement() : nullptr;
}

void UAimStanceComponent::BeginAimStance()
{
	UCharacterMovementComponent* Movement = GetMovement();
	UWorld* World = GetWorld();
	if (!Movement || !World)
	{
		return;
	}

	if (!bInAimStance)
	{
		// Orient Rotation To Movement already off = a skill (Sniper's Nest, hold-to-aim) controls the facing and puts it
		// back itself. Taking over here would end that skill's facing when Hold Time runs out.
		if (!Movement->bOrientRotationToMovement)
		{
			return;
		}
		Movement->bOrientRotationToMovement = false;
		Movement->bUseControllerDesiredRotation = true;
		bInAimStance = true;
	}

	World->GetTimerManager().SetTimer(HoldTimer, this, &UAimStanceComponent::EndAimStance, FMath::Max(0.1f, HoldTime), false);

	if (GetDegreesFromAim() >= FastTurnAngle)
	{
		StartFastTurn();
	}
}

float UAimStanceComponent::GetDegreesFromAim() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn && Pawn->GetController()
		? FMath::Abs(FMath::FindDeltaAngleDegrees(Pawn->GetActorRotation().Yaw, Pawn->GetControlRotation().Yaw))
		: 0.f;
}

void UAimStanceComponent::StartFastTurn()
{
	UCharacterMovementComponent* Movement = GetMovement();
	if (bFastTurning || !Movement)
	{
		return;
	}
	bFastTurning = true;
	NormalTurnRate = Movement->RotationRate.Yaw;
	Movement->RotationRate.Yaw = FastTurnRate;
	SetComponentTickEnabled(true);
}

void UAimStanceComponent::StopFastTurn()
{
	if (!bFastTurning)
	{
		return;
	}
	bFastTurning = false;
	if (UCharacterMovementComponent* Movement = GetMovement())
	{
		Movement->RotationRate.Yaw = NormalTurnRate;
	}
	SetComponentTickEnabled(false);
}

void UAimStanceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (GetDegreesFromAim() < 5.f)
	{
		StopFastTurn();
	}
}

void UAimStanceComponent::EndAimStance()
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HoldTimer);
	}
	if (!bInAimStance)
	{
		return;
	}
	bInAimStance = false;
	StopFastTurn();

	if (UCharacterMovementComponent* Movement = GetMovement())
	{
		Movement->bUseControllerDesiredRotation = false;
		Movement->bOrientRotationToMovement = true;
	}
}
