#include "UI/PathfinderFrontEndStatics.h"

#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "UI/PathfinderConfirmDialog.h"
#include "UI/PathfinderUISettings.h"
#include "UI/PathfinderUISubsystem.h"
#include "UI/PathfinderUITypes.h"

namespace
{
	UPathfinderMetaSubsystem* GetMeta(const UObject* WorldContextObject)
	{
		const UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldContextObject);
		return GI ? GI->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr;
	}

	void OpenSoftLevel(const UObject* WorldContextObject, const TSoftObjectPtr<UWorld>& Level, const TCHAR* SettingName)
	{
		if (Level.IsNull())
		{
			UE_LOG(LogTemp, Error, TEXT("Pathfinder UI: set %s in Project Settings > Game > Pathfinder UI."), SettingName);
			return;
		}
		UGameplayStatics::OpenLevelBySoftObjectPtr(WorldContextObject, Level);
	}
}

bool UPathfinderFrontEndStatics::HasSaveGame(const UObject* WorldContextObject)
{
	const UPathfinderMetaSubsystem* Meta = GetMeta(WorldContextObject);
	return Meta && UGameplayStatics::DoesSaveGameExist(Meta->GetSaveSlotName(), 0);
}

void UPathfinderFrontEndStatics::StartNewGame(const UObject* WorldContextObject)
{
	if (UPathfinderMetaSubsystem* Meta = GetMeta(WorldContextObject))
	{
		Meta->ResetAllProgress();
	}
	OpenCampLevel(WorldContextObject);
}

void UPathfinderFrontEndStatics::OpenCampLevel(const UObject* WorldContextObject)
{
	OpenSoftLevel(WorldContextObject, UPathfinderUISettings::Get()->CampLevel, TEXT("Camp Level"));
}

void UPathfinderFrontEndStatics::OpenMainMenuLevel(const UObject* WorldContextObject)
{
	OpenSoftLevel(WorldContextObject, UPathfinderUISettings::Get()->MainMenuLevel, TEXT("Main Menu Level"));
}

void UPathfinderFrontEndStatics::QuitToDesktop(const UObject* WorldContextObject, APlayerController* PlayerController)
{
	UKismetSystemLibrary::QuitGame(WorldContextObject, PlayerController, EQuitPreference::Quit, false);
}

UPathfinderConfirmDialog* UPathfinderFrontEndStatics::ShowConfirmDialog(APlayerController* PlayerController, FText Title,
	FText Message, FText ConfirmLabel, FText CancelLabel)
{
	ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	UPathfinderUISubsystem* UI = LocalPlayer ? LocalPlayer->GetSubsystem<UPathfinderUISubsystem>() : nullptr;
	if (!UI)
	{
		return nullptr;
	}

	const TSubclassOf<UPathfinderConfirmDialog> DialogClass = UPathfinderUISettings::Get()->ConfirmDialogClass.LoadSynchronous();
	if (!DialogClass)
	{
		UE_LOG(LogTemp, Error, TEXT("Pathfinder UI: set Confirm Dialog Class in Project Settings > Game > Pathfinder UI."));
		return nullptr;
	}

	UPathfinderConfirmDialog* Dialog = Cast<UPathfinderConfirmDialog>(UI->PushWidgetToLayer(PathfinderUITags::Layer_Modal, DialogClass));
	if (Dialog)
	{
		Dialog->SetupDialog(Title, Message, ConfirmLabel, CancelLabel);
	}
	return Dialog;
}
