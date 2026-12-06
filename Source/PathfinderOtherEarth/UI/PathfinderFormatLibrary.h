// PathfinderFormatLibrary.h
// GAME RULE: every number shown on screen is a whole number unless a widget says otherwise.
// Gameplay keeps full precision internally (damage 47.3 stays 47.3 for the math); only the DISPLAY rounds.
// Every widget that shows a number uses these nodes instead of To Text (Float), so the rule lives in one place.
//
//   Format Whole Number   : any number -> "47" (rounded, thousands separators: 1,250)
//   Format Damage Number  : damage popups -> "47"; a hit that did any damage never shows "0" (min 1)
//   Format Health         : health text -> rounded UP, so a living character never shows "0"
//   Format Percent        : fractions -> "25%" (0.25 -> 25%), for stat / tooltip text
//
// Drop into: Source/PathfinderOtherEarth/UI/PathfinderFormatLibrary.h

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PathfinderFormatLibrary.generated.h"

UCLASS()
class PATHFINDEROTHEREARTH_API UPathfinderFormatLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Rounds to the nearest whole number (0.5 rounds up) with thousands separators: 1249.6 -> "1,250". */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|Format")
	static FText FormatWholeNumber(float Value);

	/** Damage popups: rounded, and any hit above 0 shows at least "1" (0.4 damage -> "1", 0 -> "0"). */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|Format")
	static FText FormatDamageNumber(float Damage);

	/** Health text: rounded UP while above 0, so 0.3 health shows "1", not "0". */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|Format")
	static FText FormatHealth(float Health);

	/** "Current / Max" health text, e.g. "143 / 180". */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|Format")
	static FText FormatHealthPair(float CurrentHealth, float MaxHealth);

	/** A fraction as a whole percent: 0.25 -> "25%", 0.125 -> "13%". */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|Format")
	static FText FormatPercent(float Fraction);

	/** Rounding used by Format Whole Number, as an integer (for widgets that need the number itself). */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|Format")
	static int32 RoundForDisplay(float Value);
};
