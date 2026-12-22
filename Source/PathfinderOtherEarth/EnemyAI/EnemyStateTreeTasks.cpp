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
#include "NavigationSystem.h"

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

	/** How far one back-away step goes, and how often a new spot may be picked. */
	constexpr float RetreatStep = 600.f;
	constexpr double RepositionInterval = 0.6;

	/** Best spot to back away to: walkable, farther from the target, preferably still with a view of it. */
	bool FindRetreatSpot(const AEnemyCharacterBase& Enemy, const AActor& Target, FVector& OutSpot)
	{
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Enemy.GetWorld());
		const FVector From = Enemy.GetActorLocation();
		const FVector TargetLocation = Target.GetActorLocation();
		FVector Away = (From - TargetLocation).GetSafeNormal2D();
		if (!Nav)
		{
			return false;
		}
		if (Away.IsNearlyZero())
		{
			Away = -Enemy.GetActorForwardVector();
		}

		// Straight back first, then more and more sideways, so a wall behind it makes it slip past instead of getting stuck.
		const float CurrentDistance = FVector::Dist2D(From, TargetLocation);
		float BestDistance = CurrentDistance + 50.f;
		bool bFound = false;
		for (const float Angle : { 0.f, 35.f, -35.f, 70.f, -70.f })
		{
			const FVector Wanted = From + Away.RotateAngleAxis(Angle, FVector::UpVector) * RetreatStep;
			FNavLocation OnNav;
			if (!Nav->ProjectPointToNavigation(Wanted, OnNav, FVector(150.f, 150.f, 300.f), &Enemy.GetNavAgentPropertiesRef()))
			{
				continue;
			}
			const float Distance = FVector::Dist2D(OnNav.Location, TargetLocation);
			if (Distance > BestDistance)
			{
				BestDistance = Distance;
				OutSpot = OnNav.Location;
				bFound = true;
			}
		}
		return bFound;
	}

	/** Walking but getting nowhere for this long = snagged on something: step aside for a moment, then try again. */
	constexpr double StuckTime = 1.5;
	constexpr double SidestepTime = 0.8;

	/** Returns true while the enemy is stepping aside (leave its movement alone then). */
	bool UpdateStuckCheck(AEnemyAIController& AI, const AEnemyCharacterBase& Enemy, FVector& ProgressLocation, double& ProgressTime, double& SidestepUntil)
	{
		const double Now = Enemy.GetWorld()->GetTimeSeconds();
		if (Now < SidestepUntil)
		{
			return true;
		}

		const FVector Location = Enemy.GetActorLocation();
		if (AI.GetMoveStatus() != EPathFollowingStatus::Moving || FVector::Dist2D(Location, ProgressLocation) > 50.f)
		{
			ProgressLocation = Location;
			ProgressTime = Now;
			return false;
		}
		if (Now - ProgressTime < StuckTime)
		{
			return false;
		}

		ProgressTime = Now;
		FNavLocation Spot;
		const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Enemy.GetWorld());
		if (Nav && Nav->GetRandomReachablePointInRadius(Location, 300.f, Spot))
		{
			UE_LOG(LogEnemyTasks, Verbose, TEXT("%s was stuck, stepping aside."), *Enemy.GetName());
			AI.MoveToLocation(Spot.Location, 20.f);
			SidestepUntil = Now + SidestepTime;
			return true;
		}
		return false;
	}

	/** Holds the enemy between its Preferred Distances. */
	void UpdateKeepDistance(AEnemyAIController& AI, AEnemyCharacterBase& Enemy, AActor& Target, float AcceptanceRadius, double& NextRepositionTime)
	{
		const double Now = Enemy.GetWorld()->GetTimeSeconds();
		if (Now < NextRepositionTime)
		{
			return;
		}
		NextRepositionTime = Now + RepositionInterval;

		const float Distance = FVector::Dist2D(Enemy.GetActorLocation(), Target.GetActorLocation());
		if (Distance > Enemy.GetPreferredMaxDistance() || !Enemy.HasClearShot(&Target))
		{
			AI.MoveToActor(&Target, AcceptanceRadius);
			return;
		}

		FVector Spot;
		if (Distance < Enemy.GetPreferredMinDistance() && FindRetreatSpot(Enemy, Target, Spot))
		{
			AI.MoveToLocation(Spot, 50.f);
			return;
		}
		AI.StopMovement(); // in position (or cornered): wait for the next shot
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
	AEnemyCharacterBase* Enemy = GetEnemy(AI);
	Data.ProgressLocation = Enemy->GetActorLocation();
	Data.ProgressTime = Enemy->GetWorld()->GetTimeSeconds();
	Data.SidestepUntil = 0.0;
	if (Enemy->KeepsDistance())
	{
		Data.NextRepositionTime = 0.0;
		UpdateKeepDistance(*AI, *Enemy, *Target, Data.AcceptanceRadius, Data.NextRepositionTime);
	}
	else
	{
		AI->MoveToActor(Target, Data.AcceptanceRadius);
	}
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
		Data.NextRepositionTime = 0.0;
		if (!Enemy->KeepsDistance())
		{
			AI->MoveToActor(Target, Data.AcceptanceRadius);
		}
	}

	// An attack is ready and in range: hand over to the Attack state.
	if (Enemy->ChooseAttack(Target) != INDEX_NONE)
	{
		return EStateTreeRunStatus::Succeeded;
	}

	const bool bWasSidestepping = Data.SidestepUntil > 0.0;
	if (UpdateStuckCheck(*AI, *Enemy, Data.ProgressLocation, Data.ProgressTime, Data.SidestepUntil))
	{
		return EStateTreeRunStatus::Running;
	}
	if (bWasSidestepping)
	{
		// Done stepping aside: back to the chase.
		Data.SidestepUntil = 0.0;
		Data.NextRepositionTime = 0.0;
		if (!Enemy->KeepsDistance())
		{
			AI->MoveToActor(Target, Data.AcceptanceRadius);
		}
	}

	if (Enemy->KeepsDistance())
	{
		UpdateKeepDistance(*AI, *Enemy, *Target, Data.AcceptanceRadius, Data.NextRepositionTime);
		return EStateTreeRunStatus::Running;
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
		// Normal: another enemy took the last attack turn, or the target just moved. Chase again.
		UE_LOG(LogEnemyTasks, Verbose, TEXT("Attack skipped on %s: no attack ready, in range and allowed."), *Enemy->GetName());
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
		Enemy->CancelAttack();
		AI->ClearFocus(EAIFocusPriority::Gameplay);
		return EStateTreeRunStatus::Succeeded;
	}

	// Montage ended (normally or interrupted by stun / stagger) -> done.
	return Enemy->IsAttacking() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
}
