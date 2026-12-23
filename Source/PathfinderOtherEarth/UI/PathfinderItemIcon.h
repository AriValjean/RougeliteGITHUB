// PathfinderItemIcon.h
// Base class for W_ItemIcon: the one item slot every screen uses (inventory, crafting, shop, accessories, tooltips).
// Logic lives here; the Widget Blueprint child only lays out the named widgets below.
//
// Required widgets in the Blueprint (names must match):
//   FrameImage  (Image)            : rarity border, tinted from Project Settings → Game → Pathfinder UI → Rarity
//   IconImage   (Common Lazy Image): item icon, loaded from a soft reference only when shown
// Optional:
//   CountText        (Common Text) : stack count, shown only above 1
//   SelectionOutline (Image)       : shown while the slot is selected
//
// Drop into: Source/PathfinderOtherEarth/UI/PathfinderItemIcon.h

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "Items/ItemDefinition.h"
#include "PathfinderItemIcon.generated.h"

class UImage;
class UCommonLazyImage;
class UCommonTextBlock;
class UTexture2D;

UCLASS(Abstract, Blueprintable)
class PATHFINDEROTHEREARTH_API UPathfinderItemIcon : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** Show an item. Count above 1 shows a stack number. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Item Icon")
	void SetItem(TSoftObjectPtr<UTexture2D> InIcon, EItemRarity InRarity, int32 InCount = 1);

	/** Show an item straight from its item definition (inventory, materials, crafting). No definition or a Count of 0 = empty slot. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Item Icon")
	void SetItemFromDefinition(TSubclassOf<UItemDefinition> InDefinition, int32 InCount = 1);

	/** Empty slot: no icon, no count, the None frame. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Item Icon")
	void ClearItem();

	/** Shows or hides SelectionOutline. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Item Icon")
	void SetSelected(bool bInSelected);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|Item Icon")
	EItemRarity GetRarity() const { return Rarity; }

	UFUNCTION(BlueprintPure, Category = "Pathfinder|Item Icon")
	bool IsSelected() const { return bSelected; }

protected:
	virtual void NativePreConstruct() override;

	/** Applies Icon, Rarity, Count and selection to the widgets. */
	void Refresh();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> FrameImage;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonLazyImage> IconImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCommonTextBlock> CountText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> SelectionOutline;

	/** Editable per instance so the Designer shows a preview; set at runtime with Set Item. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item Icon")
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item Icon")
	EItemRarity Rarity = EItemRarity::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item Icon", meta = (ClampMin = "0"))
	int32 Count = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item Icon")
	bool bSelected = false;
};
