// EnemyStateTreeTasks.cpp
// Drop into: Source/PathfinderOtherEarth/EnemyAI/EnemyStateTreeTasks.cpp
//
// "No target" is normal while the player is stealthed (Veil Step): Get Attack Target returns None, Chase fails
// into Idle and tries again after Idle's delay. Those cases log at Verbose so they don't flood the Output Log
// (see them with: Log LogEnemyTasks Verbose).

#include "EnemyAI/EnemyStateTreeTasks.h"
#include "EnemyAI/EnemyAIController.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "StateTreeExecutionContext.h"
#include "Navigation/PathFollowingComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogEnemyTasks, Log, All);

namespace
{
	AEnemyAIController* GetEnemyAI(AAIController* Controller)
	{
		return Cast<AEnemyAIController>(Controller);
	}

	AEnemyCharacterBase* GetEnemy(const AAIController* Controller)
	{
		return Controller ? Cast<AEnemyCharacterBase>(Controller->GetPawn()) : nullptr;
	}
}

// ======================================================================
// Chase Target
// ======================================================================

EStateTreeRunStatus FEnemyChaseTargetTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AEnemyAIController* AI = GetEnemyAI(Data.AIController);
	AActor* Target = AI ? AI->GetAttackTarget() : nullptr;
	if (!AI)
	{
		UE_LOG(LogEnemyTasks, Warning, TEXT("Chase failed: controller '%s' is not an Enemy AI Controller (is the AIController context bound?)."), *GetNameSafe(Data.AIController));
		return EStateTreeRunStatus::Failed;
	}
	if (!GetEnemy(AI))
	{
		UE_LOG(LogEnemyTasks, Warning, TEXT("Chase failed: pawn '%s' is not an Enemy Character Base."), *GetNameSafe(AI->GetPawn()));
		return EStateTreeRunStatus::Failed;
	}
	if (!Target)
	{
		// Normal while the player is stealthed: stand down (Idle) and look again shortly.
		AI->ClearFocus(EAIFocusPriority::Gameplay);
		UE_LOG(LogEnemyTasks, Verbose, TEXT("Chase: %s has no attack target (player stealthed or not spawned yet)."), *GetNameSafe(AI->GetPawn()));
		return EStateTreeRunStatus::Failed;
	}

	AI->SetFocus(Target);
	AI->MoveToActor(Target, Data.AcceptanceRadius);
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FEnemyChaseTargetTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AEnemyAIController* AI = GetEnemyAI(Data.AIController);
	AEnemyCharacterBase* Enemy = GetEnemy(AI);
	AActor* Target = AI ? AI->GetAttackTarget() : nullptr;
	if (!Enemy || Enemy->IsDead())
	{
		UE_LOG(LogEnemyTasks, Warning, TEXT("Chase stopped on %s: %s."), *GetNameSafe(Enemy),
			!Enemy ? TEXT("no enemy pawn") : TEXT("enemy is dead"));
		return EStateTreeRunStatus::Failed;
	}
	if (!Target)
	{
		// Lost the target (player went into stealth): stop and stop staring at where they were.
		AI->StopMovement();
		AI->ClearFocus(EAIFocusPriority::Gameplay);
		UE_LOG(LogEnemyTasks, Verbose, TEXT("Chase stopped on %s: lost its target."), *GetNameSafe(Enemy));
		return EStateTreeRunStatus::Failed;
	}

	// Target changed mid-chase (taunt started / ended): re-aim.
	if (AI->GetFocusActor() != Target)
	{
		AI->SetFocus(Target);
		AI->MoveToActor(Target, Data.AcceptanceRadius);
	}

	// An attack is ready and in range: hand over to the Attack state.
	if (Enemy->ChooseAttack(Target) != INDEX_NONE)
	{
		return EStateTreeRunStatus::Succeeded;
	}

	// Path finished or was dropped (e.g. after a stun) but we still can't attack: keep closing in.
	if (AI->GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		AI->MoveToActor(Target, Data.AcceptanceRadius);
	}
	return EStateTreeRunStatus::Running;
}

void FEnemyChaseTargetTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (AAIController* AI = Data.AIController)
	{
		// Stop running but keep facing the target for the attack wind-up.
		AI->StopMovement();
	}
}

// ======================================================================
// Attack
// ======================================================================

EStateTreeRunStatus FEnemyAttackTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AEnemyAIController* AI = GetEnemyAI(Data.AIController);
	AEnemyCharacterBase* Enemy = GetEnemy(AI);
	AActor* Target = AI ? AI->GetAttackTarget() : nullptr;
	if (!Enemy)
	{
		UE_LOG(LogEnemyTasks, Warning, TEXT("Attack failed: no enemy pawn."));
		return EStateTreeRunStatus::Failed;
	}
	if (!Target)
	{
		UE_LOG(LogEnemyTasks, Verbose, TEXT("Attack skipped on %s: no target (player stealthed)."), *Enemy->GetName());
		return EStateTreeRunStatus::Failed;
	}

	const int32 AttackIndex = Enemy->ChooseAttack(Target);
	if (AttackIndex == INDEX_NONE)
	{
		UE_LOG(LogEnemyTasks, Warning, TEXT("Attack failed on %s: no attack ready and in range."), *Enemy->GetName());
		return EStateTreeRunStatus::Failed;
	}
	if (!Enemy->StartAttack(AttackIndex))
	{
		UE_LOG(LogEnemyTasks, Warning, TEXT("Attack failed on %s: attack %d couldn't start (see LogEnemy)."), *Enemy->GetName(), AttackIndex);
		return EStateTreeRunStatus::Failed;
	}
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FEnemyAttackTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AEnemyAIController* AI = GetEnemyAI(Data.AIController);
	AEnemyCharacterBase* Enemy = GetEnemy(AI);
	if (!Enemy)
	{
		return EStateTreeRunStatus::Failed;
	}

	// Target vanished mid-swing (player went into stealth): cancel the attack, like a stun would.
	if (Enemy->IsAttacking() && AI && !AI->GetAttackTarget())
	{
		Enemy->StopAnimMontage();
		AI->ClearFocus(EAIFocusPriority::Gameplay);
		return EStateTreeRunStatus::Succeeded;
	}

	// Montage ended (normally or interrupted by stun / stagger) -> done.
	return Enemy->IsAttacking() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
}
