// StatusEffectSettings.h
// Project Settings > Game > Status Effects: points at DT_StatusEffectsCPP, the one place where the
// standard strength of every status effect lives (Slow 25%, Armor Break 30%, Weaken 40%...).
//
// Code reads values through the Status Effect component (Get Standard Strength / Get Effect Definition),
// so nothing else needs to know about this class.
//
// Needs "DeveloperSettings" in the module's Build.cs (already there if Game > Balance shows up).
//
// Drop into: Source/PathfinderOtherEarth/Combat/StatusEffectSettings.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Combat/StatusEffectTypes.h"
#include "StatusEffectSettings.generated.h"

class UDataTable;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Status Effects"))
class PATHFINDEROTHEREARTH_API UStatusEffectSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UStatusEffectSettings();

	/** DT_StatusEffectsCPP (row struct Status Effect Definition). One row per status effect. */
	UPROPERTY(Config, EditAnywhere, Category = "Status Effects",
		meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.StatusEffectDefinition"))
	TSoftObjectPtr<UDataTable> StatusEffectTable;

	/** The table row for an effect, or nullptr (logs a warning once) if the table / row is missing. */
	static const FStatusEffectDefinition* FindDefinition(EStatusEffect Effect);

	/** The row's Magnitude, or 0 if missing. */
	static float GetStandardMagnitude(EStatusEffect Effect);
};
