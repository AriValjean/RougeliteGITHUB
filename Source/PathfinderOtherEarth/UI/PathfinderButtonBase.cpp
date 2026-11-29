#include "UI/PathfinderButtonBase.h"

#include "CommonTextBlock.h"

void UPathfinderButtonBase::NativePreConstruct()
{
	Super::NativePreConstruct();
	RefreshLabel(); // Pre Construct also runs in the Designer, so the label previews there.
}

void UPathfinderButtonBase::SetButtonText(const FText& InText)
{
	ButtonText = InText;
	RefreshLabel();
}

void UPathfinderButtonBase::RefreshLabel()
{
	if (Txt_Label)
	{
		Txt_Label->SetText(ButtonText);
	}
}
