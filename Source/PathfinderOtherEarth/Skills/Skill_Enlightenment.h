// Skill_Enlightenment.h
// Monk Ultimate (placeholder name, Akaza reference): a stance, then an empowered state.
//   1) STANCE (Stance Time, 0.8 s): rooted, invulnerable (State.SkillInvulnerable) and no weapon attacks
//      (State.Channeling). On Stance Started = show the snowflake compass decal on the ground.
//   2) ENLIGHTENED (Effect Duration): the aura (On Enlightened Started / Ended). While it lasts:
//        +Attack Damage and +Attack Speed (Stats Manager "Enlightenment" source, Flat on the 1.0 base)
//        Weapon Empowerment: melee reach x Melee Range Multiplier, M1 fires the Chi Fist Projectile
//        (a Weapon Projectile child, e.g. pierce up to 3), every weapon hit applies the standard Armor Break.
//   Cooldown starts when the aura ends. Ends early on death or a level change (kit removed).
//
// DT_SkillsCPP row (Ultimate_Monk):
//   Cooldown, Montage (stance animation, optional)
//   Effect Duration     : how long the aura lasts (s). Duration skill modifiers apply
//   Magnitude           : Attack Damage bonus (0.3 = +30%)
//   Secondary Magnitude : Attack Speed bonus (0.3 = +30%)
// Class Defaults (BP_Skill_Enlightenment_Monk): Stance Time, Melee Range Multiplier, Chi Fist Projectile Class,
// Armor Break Duration.
//
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Enlightenment.h

#pragma once

#include "CoreMinimal.h"
#include "Skills/SkillBase.h"
#include "Skill_Enlightenment.generated.h"

class AWeaponProjectile;

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API USkill_Enlightenment : public USkillBase
{
	GENERATED_BODY()

public:
	USkill_Enlightenment();

	virtual void ActivateSkill_Implementation() override;

	/** True during the aura (after the stance). */
	UFUNCTION(BlueprintPure, Category = "Enlightenment")
	bool IsEnlightened() const { return bEnlightened; }

protected:
	virtual void NativeOnSkillEnded() override;

	/** The stance started: spawn the snowflake compass decal under the Monk (it should last Stance Duration). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enlightenment")
	void OnStanceStarted(float StanceDuration);

	/** The stance finished and the aura starts: engulf the Monk in the aura FX. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enlightenment")
	void OnEnlightenedStarted(float EnlightenedDuration);

	/** The aura ended (timed out, death, level change): remove the aura FX. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enlightenment")
	void OnEnlightenedEnded();

	/** Length of the rooted, invulnerable stance before the aura (s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enlightenment", meta = (ClampMin = "0.0", Units = "s"))
	float StanceTime = 0.8f;

	/** Melee reach during the aura (1.5 = 50% longer swings). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enlightenment", meta = (ClampMin = "1.0"))
	float MeleeRangeMultiplier = 1.5f;

	/** What M1 fires during the aura (Air Type punches). Empty = the staff's normal bolt. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enlightenment")
	TSubclassOf<AWeaponProjectile> ChiFistProjectileClass;

	/** How long each weapon hit's Armor Break lasts (refreshed by every hit). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enlightenment", meta = (ClampMin = "0.1", Units = "s"))
	float ArmorBreakDuration = 3.f;

private:
	void BeginEnlightened();
	void SetStanceLock(bool bLock);

	FTimerHandle StanceTimer;
	FTimerHandle AuraTimer;

	bool bStanceLocked = false;
	bool bEnlightened = false;
	TWeakObjectPtr<AController> LockedController;
};
