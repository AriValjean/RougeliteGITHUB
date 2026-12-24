// OriginTypes.h
// Row struct for DT_OriginsCPP: one starseed origin per row (Pleiadian, Sirian, ...).
//
// Row name = origin ID. It is saved and used by dialogue conditions, so don't rename a row; change its Display Name instead.
// An origin is flavor plus one small perk. It has no downside and never changes the class's base stats.

#pragma once

#include "CoreMinimal.h"
#include "Accessory/AccessoryTypes.h"    // FStatModifier
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "OriginTypes.generated.h"

USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FOriginRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Origin")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Origin", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Origin")
	TSoftObjectPtr<UTexture2D> Icon;

	/** Untick to keep an unfinished origin out of the random pick. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Origin")
	bool bCanBeRolled = true;

	/** The perk: one small bonus. Uses Base Value only (Per Stack Value is ignored). Percent mode: 0.05 = +5%. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perk")
	TArray<FStatModifier> StatModifiers;
};
