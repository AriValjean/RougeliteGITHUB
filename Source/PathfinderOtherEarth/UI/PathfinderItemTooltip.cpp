#include "UI/PathfinderItemTooltip.h"

#include "CommonTextBlock.h"
#include "Components/VerticalBox.h"
#include "UI/PathfinderItemIcon.h"
#include "UI/PathfinderUIStyleLibrary.h"

void UPathfinderItemTooltip::NativePreConstruct()
{
	Super::NativePreConstruct();

	if (IsDesignTime())
	{
		ApplyNameAndRarity(PreviewName, PreviewRarity);
	}
}

void UPathfinderItemTooltip::SetItemDetails(const FText& InName, EItemRarity InRarity, const FText& InDescription,
	const TArray<FPathfinderStatLine>& InStats, TSoftObjectPtr<UTexture2D> InIcon)
{
	ApplyNameAndRarity(InName, InRarity);

	if (DescriptionText)
	{
		DescriptionText->SetText(InDescription);
		DescriptionText->SetVisibility(InDescription.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}

	if (ItemIcon)
	{
		ItemIcon->SetItem(InIcon, InRarity, 1);
	}

	if (StatList)
	{
		// Tooltips show a handful of lines, so rebuilding the rows each time is cheap and simple.
		StatList->ClearChildren();
		if (StatRowClass)
		{
			for (const FPathfinderStatLine& Line : InStats)
			{
				if (UPathfinderStatRow* Row = CreateWidget<UPathfinderStatRow>(this, StatRowClass))
				{
					Row->SetStat(Line);
					StatList->AddChildToVerticalBox(Row);
				}
			}
		}
		StatList->SetVisibility(InStats.Num() > 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UPathfinderItemTooltip::ApplyNameAndRarity(const FText& InName, EItemRarity InRarity)
{
	const FSlateColor RarityColor(UPathfinderUIStyleLibrary::GetRarityTextColor(InRarity));

	if (NameText)
	{
		NameText->SetText(InName);
		NameText->SetColorAndOpacity(RarityColor);
	}
	if (RarityText)
	{
		RarityText->SetText(UPathfinderUIStyleLibrary::GetRarityDisplayName(InRarity));
		RarityText->SetColorAndOpacity(RarityColor);
	}
}
