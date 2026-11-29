// DifficultySettings.h
// Project Settings → Game → Difficulty. Every difficulty number lives here (saved to DefaultGame.ini).
//
// Difficulty Level (RoR2-style, but driven by rooms instead of a timer):
//   Level = 1 + Levels Per Stage x (overall stage - 1) + Levels Per Room x (rooms cleared this stage)
//
// Each scaled value is then:  1 + Per Level x (Level - 1)
//   e.g. Health Per Level 0.3 at Level 4 = x1.9 enemy health.
// RoR2 reference: enemies gain +30% health and +20% damage per level.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DifficultySettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Difficulty"))
class PATHFINDEROTHEREARTH_API UPathfinderDifficultySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPathfinderDifficultySettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Difficulty");
	}

	static const UPathfinderDifficultySettings* Get() { return GetDefault<UPathfinderDifficultySettings>(); }

	// ---------- Level ----------

	/** Difficulty levels gained per overall stage after the first (the big step). */
	UPROPERTY(Config, EditAnywhere, Category = "Level", meta = (ClampMin = "0.0"))
	float LevelsPerStage = 3.f;

	/** Difficulty levels gained per room cleared in the current stage (the small ramp). Resets each stage. */
	UPROPERTY(Config, EditAnywhere, Category = "Level", meta = (ClampMin = "0.0"))
	float LevelsPerRoom = 0.5f;

	// ---------- Scaling per level ----------

	/** Extra enemy max health per level (0.3 = +30%). */
	UPROPERTY(Config, EditAnywhere, Category = "Scaling", meta = (ClampMin = "0.0"))
	float HealthPerLevel = 0.3f;

	/** Extra enemy damage per level (0.2 = +20%). */
	UPROPERTY(Config, EditAnywhere, Category = "Scaling", meta = (ClampMin = "0.0"))
	float DamagePerLevel = 0.2f;

	/** Extra wave credits per level (more and tougher enemies per wave). */
	UPROPERTY(Config, EditAnywhere, Category = "Scaling", meta = (ClampMin = "0.0"))
	float CreditsPerLevel = 0.12f;

	/** Extra gold / XP / Memoria per level, so rewards keep up with the danger. */
	UPROPERTY(Config, EditAnywhere, Category = "Scaling", meta = (ClampMin = "0.0"))
	float RewardsPerLevel = 0.1f;
};
