// ClassNameLibrary.h
// The one place that turns a class or subclass into the name players see.
//
//   Classes:    DT_ClassDefinitionsCPP -> Display Name
//   Subclasses: DT_SubclassesCPP       -> Display Name
//
// Never show the enum's own name in the UI, and never rename the enum entries or their DisplayName: they are internal IDs
// (BFL_ClassUtils finds table rows with them, and saves and tables store them). List of both names: Docs/ClassNames.md.

#pragma once

#include "CoreMinimal.h"
#include "Items/PathfinderTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ClassNameLibrary.generated.h"

UCLASS()
class PATHFINDEROTHEREARTH_API UPathfinderClassNameLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** The class name players see. Use this in every widget instead of Enum to String. Empty for None. */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|Classes")
	static FText GetClassDisplayName(ECharacterClass CharacterClass);

	/** The subclass name players see. Empty for None. */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|Classes")
	static FText GetSubclassDisplayName(ESubclass Subclass);
};
