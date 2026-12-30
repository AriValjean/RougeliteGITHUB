// LookSettings.h
// Project Settings → Game → Look. Saved to DefaultGame.ini.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LookSettings.generated.h"

class UMaterialParameterCollection;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Look"))
class PATHFINDEROTHEREARTH_API UPathfinderLookSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPathfinderLookSettings();

	static const UPathfinderLookSettings* Get() { return GetDefault<UPathfinderLookSettings>(); }

	/** Material Parameter Collection read by every environment material: NightAmount (0 day, 1 night) and SunDirection. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	TSoftObjectPtr<UMaterialParameterCollection> MaterialValues;
};
