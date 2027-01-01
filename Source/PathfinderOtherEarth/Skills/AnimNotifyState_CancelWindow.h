// AnimNotifyState_CancelWindow.h
// "Cancel Window" notify state for montages (dash, attack recoveries, etc.).
//
// Place it over the part of a montage that is only recovery / follow-through. While it is active:
//   - Cancel On Movement Input: any movement input stops the montage with a short blend, so the player gets
//     control back instead of waiting for the animation to finish. No input = the montage plays out.
//   - Allow Attacks: M1 / M2 may start inside the window (Input Buffer component), e.g. attack straight out
//     of a dash's recovery. A press made a little earlier is buffered and fires the moment the window opens.
//   - Allow Dash: the dash may start inside the window (only matters while dashing, or when the Input Buffer's
//     Dash Cancels Attacks is unticked).
//
// Industry-standard "recovery cancel" pattern: the animation keeps its full look when the player does
// nothing, but never locks the player in place.
//
// Drop into: Source/PathfinderOtherEarth/Skills/AnimNotifyState_CancelWindow.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_CancelWindow.generated.h"

UCLASS(meta = (DisplayName = "Cancel Window"))
class PATHFINDEROTHEREARTH_API UAnimNotifyState_CancelWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UAnimNotifyState_CancelWindow();

	virtual FString GetNotifyName_Implementation() const override;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime,
		const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	/** Stop the montage as soon as the player gives movement input inside this window. */
	UPROPERTY(EditAnywhere, Category = "Cancel Window")
	bool bCancelOnMovementInput = true;

	/** M1 / M2 may start inside this window (and a slightly early press fires the moment it opens). */
	UPROPERTY(EditAnywhere, Category = "Cancel Window")
	bool bAllowAttacks = true;

	/** The dash may start inside this window. */
	UPROPERTY(EditAnywhere, Category = "Cancel Window")
	bool bAllowDash = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cancel Window")
	bool bAllowSkills = true;

	/** Blend time back to locomotion when the montage is cancelled (seconds). */
	UPROPERTY(EditAnywhere, Category = "Cancel Window", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BlendOutTime = 0.2f;

	/** How strong the movement input must be to count (0-1). Filters out stick drift. */
	UPROPERTY(EditAnywhere, Category = "Cancel Window", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinInputSize = 0.1f;
};
