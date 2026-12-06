// Skill_Execution.h
// Assassin Ultimate: teleport behind the marked enemy and strike.
//   - Needs a living marked enemy (Death's Embrace / Marked Dagger) within Range and in sight, so the
//     cooldown is never wasted. The mark is consumed.
//   - Strike = Damage (full Attack Damage scaling, Can Crit rules as usual).
//   - Execute: if the enemy survives at or below Magnitude of its max health (0.25 = 25%), it dies
//     instantly, unless it is one of Cannot Be Executed (bosses).
//   - Kill (strike or execute): stealth for Effect Duration (with Veil Step's bonuses if equipped) and
//     Secondary Magnitude of the cooldown back (0.5 = half).
//   - If there is no room behind the enemy, the strike still lands from where the player stands.
//
// DT_SkillsCPP row (Ultimate_Assassin): Cooldown, Damage, Attack Damage Scaling, Can Crit, Range,
//   Magnitude (execute threshold), Effect Duration (stealth on kill), Secondary Magnitude (cooldown refund).
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Execution.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_Execution.generated.h"

class USkill_MarkedDagger;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_Execution : public USkillBase
{
	GENERATED_BODY()

public:
	virtual bool CanActivate_Implementation() const override;
	virtual void ActivateSkill_Implementation() override;

protected:
	/**
	 * The strike landed. Executed = finished off by the execute rule. Killed = the enemy died (either way).
	 * Hook the slash FX / sound / hit-stop here.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Execution")
	void OnExecutionStrike(AActor* Target, float FinalDamage, bool bWasCritical, bool bExecuted, bool bKilled);

	/** Enemy Blueprints (and their children) that are never executed, only struck. Add BP_BossEnemyBase. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Execution")
	TArray<TSubclassOf<AActor>> CannotBeExecuted;

private:
	USkill_MarkedDagger* FindMarkSkill() const;
	bool IsValidStrikeTarget(const AActor* Target) const;
	bool CanBeExecuted(const AActor* Target) const;
	void RewardKill();
};
