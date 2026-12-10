// AnimNotifyState_Invincible.h
// "Invincible Window": place it on a montage's Notifies track to make the character invincible
// (State.Invincible on its Skill Component) only between the window's start and end.
// Used for dodge i-frames: untick Invincible During Dash on the dash Blueprint, then place this window
// over the part of the dodge that should avoid damage. The tag is always removed when the window ends,
// including when the montage is interrupted.
//
// Drop into: Source/PathfinderOtherEarth/Skills/AnimNotifyState_Invincible.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_Invincible.generated.h"

UCLASS(meta = (DisplayName = "Invincible Window"))
class PATHFINDEROTHEREARTH_API UAnimNotifyState_Invincible : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UAnimNotifyState_Invincible();

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;
};
