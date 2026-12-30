// AnimNotifyState_ShowMesh.cpp
// Drop into: Source/PathfinderOtherEarth/Items/AnimNotifyState_ShowMesh.cpp

#include "Items/AnimNotifyState_ShowMesh.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

UAnimNotifyState_ShowMesh::UAnimNotifyState_ShowMesh()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(200, 120, 220); // purple bar in the montage timeline
#endif
}

FString UAnimNotifyState_ShowMesh::GetNotifyName_Implementation() const
{
	return TEXT("Show Mesh");
}

FName UAnimNotifyState_ShowMesh::GetComponentTag() const
{
	return FName(*GetPathName());
}

void UAnimNotifyState_ShowMesh::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (!MeshComp || !MeshComp->GetWorld() || !Mesh)
	{
		return;
	}
	UStaticMeshComponent* Shown = NewObject<UStaticMeshComponent>(MeshComp, NAME_None, RF_Transient);
	Shown->SetMobility(EComponentMobility::Movable);
	Shown->SetStaticMesh(Mesh);
	Shown->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shown->SetGenerateOverlapEvents(false);
	Shown->SetCanEverAffectNavigation(false);
	Shown->SetRelativeLocationAndRotation(LocationOffset, RotationOffset);
	Shown->ComponentTags.Add(GetComponentTag());
	Shown->SetupAttachment(MeshComp, SocketName);
	Shown->RegisterComponentWithWorld(MeshComp->GetWorld());
}

void UAnimNotifyState_ShowMesh::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	if (MeshComp)
	{
		// Only the oldest one: if the same animation started over, the new one's model is already there and stays.
		const FName Tag = GetComponentTag();
		const TArray<TObjectPtr<USceneComponent>> Children = MeshComp->GetAttachChildren(); // a copy: destroying changes the list
		for (USceneComponent* Child : Children)
		{
			if (Child && Child->ComponentHasTag(Tag))
			{
				Child->DestroyComponent();
				break;
			}
		}
	}

	Super::NotifyEnd(MeshComp, Animation, EventReference);
}
