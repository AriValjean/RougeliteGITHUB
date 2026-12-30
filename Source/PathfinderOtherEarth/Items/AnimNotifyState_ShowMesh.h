// AnimNotifyState_ShowMesh.h
// "Show Mesh" notify state: while the bar lasts, a model is shown in a hand (or on any bone or socket) of the character.
// For things that only exist during an animation, like the Assassin's throwing knife between the hip and the throw. End the bar where
// the Release Shot notify is, so the model in the hand turns into the projectile.
// It also disappears when the animation is cut short (dash, stagger). Looks only: no collision, no damage. Shows in the montage editor too.
//
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotifyState_ShowMesh.h

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_ShowMesh.generated.h"

class UStaticMesh;

UCLASS(meta = (DisplayName = "Show Mesh"))
class PATHFINDEROTHEREARTH_API UAnimNotifyState_ShowMesh : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UAnimNotifyState_ShowMesh();

	virtual FString GetNotifyName_Implementation() const override;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	/** The model to show. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Show Mesh")
	TObjectPtr<UStaticMesh> Mesh;

	/** Bone or socket it is attached to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Show Mesh")
	FName SocketName = TEXT("hand_r");

	/** Where it sits, seen from that bone or socket. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Show Mesh")
	FVector LocationOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Show Mesh")
	FRotator RotationOffset = FRotator::ZeroRotator;

private:
	/** Marks the components this bar made. The notify object is shared by everyone who plays the animation, so it can't remember them itself. */
	FName GetComponentTag() const;
};
