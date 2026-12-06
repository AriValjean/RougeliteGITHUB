// StatusEffectTypes.h
// The status effect enum and the DT_StatusEffectsCPP row.
// Kept in its own header so the Status Effect component and the Status Effect settings can both use them.
//
// STANDARD VALUES: every effect has ONE strength for the whole game, stored in DT_StatusEffectsCPP
// (set in Project Settings > Game > Status Effects). Skills and weapons only choose WHICH effect and
// for HOW LONG; they never pass their own strength. Row Name = the enum name:
//   Slow, Stun, Root, Stagger, Taunt, ArmorBreak, Weaken
//
// Drop into: Source/PathfinderOtherEarth/Combat/StatusEffectTypes.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "StatusEffectTypes.generated.h"

class UTexture2D;

/** Moved here from StatusEffectComponent.h (same module, so Blueprints that use it keep working). */
UENUM(BlueprintType)
enum class EStatusEffect : uint8
{
	Slow,
	Stun,
	Root,
	Stagger,
	Taunt,
	ArmorBreak UMETA(DisplayName = "Armor Break"),
	Weaken
};

/** One row in DT_StatusEffectsCPP. Row Name = the EStatusEffect name (e.g. ArmorBreak). */
USTRUCT(BlueprintType)
struct FStatusEffectDefinition : public FTableRowBase
{
	GENERATED_BODY()

	/** Shown in tooltips / overhead icons (later). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status Effect")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status Effect", meta = (MultiLine = true))
	FText Description;

	/** Optional icon for status UI (later). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status Effect")
	TSoftObjectPtr<UTexture2D> Icon;

	/**
	 * The standard strength, as a fraction:
	 *   Slow        0.25 = 25% slower (capped at 0.95)
	 *   Armor Break 0.3  = 30% less Defense
	 *   Weaken      0.4  = 40% less healing received
	 * Ignored by Stun, Root, Stagger and Taunt (those only have a duration).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status Effect", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Magnitude = 0.f;
};
