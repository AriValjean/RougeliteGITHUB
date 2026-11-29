#include "UI/PathfinderPauseMenuWidget.h"

#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/GameplayStatics.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "UI/PathfinderButtonBase.h"
#include "UI/PathfinderConfirmDialog.h"
#include "UI/PathfinderFrontEndStatics.h"
#include "UI/PathfinderUISubsystem.h"
#include "UI/PathfinderUITypes.h"

#define LOCTEXT_NAMESPACE "PathfinderPauseMenu"

UPathfinderPauseMenuWidget::UPathfinderPauseMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InputConfig = EPathfinderWidgetInputMode::Menu;
	bPauseGameWhileActive = true;
	bIsBackHandler = true; // Escape / gamepad B = Resume
}

void UPathfinderPauseMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Btn_Resume->OnClicked().AddUObject(this, &ThisClass::HandleResume);
	Btn_Options->OnClicked().AddUObject(this, &ThisClass::HandleOptions);
	Btn_AbandonRun->OnClicked().AddUObject(this, &ThisClass::HandleAbandonRun);
	Btn_MainMenu->OnClicked().AddUObject(this, &ThisClass::HandleMainMenu);
	Btn_Quit->OnClicked().AddUObject(this, &ThisClass::HandleQuit);
}

void UPathfinderPauseMenuWidget::NativeOnActivated()
{
	bInRun = IsRunActive();
	Btn_AbandonRun->SetVisibility(bInRun ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	Btn_MainMenu->SetVisibility(bInRun ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);

	Super::NativeOnActivated();
}

bool UPathfinderPauseMenuWidget::NativeOnHandleBackAction()
{
	HandleResume();
	return true;
}

UWidget* UPathfinderPauseMenuWidget::NativeGetDesiredFocusTarget() const
{
	return Btn_Resume;
}

bool UPathfinderPauseMenuWidget::IsRunActive() const
{
	const UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
	const UPathfinderMetaSubsystem* Meta = GI ? GI->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr;
	return Meta && Meta->IsRunActive();
}

void UPathfinderPauseMenuWidget::HandleResume()
{
	DeactivateWidget(); // closes the menu and releases the pause
}

void UPathfinderPauseMenuWidget::HandleOptions()
{
	if (!OptionsScreenClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("Pause menu: Options Screen Class not set yet."));
		return;
	}

	if (ULocalPlayer* LocalPlayer = GetOwningLocalPlayer())
	{
		if (UPathfinderUISubsystem* UI = LocalPlayer->GetSubsystem<UPathfinderUISubsystem>())
		{
			UI->PushWidgetToLayer(PathfinderUITags::Layer_Menu, OptionsScreenClass);
		}
	}
}

void UPathfinderPauseMenuWidget::HandleAbandonRun()
{
	if (UPathfinderConfirmDialog* Dialog = UPathfinderFrontEndStatics::ShowConfirmDialog(GetOwningPlayer(),
		LOCTEXT("AbandonTitle", "Abandon Run?"),
		LOCTEXT("AbandonMessage", "You will return to camp. Gold and accessories from this run are lost; materials are kept."),
		LOCTEXT("AbandonConfirm", "Abandon"),
		LOCTEXT("Cancel", "Cancel")))
	{
		Dialog->OnDialogResult.AddDynamic(this, &ThisClass::HandleAbandonConfirmed);
	}
}

void UPathfinderPauseMenuWidget::HandleAbandonConfirmed(bool bConfirmed)
{
	if (!bConfirmed)
	{
		return;
	}

	DeactivateWidget();      // unpause first so the death flow can run
	OnAbandonRunConfirmed(); // Blueprint ends the run
}

void UPathfinderPauseMenuWidget::HandleMainMenu()
{
	UPathfinderFrontEndStatics::OpenMainMenuLevel(this);
}

void UPathfinderPauseMenuWidget::HandleQuit()
{
	const FText Message = bInRun
		? LOCTEXT("QuitRunMessage", "Your current run will be lost. Camp progress is saved.")
		: LOCTEXT("QuitCampMessage", "Your progress is saved.");

	if (UPathfinderConfirmDialog* Dialog = UPathfinderFrontEndStatics::ShowConfirmDialog(GetOwningPlayer(),
		LOCTEXT("QuitTitle", "Quit Game?"), Message,
		LOCTEXT("QuitConfirm", "Quit"),
		LOCTEXT("Cancel", "Cancel")))
	{
		Dialog->OnDialogResult.AddDynamic(this, &ThisClass::HandleQuitConfirmed);
	}
}

void UPathfinderPauseMenuWidget::HandleQuitConfirmed(bool bConfirmed)
{
	if (bConfirmed)
	{
		UPathfinderFrontEndStatics::QuitToDesktop(this, GetOwningPlayer());
	}
}

#undef LOCTEXT_NAMESPACE
