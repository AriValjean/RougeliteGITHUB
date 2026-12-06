// Skill_DeathsEmbrace.h
// Assassin Basic: the Marked Dagger (same throw, small hit and mark) plus a RECAST:
// for Secondary Magnitude seconds after the dagger marks an enemy, pressing the key again teleports the
// player behind that enemy. The recast is free (no charge, no cooldown). It does nothing if the enemy is
// out of Radius, out of sight or there is no room behind it (the press is then ignored).
//
// DT_SkillsCPP row (Basic_Assassin): every Marked Dagger value (Cooldown, Damage, Attack Damage Scaling,
// Can Crit, Magnitude = mark bonus, Effect Duration = mark seconds, Range, Projectile Speed) plus
//   Radius              : max teleport distance (cm). Radius skill modifiers apply
//   Secondary Magnitude : recast window (s)
//
// Make the Blueprint by duplicating BP_Skill_MarkedDagger_Rogue and reparenting it to this class,
// so it keeps the dagger projectile and the mark icon.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_DeathsEmbrace.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/Skill_MarkedDagger.h"
#include "Skill_DeathsEmbrace.generated.h"

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_DeathsEmbrace : public USkill_MarkedDagger
{
	GENERATED_BODY()

public:
	virtual bool TryRecast() override;

	/** True while a second press would teleport (window open and the marked enemy still alive). */
	UFUNCTION(BlueprintPure, Category = "Death's Embrace")
	bool IsRecastReady() const;

protected:
	virtual void NativeOnTargetMarked(AActor* Target) override;
	virtual void NativeOnRemoved() override;

	/** The recast window opened (show a "press again" cue). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Death's Embrace")
	void OnRecastReady(AActor* MarkedEnemy, float WindowSeconds);

	/** Teleported behind the marked enemy (vanish / appear FX, sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Death's Embrace")
	void OnRecastTeleport(AActor* MarkedEnemy);

private:
	double RecastWindowEnd = 0.0;
};
