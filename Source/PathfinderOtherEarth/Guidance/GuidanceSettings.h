// GuidanceSettings.h
// Project Settings → Game → Guidance. Pictures and colors of the compass, exit symbols and hit arrow (saved to DefaultGame.ini).
// The numbers are in DT_GuidanceCPP.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Guidance/GuidanceTypes.h"
#include "GuidanceSettings.generated.h"

class UTexture2D;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Guidance"))
class PATHFINDEROTHEREARTH_API UPathfinderGuidanceSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPathfinderGuidanceSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }
	static const UPathfinderGuidanceSettings* Get() { return GetDefault<UPathfinderGuidanceSettings>(); }

	/** Row "Default" of the table, or the built-in numbers if it is missing. */
	static FGuidanceRow GetNumbers();

	/** The picture of a symbol, loaded. Null if none is set. */
	static UTexture2D* LoadSymbol(EGuideSymbol Symbol);

	UPROPERTY(Config, EditAnywhere, Category = "Data Tables", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.GuidanceRow"))
	TSoftObjectPtr<UDataTable> GuidanceTable;

	/** White pictures with a transparent background: they are colored with Exit Color. */
	UPROPERTY(Config, EditAnywhere, Category = "Pictures")
	TMap<EGuideSymbol, TSoftObjectPtr<UTexture2D>> SymbolIcons;

	/** White picture, colored with Chest Color. */
	UPROPERTY(Config, EditAnywhere, Category = "Pictures")
	TSoftObjectPtr<UTexture2D> ChestIcon;

	/** Points up. Shown in its own colors. */
	UPROPERTY(Config, EditAnywhere, Category = "Pictures")
	TSoftObjectPtr<UTexture2D> HitArrow;

	// Reserved colors (Level design decisions, section 6). Don't use them for scenery.

	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor ExitColor;

	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor ChestColor;

	UPROPERTY(Config, EditAnywhere, Category = "Colors")
	FLinearColor EnemyColor;
};
