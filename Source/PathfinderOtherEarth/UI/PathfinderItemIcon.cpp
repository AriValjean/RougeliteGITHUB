#include "UI/PathfinderItemIcon.h"

#include "CommonLazyImage.h"
#include "CommonTextBlock.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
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

void UPathfinderItemIcon::SetItemFromDefinition(TSubclassOf<UItemDefinition> InDefinition, int32 InCount)
{
	const UItemDefinition* Definition = InDefinition ? InDefinition.GetDefaultObject() : nullptr;
	if (!Definition || InCount <= 0)
	{
		ClearItem();
		return;
	}

	SetItem(TSoftObjectPtr<UTexture2D>(Definition->ItemIcon.Get()), Definition->Rarity, InCount);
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
		const FLinearColor FrameColor = UPathfinderUIStyleLibrary::GetRarityFrameColor(Rarity);
		FSlateBrush FrameBrush = FrameImage->GetBrush();

		if (FrameBrush.DrawAs == ESlateBrushDrawType::RoundedBox)
		{
			// Slate only tints a Rounded Box's fill with Color and Opacity. The outline has its own color in the brush,
			// so the rarity color has to be written there.
			FrameBrush.OutlineSettings.Color = FSlateColor(FrameColor);
			FrameImage->SetBrush(FrameBrush);
		}
		else
		{
			// A frame texture is tinted the normal way.
			FrameImage->SetColorAndOpacity(FrameColor);
		}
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
