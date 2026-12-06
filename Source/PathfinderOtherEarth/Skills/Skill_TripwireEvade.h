// Skill_TripwireEvade.h
// Crossbowman Dash: the Ranger's Evade (step back), plus a caltrop trap left where the dash started.
// A Skill_Dash child, so every dash setting (distance, direction, side input...) works the same;
// make the Blueprint by duplicating BP_Skill_Dash_Ranger and reparenting it.
//   - The first enemy to step on the trap is rooted and takes damage.
//   - One trap at a time: a new dash replaces the old trap.
//   - The trap is an ASkillTrap (Trap Class in Class Defaults, e.g. BP_Trap_Caltrop).
//
// DT_SkillsCPP row (Dash_Crossbowman):
//   Cooldown, Damage (trap hit), Attack Damage Scaling, Can Crit
//   Effect Duration     : root length (s)
//   Radius              : trap trigger radius (cm). Radius skill modifiers apply
//   Secondary Magnitude : how long the trap stays on the ground (s)
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_TripwireEvade.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/Skill_Dash.h"
#include "Skill_TripwireEvade.generated.h"

class ASkillTrap;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_TripwireEvade : public USkill_Dash
{
	GENERATED_BODY()

public:
	virtual void ActivateSkill_Implementation() override;

	/** Root source name on the enemy's Status Effect component. */
	static const FName RootSourceName;

protected:
	virtual void NativeOnRemoved() override;

	/** The trap was placed (extra FX on the player side; the trap has its own events too). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Tripwire Evade")
	void OnTrapPlaced(ASkillTrap* Trap, FVector TrapLocation);

	/** An enemy stepped on the trap: it was rooted and damaged. Final Damage is after its Defense. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Tripwire Evade")
	void OnTrapCaught(AActor* CaughtEnemy, float FinalDamage, bool bWasCritical);

	/** The trap. Leave empty to use the plain C++ trap (invisible, still works). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tripwire Evade")
	TSubclassOf<ASkillTrap> TrapClass;

private:
	UFUNCTION()
	void HandleTrapTriggered(AActor* Victim);

	void PlaceTrap(const FVector& Location);
	void ClearActiveTrap();
	FVector FindGroundBelow(const FVector& From) const;

	TWeakObjectPtr<ASkillTrap> ActiveTrap;
};
