// EnemyAttackLimitSubsystem.h
// One per level. Hands out "turns to attack", so only a few enemies attack at once and the player can read the fight.
// An enemy takes a turn when its attack starts and gives it back when the attack ends (or it is stunned, killed or removed).
// Elites and bosses never need a turn. Limits: Project Settings → Game → Enemy Combat.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EnemyAI/EnemyAttackTypes.h"
#include "EnemyAttackLimitSubsystem.generated.h"

class AEnemyCharacterBase;

UCLASS()
class PATHFINDEROTHEREARTH_API UEnemyAttackLimitSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UEnemyAttackLimitSubsystem* Get(const UObject* WorldContext);

	/** True if Enemy could start an attack of this kind right now. */
	bool CanAttack(const AEnemyCharacterBase* Enemy, EEnemyAttackKind Kind) const;

	/** Takes a turn. False if all turns of this kind are in use. */
	bool TryBeginAttack(AEnemyCharacterBase* Enemy, EEnemyAttackKind Kind);

	/** Gives the turn back. Safe to call when it has none. */
	void EndAttack(const AEnemyCharacterBase* Enemy);

	/** Enemies attacking right now with this kind of attack. */
	UFUNCTION(BlueprintPure, Category = "Enemy")
	int32 GetActiveAttackers(EEnemyAttackKind Kind) const;

	/** The limit for this kind of attack. 0 = no limit. */
	static int32 GetLimit(EEnemyAttackKind Kind);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FActiveAttack
	{
		TWeakObjectPtr<const AEnemyCharacterBase> Enemy;
		EEnemyAttackKind Kind = EEnemyAttackKind::Melee;
	};

	TArray<FActiveAttack> Active;
};
