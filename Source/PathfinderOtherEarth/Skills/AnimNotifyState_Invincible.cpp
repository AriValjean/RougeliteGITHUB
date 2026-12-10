// AnimNotifyState_Invincible.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/AnimNotifyState_Invincible.cpp

#include "Skills/AnimNotifyState_Invincible.h"
#include "Skills/SkillComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"

namespace
{
	// The Skill Component on whoever plays the montage (null in the montage editor preview).
	USkillComponent* FindSkillComponent(const USkeletalMeshComponent* MeshComp)
	{
		const AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
		return Owner ? Owner->FindComponentByClass<USkillComponent>() : nullptr;
	}
}

UAnimNotifyState_Invincible::UAnimNotifyState_Invincible()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(80, 200, 255);
#endif
}

void UAnimNotifyState_Invincible::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (USkillComponent* Skills = FindSkillComponent(MeshComp))
	{
		Skills->AddStateTag(TAG_State_Invincible);
	}
}

void UAnimNotifyState_Invincible::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	if (USkillComponent* Skills = FindSkillComponent(MeshComp))
	{
		Skills->RemoveStateTag(TAG_State_Invincible);
	}

	Super::NotifyEnd(MeshComp, Animation, EventReference);
}

FString UAnimNotifyState_Invincible::GetNotifyName_Implementation() const
{
	return TEXT("Invincible");
}
