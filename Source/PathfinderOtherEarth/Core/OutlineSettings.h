// OutlineSettings.h
// Project Settings → Game → Outlines. The outline look shared by every level, and the number each kind of object writes
// so the outline material knows which color to use (saved to DefaultGame.ini).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "OutlineSettings.generated.h"

class UMaterialInterface;

/** What an outlined object is. Decides its line color. */
UENUM(BlueprintType)
enum class EOutlineKind : uint8
{
	Hero,  // the player and their weapons
	Enemy, // enemies, elites and bosses
	Loot   // chests and health shards
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Outlines"))
class PATHFINDEROTHEREARTH_API UPathfinderOutlineSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPathfinderOutlineSettings();

	static const UPathfinderOutlineSettings* Get() { return GetDefault<UPathfinderOutlineSettings>(); }

	/** The number this kind writes to Custom Depth Stencil. */
	int32 GetStencil(EOutlineKind Kind) const;

	/** Post-process material that draws the lines in every level. Line widths and colors are set in the material. Empty = no outlines. */
	UPROPERTY(Config, EditAnywhere, Category = "Outlines")
	TSoftObjectPtr<UMaterialInterface> OutlineMaterial;

	// The material picks the color from these numbers: 1 = hero, 2 = enemy, 3 and up = loot. Change them only together with M_PP_Outline.

	UPROPERTY(Config, EditAnywhere, Category = "Stencil Numbers", meta = (ClampMin = "1", ClampMax = "255"))
	int32 HeroStencil = 1;

	UPROPERTY(Config, EditAnywhere, Category = "Stencil Numbers", meta = (ClampMin = "1", ClampMax = "255"))
	int32 EnemyStencil = 2;

	UPROPERTY(Config, EditAnywhere, Category = "Stencil Numbers", meta = (ClampMin = "1", ClampMax = "255"))
	int32 LootStencil = 3;
};
