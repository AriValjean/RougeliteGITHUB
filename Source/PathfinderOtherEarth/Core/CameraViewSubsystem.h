// CameraViewSubsystem.h
// Try out different third-person camera views while playing, through console commands (listed in the .cpp).
//
// How it works: it moves the END of the player's existing camera arm (Spring Arm: Target Arm Length, Socket Offset,
// Target Offset) instead of the camera itself, so the arm's wall check covers the whole distance.
//
// Nothing changes until a command is used: the game starts on "Current", the setup made in BP_PlayerCharacter.
// The picked view lives on the Game Instance, so it survives portals and is forgotten when the game / PIE ends.
//
// Drop into: Source/PathfinderOtherEarth/Core/CameraViewSubsystem.h

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "CameraViewSubsystem.generated.h"

class APawn;
class APlayerController;
class UCameraComponent;
class USpringArmComponent;

/** One camera view, in the numbers a person tunes (cm and degrees). */
struct FCameraViewNumbers
{
	/** How far behind the character. */
	float Distance = 410.f;

	/** How far to the right of the character (0 = centered). Camera.Swap mirrors it. */
	float Side = 0.f;

	/** Height above the middle of the character's capsule. */
	float Height = 112.f;

	/** Horizontal field of view. */
	float FieldOfView = 90.f;

	/** How far the player can look up and down. 0 = keep the limit BP_PlayerCharacter sets. */
	float PitchLimit = 0.f;
};

UCLASS()
class PATHFINDEROTHEREARTH_API UCameraViewSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	/** Glides to a view by name (Current, Original, ROR2, Returnal, GodOfWar, EldenRing, Wide, High). False if there is no such view. */
	bool SetView(FName ViewName);

	/** Right shoulder <-> left shoulder. */
	void SwapShoulder();

	/** Changes one number of the view in use: Distance, Side, Height or FOV. False if the name is unknown. */
	bool SetNumber(const FString& NumberName, float Value);

	/** Shows the camera's real numbers right now (mouse wheel zoom included) on screen and in the log. */
	void PrintView() const;

	// USubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return bReady; }
	virtual ETickableTickType GetTickableTickType() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual TStatId GetStatId() const override;

private:
	/** The component values one view comes down to. */
	struct FRigValues
	{
		float ArmLength = 0.f;
		FVector SocketOffset = FVector::ZeroVector;
		FVector TargetOffset = FVector::ZeroVector;
		FVector CameraLocation = FVector::ZeroVector;
		float FieldOfView = 90.f;
	};

	/** Finds the local player's pawn, its camera arm and the camera on that arm. */
	bool FindRig(APlayerController*& OutController, APawn*& OutPawn, USpringArmComponent*& OutArm, UCameraComponent*& OutCamera) const;

	static FRigValues ReadRig(const USpringArmComponent& Arm, const UCameraComponent& Camera);
	static void WriteRig(const FRigValues& Values, USpringArmComponent& Arm, UCameraComponent& Camera);
	static FCameraViewNumbers ToNumbers(const FRigValues& Values, const USpringArmComponent& Arm);

	/** What the arm and camera should be set to for the view in use. */
	FRigValues GetTargetRig(const USpringArmComponent& Arm) const;

	/** Starts moving to the view in use (bInstant = jump there, used after a portal). */
	void ApplyView(bool bInstant);

	bool bReady = false;

	/** The view in use. While bUseOriginal is on ("Current"), the Blueprint's own values are used and Numbers is ignored. */
	FName CurrentView = TEXT("Current");
	FCameraViewNumbers Numbers;
	bool bUseOriginal = true;
	bool bLeftShoulder = false;

	/** The pawn the original values below were read from. A new level brings a new pawn, so they are read again. */
	TWeakObjectPtr<APawn> KnownPawn;
	FRigValues OriginalRig;
	float OriginalPitchMin = -40.f;
	float OriginalPitchMax = 40.f;

	/** The glide between two views. */
	bool bGliding = false;
	float GlideTime = 0.f;
	FRigValues GlideStart;
};
