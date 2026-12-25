// AccessoryTypes.h
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryTypes.h
//
// Data types for the accessory system.
//   FStatModifier  -> replaces Blueprint struct S_StatModifier
//   FAccessoryData -> replaces Blueprint struct S_Accessory (row struct for DT_AccessoriesCPP)
//   EShopCategory  -> which shop card an accessory can appear on
//
// Pool rules (read by UAccessoryManagerComponent::RollChestAccessory / RollShopAccessory):
//   - Allowed Classes / Allowed Subclasses empty = anyone can get it. Filled = only those.
//   - Required Tags: can't roll until the player holds accessories granting ALL of these tags
//     (conditional accessories, e.g. skill crit chance needs Skill.CanCrit from Ars Letalis).
//   - Max Stacks reached = leaves the pool.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "GameplayTagContainer.h"
#include "Items/ItemDefinition.h"        // EItemRarity
#include "Stats/PathfinderStatTypes.h"   // ECharacterStatType, EModifierMode
#include "Items/PathfinderTypes.h"       // FSkillModifier
#include "AccessoryTypes.generated.h"

class UAccessoryEffect;
class UNiagaraSystem;
class USoundBase;

/** Which shop card an accessory belongs to. New values go at the END so existing rows keep theirs. */
UENUM(BlueprintType)
enum class EShopCategory : uint8
{
	None	UMETA(DisplayName = "None"),		// not sold in the shop (or not categorized yet)
	Ranged	UMETA(DisplayName = "Ranged"),		// card 1: triggers on the ranged attack slot
	Melee	UMETA(DisplayName = "Melee"),		// card 2: triggers on the melee attack slot
	Stat	UMETA(DisplayName = "Stat"),		// card 3: pure stat boost
	Ability	UMETA(DisplayName = "Ability")		// card 4 (stage 3+): basic-ability modification
};

/**
 * One stat change granted by an accessory.
 * First pickup applies BaseValue; every extra stack applies PerStackValue.
 */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FStatModifier
{
	GENERATED_BODY()

	/** Which stat this modifies. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat Modifier")
	ECharacterStatType StatType = ECharacterStatType::MaxHealth;

	/** Flat or Percent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat Modifier")
	EModifierMode Mode = EModifierMode::Flat;

	/** Applied the first time the accessory is picked up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat Modifier")
	float BaseValue = 0.f;

	/** Applied for each additional stack after the first. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat Modifier")
	float PerStackValue = 0.f;
};

/**
 * Row struct for the accessory data table.
 * Row Name is the canonical accessory ID (ItemID is kept so existing
 * Blueprint code that reads it keeps working).
 */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FAccessoryData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory")
	FName ItemID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory", meta = (MultiLine = true))
	FText Description;

	/** Soft ref so loading the table doesn't load every icon. Use Set Brush from Soft Texture in UMG. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory")
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory")
	EItemRarity Rarity = EItemRarity::Common;

	/** Weight used by the loot roll when picking inside a rarity tier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Loot", meta = (ClampMin = "0.0"))
	float DropWeight = 1.f;

	/** Can this accessory come out of chests? */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Loot")
	bool bInChestPool = true;

	/** Can this accessory be sold by the merchant? Also needs a Shop Category. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Loot")
	bool bInShopPool = false;

	/** Which shop card it appears on (Ranged / Melee / Stat / Ability). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Loot")
	EShopCategory ShopCategory = EShopCategory::None;

	/** Optional behaviour object. Leave empty for pure-stat accessories. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect")
	TSoftClassPtr<UAccessoryEffect> Effect;

	/** Only these classes can get it. Empty = every class. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Requirements")
	TArray<ECharacterClass> AllowedClasses;

	/** Only these subclasses can get it (so it can't roll before stage 3 advancement). Empty = no subclass needed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Requirements")
	TArray<ESubclass> AllowedSubclasses;

	/** The player must already have ALL of these tags (granted by other accessories) before this can roll. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Requirements")
	FGameplayTagContainer RequiredTags;

	/** Tags the player has while holding this accessory (e.g. Ars Letalis grants Skill.CanCrit). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect")
	FGameplayTagContainer GrantedTags;

	/** Max copies the player can hold. 0 = unlimited. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory", meta = (ClampMin = "0"))
	int32 MaxStacks = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Stats")
	TArray<FStatModifier> StatModifiers;

	/** Changes to class skills (dash distance, cooldowns...). Read by the Skill Component. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Skills")
	TArray<FSkillModifier> SkillModifiers;

	/** Free values for the Effect blueprint to read (damage, radius, etc.). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect")
	float Magnitude = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect")
	float PerStack = 0.f;

	/** Highest total an effect that grows may reach, in the same unit as Magnitude. 0 = no limit. Only read by effects that say so. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect", meta = (ClampMin = "0.0"))
	float MaxMagnitude = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Chance = 0.f;

	// Numbers for the effects in AccessoryEffects_*.h. Each effect says there which ones it reads; the others stay 0.

	/** A second strength (Frenzy Band: move speed. Thrice-Struck Bell: knockback). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect")
	float SecondMagnitude = 0.f;

	/** How long a buff or a "next hit" bonus lasts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect", meta = (ClampMin = "0.0", Units = "s"))
	float Duration = 0.f;

	/** Extra Duration for each copy after the first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect", meta = (ClampMin = "0.0", Units = "s"))
	float DurationPerStack = 0.f;

	/** How far it reaches. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect", meta = (ClampMin = "0.0", Units = "cm"))
	float Radius = 0.f;

	/** Seconds before it can work again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect", meta = (ClampMin = "0.0", Units = "s"))
	float InternalCooldown = 0.f;

	/** What has to be true first: a health fraction (0.9 = 90%), or for Frenzy Band the seconds the kills must fall in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect", meta = (ClampMin = "0.0"))
	float Threshold = 0.f;

	/** How many: hits, kills, dashes, stacks or targets. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect", meta = (ClampMin = "0"))
	int32 Count = 0;

	/** Effect played where it happens (explosion, lightning, shockwave). Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect", meta = (DisplayName = "Trigger FX"))
	TSoftObjectPtr<UNiagaraSystem> TriggerFX;

	/** Sound played where it happens. Optional. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Accessory|Effect")
	TSoftObjectPtr<USoundBase> TriggerSound;
};
