#include "UI/PathfinderUISettings.h"

#define LOCTEXT_NAMESPACE "PathfinderUISettings"

namespace
{
	// Hex codes are sRGB (what the style guide and color pickers show); FLinearColor(FColor) converts to linear.
	FPathfinderRarityStyle MakeRarityStyle(const TCHAR* FrameHex, const TCHAR* TextHex, const FText& DisplayName)
	{
		FPathfinderRarityStyle Style;
		Style.FrameColor = FLinearColor(FColor::FromHex(FrameHex));
		Style.TextColor = FLinearColor(FColor::FromHex(TextHex));
		Style.DisplayName = DisplayName;
		return Style;
	}
}

UPathfinderUISettings::UPathfinderUISettings()
{
	// Defaults from the UI style guide (2026-12-21). Frame | Text.
	RarityStyles.Add(EItemRarity::None,      MakeRarityStyle(TEXT("565E5C"), TEXT("F7E9DE"), LOCTEXT("Rarity_None", "None")));
	RarityStyles.Add(EItemRarity::Common,    MakeRarityStyle(TEXT("F7F4EA"), TEXT("F7F4EA"), LOCTEXT("Rarity_Common", "Common")));
	RarityStyles.Add(EItemRarity::Uncommon,  MakeRarityStyle(TEXT("3FDE82"), TEXT("3FDE82"), LOCTEXT("Rarity_Uncommon", "Uncommon")));
	RarityStyles.Add(EItemRarity::Rare,      MakeRarityStyle(TEXT("1C7AD9"), TEXT("75AEE8"), LOCTEXT("Rarity_Rare", "Rare")));
	RarityStyles.Add(EItemRarity::Unique,    MakeRarityStyle(TEXT("BA65E2"), TEXT("CE92EA"), LOCTEXT("Rarity_Unique", "Unique")));
	RarityStyles.Add(EItemRarity::Legendary, MakeRarityStyle(TEXT("FFB700"), TEXT("FFB700"), LOCTEXT("Rarity_Legendary", "Legendary")));
}

#undef LOCTEXT_NAMESPACE
