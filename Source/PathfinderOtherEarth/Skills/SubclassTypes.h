// SubclassTypes.h
// Row struct for DT_SubclassesCPP: one row per subclass.
//
// Row Name MUST match the ESubclass name exactly:
//   Daredevil, Assassin, Crossbowman, Deadeye, BattleMage, Monk, Paladin, DarkKnight
//
// Skills come from DT_ClassKitsCPP (the row with the same name, falling back to the base class skill
// for any slot that isn't built yet). This table holds what the stage 3 choice screen shows and the
// subclass stat bonus. The subclass passive will be added here later.
//
// Weapon Row: the weapon the player switches to when picking this subclass (a DT_WeaponDataCPP row with
// Owner Class = the parent class and Owner Subclass = this subclass). Lent for the run only: it is not
// added to the owned weapons, and the base class weapon comes back when the run ends. Empty = keep the class weapon.
//
// Drop into: Source/PathfinderOtherEarth/Skills/SubclassTypes.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Items/PathfinderTypes.h"       // ECharacterClass, ESubclass
#include "Accessory/AccessoryTypes.h"    // FStatModifier
#include "SubclassTypes.generated.h"

USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FSubclassDefinition : public FTableRowBase
{
	GENERATED_BODY()

	/** The base class this subclass belongs to. Only that class's subclass NPC offers it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subclass")
	ECharacterClass ParentClass = ECharacterClass::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subclass")
	FText DisplayName;

	/** Shown on the choice card (playstyle, what changes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subclass", meta = (MultiLine = true))
	FText Description;

	/** Soft ref so loading the table doesn't load every icon. Use Set Brush from Soft Texture in UMG. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subclass")
	TSoftObjectPtr<UTexture2D> Icon;

	/**
	 * Stat bonus while this subclass is active (whole run, removed on run end).
	 * Uses Base Value only; Per Stack Value is ignored. Applied as the "Subclass" source modifier,
	 * so it shows in the Stats tab with the accessory bonuses.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subclass|Stats")
	TArray<FStatModifier> StatModifiers;

	/** DT_WeaponDataCPP row equipped while this subclass is active (e.g. Wpn_Deadeye_Common_...). None = keep the class weapon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subclass|Weapon", meta = (DisplayName = "Weapon Row"))
	FName WeaponRow;
};
