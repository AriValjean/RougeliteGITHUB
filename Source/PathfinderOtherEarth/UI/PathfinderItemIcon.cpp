#include "UI/PathfinderItemIcon.h"

#include "CommonLazyImage.h"
#include "CommonTextBlock.h"
#include "Components/Image.h"
#include "UI/PathfinderUIStyleLibrary.h"

void UPathfinderItemIcon::NativePreConstruct()
{
	Super::NativePreConstruct();
	Refresh();
}

void UPathfinderItemIcon::SetItem(TSoftObjectPtr<UTexture2D> InIcon, EItemRarity InRarity, int32 InCount)
{
	Icon = InIcon;
	Rarity = InRarity;
	Count = FMath::Max(0, InCount);
	Refresh();
}

void UPathfinderItemIcon::ClearItem()
{
	Icon.Reset();
	Rarity = EItemRarity::None;
	Count = 0;
	Refresh();
}

void UPathfinderItemIcon::SetSelected(bool bInSelected)
{
	bSelected = bInSelected;
	Refresh();
}

void UPathfinderItemIcon::Refresh()
{
	if (FrameImage)
	{
		FrameImage->SetColorAndOpacity(UPathfinderUIStyleLibrary::GetRarityFrameColor(Rarity));
	}

	if (IconImage)
	{
		if (Icon.IsNull())
		{
			IconImage->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			// Loads the texture only when this slot shows it; Common Lazy Image displays a loading state meanwhile.
			IconImage->SetBrushFromLazyTexture(Icon);
			IconImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}

	if (CountText)
	{
		if (Count > 1)
		{
			CountText->SetText(FText::AsNumber(Count));
			CountText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			CountText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (SelectionOutline)
	{
		SelectionOutline->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}
