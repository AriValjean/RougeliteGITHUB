// EnemyStateTreeTasks.h
// C++ StateTree tasks for enemies (pick them in the StateTree editor under the "Enemy" category).
// They replace the old BTT_ClearFocus / MoveToTarget / BTT_FocusTarget / BTT_DefaultAttack nodes.
//
//   Enemy: Chase Target  - faces and runs at the controller's Attack Target (taunt-aware).
//                          Succeeds as soon as an attack is ready and in range. Fails if there's no target.
//                          Enemies with Preferred Distances (Shooter, Bomber) hold that distance instead:
//                          they back away when the target is close and close in when it's far or hidden.
//   Enemy: Attack        - picks a ready attack (by Weight) and plays it. Succeeds when the montage ends
//                          (also when cut short by a stun / stagger). Fails if nothing could start.
//
// Both read the "AIController" context of the StateTree AI Component schema (bound automatically).
//
// Drop into: Source/PathfinderOtherEarth/EnemyAI/EnemyStateTreeTasks.h

#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "EnemyStateTreeTasks.generated.h"

class AAIController;

// ---------------------------------------------------------------------
// Chase Target
// ---------------------------------------------------------------------

USTRUCT()
struct PATHFINDEROTHEREARTH_API FEnemyChaseTargetInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> AIController = nullptr;

	/** How close the path tries to get (cm). Keep it smaller than the shortest attack's Max Range. */
	UPROPERTY(EditAnywhere, Category = "Parameter", meta = (ClampMin = "0.0"))
	float AcceptanceRadius = 50.f;

	/** World time the next back-away spot may be picked (keep-distance enemies). */
	double NextRepositionTime = 0.0;

	/** Stuck check: where and when it last got somewhere, and until when it is stepping aside. */
	FVector ProgressLocation = FVector::ZeroVector;
	double ProgressTime = 0.0;
	double SidestepUntil = 0.0;
};

USTRUCT(meta = (DisplayName = "Enemy: Chase Target", Category = "Enemy"))
struct PATHFINDEROTHEREARTH_API FEnemyChaseTargetTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyChaseTargetInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------
// Attack
// ---------------------------------------------------------------------

USTRUCT()
struct PATHFINDEROTHEREARTH_API FEnemyAttackInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> AIController = nullptr;
};

USTRUCT(meta = (DisplayName = "Enemy: Attack", Category = "Enemy"))
struct PATHFINDEROTHEREARTH_API FEnemyAttackTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FEnemyAttackInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};
