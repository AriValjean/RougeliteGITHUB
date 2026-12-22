#include "UI/PathfinderUISubsystem.h"

#include "Blueprint/UserWidget.h"
#include "CommonActivatableWidget.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Settings/PathfinderGameUserSettings.h"
#include "UI/PathfinderPrimaryLayout.h"
#include "UI/PathfinderUISettings.h"

UPathfinderPrimaryLayout* UPathfinderUISubsystem::InitializeLayout(APlayerController* PlayerController)
{
	if (!PlayerController || !PlayerController->IsLocalController())
	{
		return nullptr;
	}

	// Already built for this level.
	if (Layout.IsValid() && Layout->GetWorld() == PlayerController->GetWorld() && Layout->IsInViewport())
	{
		return Layout.Get();
	}

	// New level: any pause from the previous level is gone.
	PauseRequests = 0;

	const TSubclassOf<UPathfinderPrimaryLayout> LayoutClass = UPathfinderUISettings::Get()->PrimaryLayoutClass.LoadSynchronous();
	if (!LayoutClass)
	{
		UE_LOG(LogTemp, Error, TEXT("Pathfinder UI: set Primary Layout Class in Project Settings > Game > Pathfinder UI."));
		return nullptr;
	}

	UPathfinderPrimaryLayout* NewLayout = CreateWidget<UPathfinderPrimaryLayout>(PlayerController, LayoutClass);
	if (NewLayout)
	{
		// Add To Viewport, not Add To Player Screen: the player screen section draws below everything in the viewport,
		// whatever its Z order, so the HUD would cover the menus. High Z order keeps menus above the HUD.
		NewLayout->AddToViewport(1000);
		Layout = NewLayout;
	}

	// Saved volumes apply per world, so re-apply on every level.
	if (UPathfinderGameUserSettings* Settings = UPathfinderGameUserSettings::GetPathfinderGameUserSettings())
	{
		Settings->ApplyAudioSettings();
	}

	return NewLayout;
}

UCommonActivatableWidget* UPathfinderUISubsystem::PushWidgetToLayer(FGameplayTag LayerTag,
	TSubclassOf<UCommonActivatableWidget> WidgetClass)
{
	if (!Layout.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("Pathfinder UI: PushWidgetToLayer called before InitializeLayout."));
		return nullptr;
	}
	return Layout->PushWidgetToLayer(LayerTag, WidgetClass);
}

bool UPathfinderUISubsystem::IsAnyMenuOpen() const
{
	return Layout.IsValid() && Layout->IsAnyMenuOpen();
}

void UPathfinderUISubsystem::AddPauseRequest()
{
	++PauseRequests;
	ApplyPause();
}

void UPathfinderUISubsystem::RemovePauseRequest()
{
	PauseRequests = FMath::Max(0, PauseRequests - 1);
	ApplyPause();
}

void UPathfinderUISubsystem::ApplyPause()
{
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	APlayerController* PC = LocalPlayer ? LocalPlayer->PlayerController.Get() : nullptr;
	if (PC)
	{
		UGameplayStatics::SetGamePaused(PC, PauseRequests > 0);
	}
}
