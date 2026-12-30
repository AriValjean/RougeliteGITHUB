// LookSettings.cpp

#include "Look/LookSettings.h"

#include "Materials/MaterialParameterCollection.h"

UPathfinderLookSettings::UPathfinderLookSettings()
{
	CategoryName = TEXT("Game");
	SectionName = TEXT("Look");
	MaterialValues = TSoftObjectPtr<UMaterialParameterCollection>(FSoftObjectPath(TEXT("/Game/Materials/Looks/MPC_Look.MPC_Look")));
}
