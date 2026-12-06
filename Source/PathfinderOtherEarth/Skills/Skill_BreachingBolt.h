// Skill_BreachingBolt.h
// Crossbowman Basic: a heavy bolt that pierces every enemy in its path and breaks their armor.
//   - Tap Q: fires at the crosshair right away.
//   - Hold Q: shows the line indicator (Hold To Aim ticked on the row); release fires along it.
//   - Every enemy hit takes damage, then gets the standard Armor Break (DT_StatusEffectsCPP strength)
//     for Effect Duration seconds. Walls stop the bolt.
//
// DT_SkillsCPP row (Basic_Crossbowman):
//   Cooldown, Damage (per enemy), Attack Damage Scaling, Can Crit, Montage (optional), Hold To Aim (ticked)
//   Effect Duration  : Armor Break length (s). Duration skill modifiers apply
//   Range            : how far the bolt flies (cm), also the line indicator's length
//   Projectile Speed : bolt speed (cm/s)
//   Radius           : bolt hit radius (cm); the line indicator is Radius x 2 wide
//
// Blueprint child (BP_Skill_BreachingBolt_Crossbowman): Projectile Class + Target Indicator Class (BP_LineIndicator).
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_BreachingBolt.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_BreachingBolt.generated.h"

class ASkillProjectile;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_BreachingBolt : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_BreachingBolt();

	virtual void ActivateSkill_Implementation() override;

	/** Armor Break source name on the enemy's Status Effect component (refreshes, never stacks). */
	static const FName ArmorBreakSourceName;

protected:
	/** The bolt left the crossbow (muzzle flash, heavy twang sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Breaching Bolt")
	void OnBoltFired(FVector Start, FVector Direction);

	/** The bolt went through an enemy (hit FX, armor-crack sound). Final Damage is after its Defense. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Breaching Bolt")
	void OnBoltHit(AActor* HitActor, float FinalDamage, bool bWasCritical);

	/** The bolt. Leave empty to use the plain C++ projectile (invisible, still works). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Breaching Bolt")
	TSubclassOf<ASkillProjectile> ProjectileClass;

private:
	UFUNCTION()
	void HandleBoltHit(AActor* HitActor);
};
