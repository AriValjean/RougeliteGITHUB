// Project Settings → Game → Pathfinder UI. Holds the layout class, front-end levels, the audio assets
// the options menu drives, and the rarity colors every item widget uses.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Items/ItemDefinition.h"
#include "PathfinderUISettings.generated.h"

class UPathfinderPrimaryLayout;
class UPathfinderConfirmDialog;
class USoundMix;
class USoundClass;
class UWorld;

/** How one rarity looks in the UI. Frame = slot/card/tooltip border; Text = item name and rarity label. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FPathfinderRarityStyle
{
	GENERATED_BODY()

	/** Border of item slots, cards and tooltips. Set with the color picker's Hex sRGB field. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	FLinearColor FrameColor = FLinearColor::White;

	/** Item names and rarity labels. A lighter tint of the frame where the frame color is too dark to read
	 *  as text on the panel (contrast at least 4.5:1 against #393E41). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	FLinearColor TextColor = FLinearColor::White;

	/** Shown on rarity labels, e.g. "Legendary". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity")
	FText DisplayName;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Pathfinder UI"))
class PATHFINDEROTHEREARTH_API UPathfinderUISettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPathfinderUISettings();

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

	/** One entry per rarity. Defaults come from the UI style guide; edits here are saved to DefaultGame.ini.
	 *  Read them in widgets with Get Rarity Style / Get Rarity Frame Color / Get Rarity Text Color. */
	UPROPERTY(Config, EditAnywhere, Category = "Rarity")
	TMap<EItemRarity, FPathfinderRarityStyle> RarityStyles;
};
