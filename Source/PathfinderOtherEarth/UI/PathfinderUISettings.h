// Project Settings → Game → Pathfinder UI. Holds the layout class, front-end levels and the audio assets
// the options menu drives.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PathfinderUISettings.generated.h"

class UPathfinderPrimaryLayout;
class UPathfinderConfirmDialog;
class USoundMix;
class USoundClass;
class UWorld;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Pathfinder UI"))
class PATHFINDEROTHEREARTH_API UPathfinderUISettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	static const UPathfinderUISettings* Get() { return GetDefault<UPathfinderUISettings>(); }

	/** Widget Blueprint (child of PathfinderPrimaryLayout) created once per player and added to the screen. */
	UPROPERTY(Config, EditAnywhere, Category = "Layout")
	TSoftClassPtr<UPathfinderPrimaryLayout> PrimaryLayoutClass;

	/** Widget Blueprint (child of PathfinderConfirmDialog) used for every Yes/No popup. */
	UPROPERTY(Config, EditAnywhere, Category = "Layout")
	TSoftClassPtr<UPathfinderConfirmDialog> ConfirmDialogClass;

	/** Level the game boots into and that "Quit to Main Menu" opens. */
	UPROPERTY(Config, EditAnywhere, Category = "Front End")
	TSoftObjectPtr<UWorld> MainMenuLevel;

	/** Level that Continue / New Game open. */
	UPROPERTY(Config, EditAnywhere, Category = "Front End")
	TSoftObjectPtr<UWorld> CampLevel;

	/** Sound Mix the options menu uses to set class volumes. */
	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<USoundMix> SettingsSoundMix;

	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<USoundClass> MasterSoundClass;

	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<USoundClass> MusicSoundClass;

	UPROPERTY(Config, EditAnywhere, Category = "Audio")
	TSoftObjectPtr<USoundClass> SfxSoundClass;
};
