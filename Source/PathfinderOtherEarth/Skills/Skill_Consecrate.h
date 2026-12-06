// Skill_Consecrate.h
// Paladin Basic: slam the ground and consecrate it.
//   - A holy zone (Radius) appears at the Paladin's feet for Effect Duration seconds.
//   - Every Secondary Magnitude seconds, each enemy inside takes Damage (no stagger).
//   - While the Paladin stands inside, they take Magnitude less damage (0.2 = 20% damage reduction).
//     Healing stays the Dark Knight's thing.
//
// DT_SkillsCPP row (Basic_Paladin):
//   Cooldown, Damage (per tick), Attack Damage Scaling, Can Crit, Montage (slam, optional)
//   Radius              : zone size (cm). Radius skill modifiers apply
//   Effect Duration     : zone seconds. Duration skill modifiers apply
//   Secondary Magnitude : seconds between damage ticks
//   Magnitude           : damage reduction while standing inside (fraction)
// Blueprint child: Zone Class = a Skill Zone child for the look (e.g. BP_Zone_Consecrate).
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Consecrate.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_Consecrate.generated.h"

class ASkillZone;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_Consecrate : public USkillBase
{
	GENERATED_BODY()

public:
	virtual void ActivateSkill_Implementation() override;

protected:
	virtual void NativeOnSkillEnded() override;

	/** The zone appeared (slam FX / sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Consecrate")
	void OnConsecrateStarted(FVector Location, float AreaRadius, float AreaDuration);

	/** The Paladin stepped in (true) or out (false) of the zone: show / hide the damage reduction glow. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Consecrate")
	void OnPaladinInsideChanged(bool bInside);

	/** The zone's look (a Skill Zone child). Empty = plain zone (works, no visuals). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consecrate")
	TSubclassOf<ASkillZone> ZoneClass;

	/** How often to check whether the Paladin is inside (s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Consecrate", meta = (ClampMin = "0.05", Units = "s"))
	float InsideCheckInterval = 0.2f;

private:
	UFUNCTION()
	void HandleZoneTarget(AActor* Target);

	void CheckPaladinInside();
	void FinishConsecrate();
	void SetReduction(bool bOn);

	TWeakObjectPtr<ASkillZone> ActiveZone;
	FVector ZoneCenter = FVector::ZeroVector;
	float CurrentZoneRadius = 0.f;
	bool bReductionOn = false;
	FTimerHandle InsideTimer;
	FTimerHandle EndTimer;
};
