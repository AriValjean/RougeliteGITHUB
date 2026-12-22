// PathfinderUIStyleLibrary.h
// Blueprint nodes that read UI styling from Project Settings → Game → Pathfinder UI, so no widget keeps its own
// copy of a rarity color. Change a color in Project Settings and every slot, card, tooltip and name follows.
//
//   Get Rarity Style        : frame color, text color and display name in one struct
//   Get Rarity Frame Color  : border of slots / cards / tooltips
//   Get Rarity Text Color   : item names and rarity labels (readable tint)
//   Get Rarity Display Name : "Legendary" etc.
//
// Drop into: Source/PathfinderOtherEarth/UI/PathfinderUIStyleLibrary.h

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UI/PathfinderUISettings.h"
#include "PathfinderUIStyleLibrary.generated.h"

UCLASS()
class PATHFINDEROTHEREARTH_API UPathfinderUIStyleLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Everything about how a rarity looks. Unknown rarities fall back to the None entry. */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|UI Style")
	static FPathfinderRarityStyle GetRarityStyle(EItemRarity Rarity);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|UI Style")
	static FLinearColor GetRarityFrameColor(EItemRarity Rarity);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|UI Style")
	static FLinearColor GetRarityTextColor(EItemRarity Rarity);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|UI Style")
	static FText GetRarityDisplayName(EItemRarity Rarity);
};
