// AnimNotifyState_CancelWindow.h
// "Cancel Window" notify state for montages (dash, attack recoveries, etc.).
//
// Place it over the part of a montage that is only recovery / follow-through.
// While the window is active, any movement input stops the montage with a short
// blend, so the player gets control back instead of waiting for the animation
// to finish. If there's no input, the montage simply plays out.
//
// Industry-standard "recovery cancel" pattern: the animation keeps its full
// look when the player does nothing, but never locks the player in place.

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

	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime,
		const FAnimNotifyEventReference& EventReference) override;

	/** Stop the montage as soon as the player gives movement input inside this window. */
	UPROPERTY(EditAnywhere, Category = "Cancel Window")
	bool bCancelOnMovementInput = true;

	/** Blend time back to locomotion when the montage is cancelled (seconds). */
	UPROPERTY(EditAnywhere, Category = "Cancel Window", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BlendOutTime = 0.2f;

	/** How strong the movement input must be to count (0-1). Filters out stick drift. */
	UPROPERTY(EditAnywhere, Category = "Cancel Window", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinInputSize = 0.1f;
};
