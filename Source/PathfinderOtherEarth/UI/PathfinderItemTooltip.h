// PathfinderItemTooltip.h
// Base class for W_Tooltip (and the details panel on the character screen): item icon, name in its rarity color,
// rarity label, stat lines and description. Screens fill it with Set Item Details.
//
// Widgets in the Blueprint (names must match):
//   NameText        (Common Text)    : required, tinted with the rarity text color
//   RarityText      (Common Text)    : optional, "Legendary" etc., same color
//   DescriptionText (Common Text)    : optional, collapsed when empty
//   ItemIcon        (W_ItemIcon)     : optional, any child of PathfinderItemIcon
//   StatList        (Vertical Box)   : optional; one Stat Row Class widget is added per stat line
//
// Drop into: Source/PathfinderOtherEarth/UI/PathfinderItemTooltip.h

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Items/ItemDefinition.h"
#include "UI/PathfinderStatRow.h"
#include "PathfinderItemTooltip.generated.h"

class UCommonTextBlock;
class UVerticalBox;
class UPathfinderItemIcon;
class UTexture2D;

UCLASS(Abstract, Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderItemTooltip : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** Fills the whole tooltip. Stat values should already be formatted (Format nodes). */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Tooltip")
	void SetItemDetails(const FText& InName, EItemRarity InRarity, const FText& InDescription,
		const TArray<FPathfinderStatLine>& InStats, TSoftObjectPtr<UTexture2D> InIcon);

	/**
	 * Fills the tooltip straight from an item definition: name, rarity, description and icon, no stat lines.
	 * Returns false and changes nothing when there is no definition, so the caller can hide the panel.
	 */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Tooltip")
	bool SetDetailsFromDefinition(TSubclassOf<UItemDefinition> InDefinition);

protected:
	virtual void NativePreConstruct() override;

	/** W_StatRow (child of PathfinderStatRow) used for each stat line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip")
	TSubclassOf<UPathfinderStatRow> StatRowClass;

	/** Preview values for the Designer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip|Preview")
	FText PreviewName = NSLOCTEXT("Pathfinder", "TooltipPreviewName", "Fang of Umbra");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip|Preview")
	EItemRarity PreviewRarity = EItemRarity::Rare;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> RarityText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> DescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPathfinderItemIcon> ItemIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> StatList;

private:
	void ApplyNameAndRarity(const FText& InName, EItemRarity InRarity);

	/** Last name and rarity set at runtime, so the rarity colors can be applied again once the text widgets exist on screen. */
	FText CurrentName;
	EItemRarity CurrentRarity = EItemRarity::None;
	bool bHasDetails = false;
};
