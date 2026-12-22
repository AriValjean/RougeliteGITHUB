#include "UI/PathfinderStatRow.h"

#include "CommonTextBlock.h"

void UPathfinderStatRow::NativePreConstruct()
{
	Super::NativePreConstruct();
	Refresh();
}

void UPathfinderStatRow::SetStat(const FPathfinderStatLine& InLine)
{
	Line = InLine;
	Refresh();
}

void UPathfinderStatRow::Refresh()
{
	if (LabelText)
	{
		LabelText->SetText(Line.Label);
	}
	if (ValueText)
	{
		ValueText->SetText(Line.Value);
	}
}
