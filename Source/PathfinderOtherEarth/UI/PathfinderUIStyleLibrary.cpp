#include "UI/PathfinderUIStyleLibrary.h"

FPathfinderRarityStyle UPathfinderUIStyleLibrary::GetRarityStyle(EItemRarity Rarity)
{
	const UPathfinderUISettings* Settings = UPathfinderUISettings::Get();
	if (!Settings)
	{
		return FPathfinderRarityStyle();
	}

	if (const FPathfinderRarityStyle* Found = Settings->RarityStyles.Find(Rarity))
	{
		return *Found;
	}

	if (const FPathfinderRarityStyle* Fallback = Settings->RarityStyles.Find(EItemRarity::None))
	{
		return *Fallback;
	}

	return FPathfinderRarityStyle();
}

FLinearColor UPathfinderUIStyleLibrary::GetRarityFrameColor(EItemRarity Rarity)
{
	return GetRarityStyle(Rarity).FrameColor;
}

FLinearColor UPathfinderUIStyleLibrary::GetRarityTextColor(EItemRarity Rarity)
{
	return GetRarityStyle(Rarity).TextColor;
}

FText UPathfinderUIStyleLibrary::GetRarityDisplayName(EItemRarity Rarity)
{
	return GetRarityStyle(Rarity).DisplayName;
}
