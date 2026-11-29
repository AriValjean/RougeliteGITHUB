#include "UI/PathfinderMainMenuWidget.h"

#include "Engine/LocalPlayer.h"
#include "UI/PathfinderButtonBase.h"
#include "UI/PathfinderConfirmDialog.h"
#include "UI/PathfinderFrontEndStatics.h"
#include "UI/PathfinderUISubsystem.h"
#include "UI/PathfinderUITypes.h"

#define LOCTEXT_NAMESPACE "PathfinderMainMenu"

UPathfinderMainMenuWidget::UPathfinderMainMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InputConfig = EPathfinderWidgetInputMode::Menu;
	bIsBackHandler = false; // Back on the root menu does nothing
}

void UPathfinderMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Btn_Continue->OnClicked().AddUObject(this, &ThisClass::HandleContinue);
	Btn_NewGame->OnClicked().AddUObject(this, &ThisClass::HandleNewGame);
	Btn_Options->OnClicked().AddUObject(this, &ThisClass::HandleOptions);
	Btn_Quit->OnClicked().AddUObject(this, &ThisClass::HandleQuit);
}

void UPathfinderMainMenuWidget::NativeOnActivated()
{
	// Re-check every time the menu comes back (e.g. after closing Options).
	bHasSave = UPathfinderFrontEndStatics::HasSaveGame(this);
	Btn_Continue->SetVisibility(bHasSave ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	Super::NativeOnActivated();
}

UWidget* UPathfinderMainMenuWidget::NativeGetDesiredFocusTarget() const
{
	return bHasSave ? Btn_Continue.Get() : Btn_NewGame.Get();
}

void UPathfinderMainMenuWidget::HandleContinue()
{
	UPathfinderFrontEndStatics::OpenCampLevel(this);
}

void UPathfinderMainMenuWidget::HandleNewGame()
{
	if (!bHasSave)
	{
		UPathfinderFrontEndStatics::StartNewGame(this);
		return;
	}

	if (UPathfinderConfirmDialog* Dialog = UPathfinderFrontEndStatics::ShowConfirmDialog(GetOwningPlayer(),
		LOCTEXT("NewGameTitle", "Start a New Game?"),
		LOCTEXT("NewGameMessage", "This erases all saved progress: Memoria, upgrades, weapons and materials."),
		LOCTEXT("NewGameConfirm", "Erase and Start"),
		LOCTEXT("Cancel", "Cancel")))
	{
		Dialog->OnDialogResult.AddDynamic(this, &ThisClass::HandleNewGameConfirmed);
	}
}

void UPathfinderMainMenuWidget::HandleNewGameConfirmed(bool bConfirmed)
{
	if (bConfirmed)
	{
		UPathfinderFrontEndStatics::StartNewGame(this);
	}
}

void UPathfinderMainMenuWidget::HandleOptions()
{
	if (!OptionsScreenClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("Main menu: Options Screen Class not set yet."));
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

void UPathfinderMainMenuWidget::HandleQuit()
{
	if (UPathfinderConfirmDialog* Dialog = UPathfinderFrontEndStatics::ShowConfirmDialog(GetOwningPlayer(),
		LOCTEXT("QuitTitle", "Quit Game?"),
		LOCTEXT("QuitMessage", "Your progress is saved."),
		LOCTEXT("QuitConfirm", "Quit"),
		LOCTEXT("Cancel", "Cancel")))
	{
		Dialog->OnDialogResult.AddDynamic(this, &ThisClass::HandleQuitConfirmed);
	}
}

void UPathfinderMainMenuWidget::HandleQuitConfirmed(bool bConfirmed)
{
	if (bConfirmed)
	{
		UPathfinderFrontEndStatics::QuitToDesktop(this, GetOwningPlayer());
	}
}

#undef LOCTEXT_NAMESPACE
