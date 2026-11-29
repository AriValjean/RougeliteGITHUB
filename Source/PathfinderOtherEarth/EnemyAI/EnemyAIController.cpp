// EnemyAIController.cpp

#include "EnemyAI/EnemyAIController.h"
#include "Components/StateTreeAIComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogEnemyAI, Log, All);

AEnemyAIController::AEnemyAIController()
{
	StateTreeAI = CreateDefaultSubobject<UStateTreeAIComponent>(TEXT("StateTreeAI"));

	// Register the StateTree as this controller's "brain", so engine code (and the Status Effect
	// component's stun pause) that calls Get Brain Component -> Pause / Resume Logic reaches it.
	BrainComponent = StateTreeAI;

	// We start the tree ourselves in OnPossess, once there is a pawn to drive.
	StateTreeAI->SetStartLogicAutomatically(false);
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (bTargetPlayerOnPossess)
	{
		SetAttackTarget(UGameplayStatics::GetPlayerCharacter(this, 0));
	}

	if (StateTreeAI)
	{
		StateTreeAI->StartLogic();
	}
	else
	{
		UE_LOG(LogEnemyAI, Warning, TEXT("%s: no StateTree AI component, %s will stand still."), *GetName(), *GetNameSafe(InPawn));
	}
}

void AEnemyAIController::OnUnPossess()
{
	// Dead or destroyed enemy: stop thinking before the pawn goes away.
	if (StateTreeAI)
	{
		StateTreeAI->StopLogic(TEXT("Unpossessed"));
	}

	Super::OnUnPossess();
}

AActor* AEnemyAIController::GetAttackTarget() const
{
	// Taunt overrides the normal target without touching it, so the old target comes back when taunt ends.
	if (const UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(GetPawn()))
	{
		if (AActor* Taunter = Status->GetTauntTarget())
		{
			return Taunter;
		}
	}
	if (AActor* Target = AttackTarget.Get())
	{
		return Target;
	}

	// No target yet: enemies placed in the level are possessed before the player's pawn exists,
	// so look the player up again now (also covers the player pawn being replaced).
	if (bTargetPlayerOnPossess)
	{
		return UGameplayStatics::GetPlayerCharacter(this, 0);
	}
	return nullptr;
}

void AEnemyAIController::SetAttackTarget(AActor* NewTarget)
{
	if (AttackTarget.Get() == NewTarget)
	{
		return;
	}

	AttackTarget = NewTarget;
	OnAttackTargetChanged.Broadcast(NewTarget);
}
