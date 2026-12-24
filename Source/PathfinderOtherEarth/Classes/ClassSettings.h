// ClassSettings.h
// Project Settings > Game > Classes and Origins. Points the class names and the origin system at their tables.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/DeveloperSettings.h"
#include "ClassSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Classes and Origins"))
class PATHFINDEROTHEREARTH_API UPathfinderClassSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** DT_ClassDefinitionsCPP (row struct: ClassDefinition). Its Display Name is the only class name players see. */
	UPROPERTY(Config, EditAnywhere, Category = "Tables", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.ClassDefinition"))
	TSoftObjectPtr<UDataTable> ClassTable;

	/** DT_SubclassesCPP (row struct: SubclassDefinition). Its Display Name is the only subclass name players see. */
	UPROPERTY(Config, EditAnywhere, Category = "Tables", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.SubclassDefinition"))
	TSoftObjectPtr<UDataTable> SubclassTable;

	/** DT_OriginsCPP (row struct: OriginRow). */
	UPROPERTY(Config, EditAnywhere, Category = "Tables", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.OriginRow"))
	TSoftObjectPtr<UDataTable> OriginTable;
};
