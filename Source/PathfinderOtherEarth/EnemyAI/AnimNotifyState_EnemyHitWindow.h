// AnimNotifyState_EnemyHitWindow.h
// Add to an enemy attack montage (Notifies track → Add Notify State → Enemy Hit Window) and stretch it
// over the frames where the attack should hurt. Begin opens the hit window, every frame in between sweeps,
// End closes it. Does nothing on non-enemy meshes (e.g. the montage editor preview).
//
// Drop into: Source/PathfinderOtherEarth/EnemyAI/AnimNotifyState_EnemyHitWindow.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_EnemyHitWindow.generated.h"

UCLASS(meta = (DisplayName = "Enemy Hit Window"))
class PATHFINDEROTHEREARTH_API UAnimNotifyState_EnemyHitWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override { return TEXT("Enemy Hit Window"); }
};
