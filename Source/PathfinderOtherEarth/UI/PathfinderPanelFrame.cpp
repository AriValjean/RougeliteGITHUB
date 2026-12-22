#include "UI/PathfinderPanelFrame.h"

#include "CommonButtonBase.h"
#include "CommonTextBlock.h"

void UPathfinderPanelFrame::NativePreConstruct()
{
	Super::NativePreConstruct();
	Refresh();
}

void UPathfinderPanelFrame::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (CloseButton)
	{
		CloseButton->OnClicked().AddUObject(this, &ThisClass::HandleCloseClicked);
	}
}

void UPathfinderPanelFrame::SetTitle(const FText& InTitle)
{
	Title = InTitle;
	Refresh();
}

void UPathfinderPanelFrame::HandleCloseClicked()
{
	OnCloseRequested.Broadcast();
}

void UPathfinderPanelFrame::Refresh()
{
	if (TitleText)
	{
		TitleText->SetText(Title);
	}
	if (CloseButton)
	{
		CloseButton->SetVisibility(bShowCloseButton ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}
