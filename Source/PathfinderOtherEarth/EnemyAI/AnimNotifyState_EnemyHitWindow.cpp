// AnimNotifyState_EnemyHitWindow.cpp

#include "EnemyAI/AnimNotifyState_EnemyHitWindow.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"

namespace
{
	AEnemyCharacterBase* GetEnemy(const USkeletalMeshComponent* MeshComp)
	{
		return MeshComp ? Cast<AEnemyCharacterBase>(MeshComp->GetOwner()) : nullptr;
	}
}

void UAnimNotifyState_EnemyHitWindow::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	if (AEnemyCharacterBase* Enemy = GetEnemy(MeshComp))
	{
		Enemy->BeginHitWindow();
	}
}

void UAnimNotifyState_EnemyHitWindow::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);
	if (AEnemyCharacterBase* Enemy = GetEnemy(MeshComp))
	{
		Enemy->TickHitWindow();
	}
}

void UAnimNotifyState_EnemyHitWindow::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	if (AEnemyCharacterBase* Enemy = GetEnemy(MeshComp))
	{
		Enemy->EndHitWindow();
	}
}
