#include "UI/PathfinderActivatableWidget.h"

#include "Engine/LocalPlayer.h"
#include "UI/PathfinderUISubsystem.h"

TOptional<FUIInputConfig> UPathfinderActivatableWidget::GetDesiredInputConfig() const
{
	switch (InputConfig)
	{
	case EPathfinderWidgetInputMode::GameAndMenu:
		return FUIInputConfig(ECommonInputMode::All, GameMouseCaptureMode);
	case EPathfinderWidgetInputMode::Game:
		return FUIInputConfig(ECommonInputMode::Game, GameMouseCaptureMode);
	case EPathfinderWidgetInputMode::Menu:
		return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
	case EPathfinderWidgetInputMode::Default:
	default:
		return TOptional<FUIInputConfig>();
	}
}

void UPathfinderActivatableWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	if (bPauseGameWhileActive && !bHoldingPause)
	{
		if (ULocalPlayer* LocalPlayer = GetOwningLocalPlayer())
		{
			if (UPathfinderUISubsystem* UI = LocalPlayer->GetSubsystem<UPathfinderUISubsystem>())
			{
				UI->AddPauseRequest();
				bHoldingPause = true;
			}
		}
	}
}

void UPathfinderActivatableWidget::NativeOnDeactivated()
{
	ReleasePause();
	Super::NativeOnDeactivated();
}

void UPathfinderActivatableWidget::NativeDestruct()
{
	// Safety net: never leave the game paused by a widget that no longer exists.
	ReleasePause();
	Super::NativeDestruct();
}

void UPathfinderActivatableWidget::ReleasePause()
{
	if (!bHoldingPause)
	{
		return;
	}
	bHoldingPause = false;

	if (ULocalPlayer* LocalPlayer = GetOwningLocalPlayer())
	{
		if (UPathfinderUISubsystem* UI = LocalPlayer->GetSubsystem<UPathfinderUISubsystem>())
		{
			UI->RemovePauseRequest();
		}
	}
}
