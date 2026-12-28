// PlayerAnimInstance.h
// C++ parent of ABP_PlayerCharacter. Turn in place: while the player stands still and aims, the character turns with the
// camera but the FEET stay planted. The waist takes up the difference, and past Turn Angle the feet step around.
//
// How: this remembers which way the feet point in the world and gives the Anim Graph the difference (Lower Body Yaw).
// The graph turns only the legs by it (Rotate Root Bone on the Base Pose of the upper / lower body blend), so the upper body
// keeps facing the aim. Same idea as the root yaw offset in Epic's Lyra sample.
// The feet turn exactly as fast as the turn clip's own root turns, so they don't slide.
//
// It works for anything that faces the camera (shooting, hold-to-aim skills, Sniper's Nest), because it looks at the movement
// component and not at who turned the facing on. Moving, falling and full-body montages (melee, dodge) put the legs straight.
// A fast turn (Combat/AimStanceComponent: a shot at something behind the player) spins the legs along with the body.
//
// Full-body stance: a shot can bring legs of its own (the Dark Knight lunges into his chain throw). It still plays on the
// UpperBody slot, so the player can shoot while running; only while standing still the graph also takes the legs from it
// (Standing Legs). Mark such a montage with the "Full Body Stance" metadata.
//
// Turn clips: each class has its own, in its idle's stance (Core/ClassLayersAnimInstance). Root motion clips with Force Root
// Lock ON. Only the legs play them.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMetaData.h"
#include "PlayerAnimInstance.generated.h"

class ACharacter;
class UAnimSequence;

/** Marks an UpperBody montage whose legs should be used too while the player stands still (Asset Details > Meta Data). */
UCLASS(meta = (DisplayName = "Full Body Stance"))
class PATHFINDEROTHEREARTH_API UAnimMetaData_FullBodyStance : public UAnimMetaData
{
	GENERATED_BODY()
};

UCLASS()
class PATHFINDEROTHEREARTH_API UPlayerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	// ---- For the Anim Graph ----

	/** Yaw for the legs' Rotate Root Bone node. 0 = legs face the same way as the character. */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Turn In Place")
	float LowerBodyYaw = 0.f;

	/** The feet are stepping around: play Turn Clip on the legs. */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Turn In Place")
	bool bTurnInPlace = false;

	/** The clip being played. Stays set after the turn, so it can blend out. */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Turn In Place")
	TObjectPtr<UAnimSequence> TurnClip;

	/** Position in Turn Clip, in seconds (the Sequence Evaluator's Explicit Time). */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Turn In Place")
	float TurnClipTime = 0.f;

	/** 0 to 1: how much the legs follow the UpperBody slot's montage (Full Body Stance montages, standing still). */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Full Body Stance")
	float StandingLegs = 0.f;

	// ---- Clips (only used when the class's layers have none) ----

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place|Clips")
	TObjectPtr<UAnimSequence> TurnLeft90;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place|Clips")
	TObjectPtr<UAnimSequence> TurnRight90;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place|Clips")
	TObjectPtr<UAnimSequence> TurnLeft180;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place|Clips")
	TObjectPtr<UAnimSequence> TurnRight180;

	// ---- Tuning ----

	/** The feet stay planted until the aim is this far from where they point. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place|Tuning", meta = (ClampMin = "10", ClampMax = "90", Units = "deg"))
	float TurnAngle = 60.f;

	/** From this angle on (fast camera flicks) the 180 clip plays instead of the 90 one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place|Tuning", meta = (ClampMin = "90", ClampMax = "180", Units = "deg"))
	float BigTurnAngle = 130.f;

	/** The most the waist can twist. Beyond it the feet are pulled along. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place|Tuning", meta = (ClampMin = "60", ClampMax = "120", Units = "deg"))
	float MaxTwist = 95.f;

	/** Seconds a 90 step takes (the clip is sped up or slowed down to fit). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place|Tuning", meta = (ClampMin = "0.1", Units = "s"))
	float TurnTime90 = 0.45f;

	/** Seconds a 180 step takes. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place|Tuning", meta = (ClampMin = "0.1", Units = "s"))
	float TurnTime180 = 0.6f;

	/** How fast the legs straighten when the player starts to move, falls or plays a full-body montage. Higher = faster. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place|Tuning", meta = (ClampMin = "1"))
	float StraightenSpeed = 14.f;

	/** When the aim ends with the feet at least this far off, they step the rest of the way. Below it they just ease in. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place|Tuning", meta = (ClampMin = "0", ClampMax = "60", Units = "deg"))
	float SettleAngle = 20.f;

	/** How fast the legs leave a Full Body Stance when the player starts to move, and join it when they stop. Higher = faster. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Full Body Stance", meta = (ClampMin = "1"))
	float StanceLegsSpeed = 14.f;

	/** Slot of the full-body montages (melee, dodge, knockdown). While one plays the legs belong to it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Turn In Place|Tuning")
	FName FullBodySlot = TEXT("DefaultSlot");

private:
	/** 0 to 1: how far Full Body Stance montages are blended in right now. */
	float GetStanceWeight() const;

	void StartTurn(float DegreesToTurn);

	/** The class's clip for this turn, else the one set here. */
	UAnimSequence* PickTurnClip(bool bRight, bool bBig) const;
	void AdvanceTurn(float DeltaSeconds);

	/** 0 to 1: how much of the clip's own turn is done at Time. */
	float GetTurnFraction(float Time) const;

	TWeakObjectPtr<ACharacter> OwnerCharacter;

	/** World yaw the feet point at. */
	float FeetYaw = 0.f;
	float LastActorYaw = 0.f;
	bool bHasFeetYaw = false;

	/** 1 while standing still, eased. */
	float StandingAlpha = 0.f;

	float TurnStartYaw = 0.f;
	float TurnDegrees = 0.f;
	float TurnPlayRate = 1.f;
};
