// SkillTrap.h
// Reusable ground trap: sits on the floor for a while and goes off when an ENEMY steps into its radius
// (anything with a Health Component that the player doesn't control). Tripwire Evade's caltrop now;
// any later trap skill or accessory can reuse it.
// The skill that placed it listens to On Trap Triggered and decides what the trap does (root, damage...).
//
//   Arm Trap(Radius, Lifetime) : starts it. Checks for enemies every Check Interval after Arm Delay.
//   Max Triggers               : how many enemies it catches before it's used up (1 = first enemy only).
//   Disarm Trap                : removes it early (e.g. a newer trap replaced it).
//
// Make a Blueprint child per look (e.g. BP_Trap_Caltrop) and set the Mesh there (no collision).
// Use On Trap Armed / On Trap Sprung / On Trap Finished for FX. The actor lingers Linger Time
// seconds after it finishes so FX can fade.
//
// Drop into: Source/PathfinderOtherEarth/Skills/SkillTrap.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SkillTrap.generated.h"

class USceneComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSkillTrapTriggered, AActor*, Victim);

UCLASS(Blueprintable)
class PATHFINDEROTHEREARTH_API ASkillTrap : public AActor
{
	GENERATED_BODY()

public:
	ASkillTrap();

	/** Starts the trap: catches enemies inside In Radius for In Lifetime seconds. */
	UFUNCTION(BlueprintCallable, Category = "Trap")
	void ArmTrap(float InRadius, float InLifetime);

	/** Ends the trap early without catching anything. Safe to call more than once. */
	UFUNCTION(BlueprintCallable, Category = "Trap")
	void DisarmTrap();

	/** Fired once per enemy caught (up to Max Triggers). */
	UPROPERTY(BlueprintAssignable, Category = "Trap")
	FOnSkillTrapTriggered OnTrapTriggered;

	UFUNCTION(BlueprintPure, Category = "Trap")
	float GetRadius() const { return Radius; }

	/** True while it can still catch enemies. */
	UFUNCTION(BlueprintPure, Category = "Trap")
	bool IsArmed() const { return bArmed && !bFinished; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** The trap is placed and live (ground decal, "click" sound). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Trap")
	void OnTrapArmed(float TrapRadius, float TrapLifetime);

	/** An enemy stepped on it (snap FX, sound). Runs after the skill has applied its effect. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Trap")
	void OnTrapSprung(AActor* CaughtEnemy);

	/** The trap is done: used up (Was Sprung true), expired or disarmed (false). Fade the FX out here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Trap")
	void OnTrapFinished(bool bWasSprung);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trap")
	TObjectPtr<USceneComponent> Root;

	/** Set the trap's look on this in the Blueprint child. No collision. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trap")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Enemies it catches before it's used up. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Trap", meta = (ClampMin = "1"))
	int32 MaxTriggers = 1;

	/** Seconds after placing before it can catch anything. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Trap", meta = (ClampMin = "0.0", Units = "s"))
	float ArmDelay = 0.1f;

	/** How often it checks for enemies inside. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Trap", meta = (ClampMin = "0.02", Units = "s"))
	float CheckInterval = 0.05f;

	/** Seconds the actor stays after finishing, so FX can fade. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Trap", meta = (ClampMin = "0.1", Units = "s"))
	float LingerTime = 1.f;

private:
	void CheckForEnemies();
	void Expire();
	void FinishTrap(bool bSprung);

	float Radius = 150.f;
	bool bArmed = false;
	bool bFinished = false;
	int32 TriggerCount = 0;

	/** Enemies already caught (each enemy only once). */
	TArray<TWeakObjectPtr<AActor>> CaughtActors;

	FTimerHandle CheckTimer;
	FTimerHandle ExpireTimer;
};
