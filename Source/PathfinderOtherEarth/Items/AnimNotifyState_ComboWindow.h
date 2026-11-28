// AnimNotifyState_ComboWindow.h
// "Combo Window" notify state for melee swing montages. Drag it onto each swing montage's Notifies track
// over the part where the NEXT swing is allowed to start (usually right after the hit lands, through the
// follow-through). Clicking inside it (or having clicked earlier in the swing) chains the next swing.
// No click by the end of it: the swing finishes and the combo resets to swing 1.
// Because it lives in the montage, it speeds up with attack speed automatically.
//
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotifyState_ComboWindow.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_ComboWindow.generated.h"

UCLASS(meta = (DisplayName = "Combo Window"))
class PATHFINDEROTHEREARTH_API UAnimNotifyState_ComboWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override { return TEXT("Combo Window"); }
};
