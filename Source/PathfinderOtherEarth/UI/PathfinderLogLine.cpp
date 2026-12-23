#include "UI/PathfinderLogLine.h"

#include "CommonTextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "PathfinderLogLine"

void UPathfinderLogLine::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (bHasLine)
	{
		// Common Text applies its text style when it is built, which replaces the rarity color, so set it again here.
		Apply();
	}
}

void UPathfinderLogLine::NativeConstruct()
{
	Super::NativeConstruct();
	StartHold();
}

void UPathfinderLogLine::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Timer);
	}
	Super::NativeDestruct();
}

void UPathfinderLogLine::SetLine(FName InKey, const FText& InPrefix, const FText& InName, const FLinearColor& InNameColor, int32 InCount)
{
	Key = InKey;
	Prefix = InPrefix;
	ItemName = InName;
	NameColor = InNameColor;
	Count = FMath::Max(1, InCount);
	bHasLine = true;
	Apply();
}

void UPathfinderLogLine::AddCount(int32 InCount)
{
	Count += FMath::Max(0, InCount);
	Apply();
	StartHold();
}

void UPathfinderLogLine::Apply()
{
	if (PrefixText)
	{
		PrefixText->SetText(Prefix);
	}
	if (NameText)
	{
		NameText->SetText(Count > 1 ? FText::Format(LOCTEXT("NameAndCount", "{0} x{1}"), ItemName, FText::AsNumber(Count)) : ItemName);
		NameText->SetColorAndOpacity(FSlateColor(NameColor));
	}
}

void UPathfinderLogLine::StartHold()
{
	SetRenderOpacity(1.f);
	if (UWorld* World = GetWorld())
	{
		// World timers stop while the game is paused, so a line isn't used up behind an open menu.
		World->GetTimerManager().ClearTimer(Timer);
		World->GetTimerManager().SetTimer(Timer, this, &UPathfinderLogLine::StartFade, HoldTime, false);
	}
}

void UPathfinderLogLine::StartFade()
{
	FadeLeft = FadeTime;
	StepFade();
}

void UPathfinderLogLine::StepFade()
{
	UWorld* World = GetWorld();
	FadeLeft -= World ? World->GetDeltaSeconds() : FadeTime;
	if (!World || FadeLeft <= 0.f)
	{
		RemoveFromParent();
		return;
	}
	SetRenderOpacity(FMath::Clamp(FadeLeft / FadeTime, 0.f, 1.f));
	Timer = World->GetTimerManager().SetTimerForNextTick(this, &UPathfinderLogLine::StepFade);
}

#undef LOCTEXT_NAMESPACE
