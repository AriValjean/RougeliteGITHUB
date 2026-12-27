// AimStanceComponent.h
// The aiming stance: while it is on, the player faces the camera (and strafes) instead of facing where they walk.
// Every shot calls Begin Aim Stance; the stance ends by itself Hold Time after the last one. Sprinting, jumping, melee
// and dashing call End Aim Stance to leave it right away.
//
// FAST TURN: a shot at something the player isn't facing spins the whole body around to it (Fast Turn Rate) before the shot
// leaves (Items/WeaponBase waits for it), like Returnal. Small camera moves keep the movement component's own Rotation Rate.
//
// Add it to BP_PlayerCharacter. It only decides WHERE THE CHARACTER FACES. How the feet follow (standing still, then
// stepping around) is Core/PlayerAnimInstance.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "AimStanceComponent.generated.h"

class UCharacterMovementComponent;

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent, DisplayName = "Aim Stance"))
class PATHFINDEROTHEREARTH_API UAimStanceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAimStanceComponent();

	/** Face the camera. Call it on every shot: each call restarts Hold Time. Does nothing while a skill already controls the facing. */
	UFUNCTION(BlueprintCallable, Category = "Aim Stance")
	void BeginAimStance();

	/** Back to facing where the player walks. Safe to call when the stance is off. */
	UFUNCTION(BlueprintCallable, Category = "Aim Stance")
	void EndAimStance();

	UFUNCTION(BlueprintPure, Category = "Aim Stance")
	bool IsInAimStance() const { return bInAimStance; }

	/** The body is spinning around to a shot it wasn't facing. The feet go along instead of staying planted. */
	UFUNCTION(BlueprintPure, Category = "Aim Stance")
	bool IsFastTurning() const { return bFastTurning; }

	/** Seconds the player keeps facing the camera after the last shot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Stance", meta = (ClampMin = "0.1", Units = "s"))
	float HoldTime = 1.1f;

	/** A shot fired with the body at least this far from the aim starts a fast turn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Stance|Fast Turn", meta = (ClampMin = "10", ClampMax = "180", Units = "deg"))
	float FastTurnAngle = 45.f;

	/** How fast the body spins during a fast turn. 1800 = a 180 in 0.1 s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Stance|Fast Turn", meta = (ClampMin = "360"))
	float FastTurnRate = 1800.f;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UCharacterMovementComponent* GetMovement() const;

	/** Degrees between where the body faces and where the camera looks (0 to 180). */
	float GetDegreesFromAim() const;
	void StartFastTurn();
	void StopFastTurn();

	bool bInAimStance = false;
	bool bFastTurning = false;
	float NormalTurnRate = 0.f;
	FTimerHandle HoldTimer;
};
