// DifficultySubsystem.h
// The one place every system asks "how hard is it right now?".
// Reads the run position from the Room Flow Subsystem and the tuning from Project Settings → Game → Difficulty.
// No state of its own: the level is recalculated on each call, so it is always in sync with the run
// (stage change, room cleared, run reset) and nothing needs saving.
//
// Users: Wave Director (credits), enemies on spawn (health, damage), rewards (gold, XP, Memoria).
// Debug: console command  Difficulty.Print

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DifficultySubsystem.generated.h"

UCLASS()
class PATHFINDEROTHEREARTH_API UDifficultySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Convenience lookup from any actor/component. Can return null (no world / game instance). */
	static UDifficultySubsystem* Get(const UObject* WorldContextObject);

	/** 1 at the start of a run, rising per stage and per room cleared. */
	UFUNCTION(BlueprintPure, Category = "Difficulty")
	float GetDifficultyLevel() const;

	/** Multiply enemy max health by this when it spawns. */
	UFUNCTION(BlueprintPure, Category = "Difficulty")
	float GetEnemyHealthMultiplier() const;

	/** Multiply enemy damage by this when it spawns. */
	UFUNCTION(BlueprintPure, Category = "Difficulty")
	float GetEnemyDamageMultiplier() const;

	/** Multiply each wave's credit budget by this. */
	UFUNCTION(BlueprintPure, Category = "Difficulty")
	float GetCreditMultiplier() const;

	/** Multiply gold / XP / Memoria rewards by this. */
	UFUNCTION(BlueprintPure, Category = "Difficulty")
	float GetRewardMultiplier() const;

	/** Prints the level and every multiplier to the log and screen. */
	UFUNCTION(BlueprintCallable, Category = "Difficulty")
	void PrintDifficulty() const;

private:
	float ScaleFromLevel(float PerLevel) const;
};
