// EnemyAIController.h
// C++ AI controller shared by every enemy (replaces AIC_EnemyBase's logic).
// Runs the enemy's StateTree through a StateTree AI Component once it possesses a pawn,
// and holds the current Attack Target (the player for now, RoR2-style: enemies always know where you are).
//
// Logic starts in OnPossess, not BeginPlay: spawned enemies create their controller before it possesses them,
// so a StateTree started at BeginPlay would have no pawn yet (this is why the old AIC needed a 0.2s Delay).
//
// Movement uses Unreal's Detour Crowd: enemies steer around each other. Without it, a melee enemy walks into a shooter
// that stands still at its firing distance and stays stuck behind it.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyAIController.generated.h"

class UStateTreeAIComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAttackTargetChangedSignature, AActor*, NewTarget);

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyAIController(const FObjectInitializer& ObjectInitializer);

	/** Who this enemy is fighting. Read by the StateTree tasks (move to, face, attack).
	 *  While taunted (Status Effect component) this returns the taunter instead. */
	UFUNCTION(BlueprintPure, Category = "Enemy AI")
	AActor* GetAttackTarget() const;

	/** Changes the attack target (e.g. Taunt). Fires On Attack Target Changed. */
	UFUNCTION(BlueprintCallable, Category = "Enemy AI")
	void SetAttackTarget(AActor* NewTarget);

	UFUNCTION(BlueprintPure, Category = "Enemy AI")
	UStateTreeAIComponent* GetStateTreeAI() const { return StateTreeAI; }

	UPROPERTY(BlueprintAssignable, Category = "Enemy AI|Events")
	FOnAttackTargetChangedSignature OnAttackTargetChanged;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	/** Runs the StateTree. Set its State Tree asset on the AIC Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy AI")
	TObjectPtr<UStateTreeAIComponent> StateTreeAI;

	/** Ticked: the player becomes the Attack Target as soon as this enemy is possessed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy AI")
	bool bTargetPlayerOnPossess = true;

private:
	/** Weak so a destroyed target just reads as None. */
	TWeakObjectPtr<AActor> AttackTarget;
};
