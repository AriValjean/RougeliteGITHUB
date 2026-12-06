// PathfinderFormatLibrary.cpp
// Drop into: Source/PathfinderOtherEarth/UI/PathfinderFormatLibrary.cpp

#include "UI/PathfinderFormatLibrary.h"

namespace
{
	/** Whole numbers with thousands separators (follows the player's locale). */
	FText AsWholeNumber(int32 Value)
	{
		FNumberFormattingOptions Options;
		Options.SetUseGrouping(true);
		Options.SetMaximumFractionalDigits(0);
		return FText::AsNumber(Value, &Options);
	}
}

int32 UPathfinderFormatLibrary::RoundForDisplay(float Value)
{
	// Half away from zero: 0.5 -> 1, -0.5 -> -1 (what players expect, unlike banker's rounding).
	return static_cast<int32>(FMath::RoundHalfFromZero(Value));
}

FText UPathfinderFormatLibrary::FormatWholeNumber(float Value)
{
	return AsWholeNumber(RoundForDisplay(Value));
}

FText UPathfinderFormatLibrary::FormatDamageNumber(float Damage)
{
	if (Damage <= 0.f)
	{
		return AsWholeNumber(0);
	}
	return AsWholeNumber(FMath::Max(1, RoundForDisplay(Damage)));
}

FText UPathfinderFormatLibrary::FormatHealth(float Health)
{
	if (Health <= 0.f)
	{
		return AsWholeNumber(0);
	}
	return AsWholeNumber(FMath::CeilToInt(Health));
}

FText UPathfinderFormatLibrary::FormatHealthPair(float CurrentHealth, float MaxHealth)
{
	return FText::Format(NSLOCTEXT("PathfinderFormat", "HealthPair", "{0} / {1}"),
		FormatHealth(CurrentHealth), FormatWholeNumber(MaxHealth));
}

FText UPathfinderFormatLibrary::FormatPercent(float Fraction)
{
	return FText::Format(NSLOCTEXT("PathfinderFormat", "Percent", "{0}%"), AsWholeNumber(RoundForDisplay(Fraction * 100.f)));
}
