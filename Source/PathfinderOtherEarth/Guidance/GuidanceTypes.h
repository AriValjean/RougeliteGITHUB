// GuidanceTypes.h
// Shared by everything that shows the player the way: compass, exit symbols and the hit arrow.
// Rules: Docs/LevelDesignDecisions.md, section 6.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GuidanceTypes.generated.h"

/** What an exit (or a character) is marked with, in the world and on the compass. New values are only ever added at the END. */
UENUM(BlueprintType)
enum class EGuideSymbol : uint8
{
	None,
	Combat,
	Shop,		// also the merchant
	Elite,		// used when the room has no Encounter Icon of its own
	Boss,		// used when the room has no Encounter Icon of its own
	Encounter,
	NextStage UMETA(DisplayName = "Next Stage"),
	Camp,
	Cave		// the cave mouth
};

/** Every number of the compass, the exit symbols and the hit arrow. DT_GuidanceCPP, row "Default". */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FGuidanceRow : public FTableRowBase
{
	GENERATED_BODY()

	// ---------- Compass (sizes in pixels at 1080p) ----------

	/** Degrees from the middle of the bar to each end. Anything further to the side waits at the nearer end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Compass", meta = (ClampMin = "10.0", ClampMax = "180.0"))
	float CompassHalfAngle = 90.f;

	/** Degrees between two tick marks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Compass", meta = (ClampMin = "5.0"))
	float CompassTickSpacing = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Compass", meta = (ClampMin = "1.0"))
	float ExitIconSize = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Compass", meta = (ClampMin = "1.0"))
	float ChestIconSize = 26.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Compass", meta = (ClampMin = "1.0"))
	float EnemyDotSize = 9.f;

	/** How much bigger a marker is when the player is within Near Distance (1.4 = 40% bigger). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Compass", meta = (ClampMin = "1.0"))
	float NearScale = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Compass", meta = (ClampMin = "0.0", Units = "cm"))
	float NearDistance = 500.f;

	/** From here on markers have their normal size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Compass", meta = (ClampMin = "1.0", Units = "cm"))
	float FarDistance = 4000.f;

	/** How visible chests are during the fight (1 = as clear as after it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Compass", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ChestFightOpacity = 0.35f;

	// ---------- Exit symbols ----------

	/** Width and height of the symbol in the world. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit Symbols", meta = (ClampMin = "10.0", Units = "cm"))
	float SymbolSize = 220.f;

	/** Above 1 makes it glow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit Symbols", meta = (ClampMin = "0.1"))
	float SymbolBrightness = 2.f;

	/** The room's name shows when the player is this close to the exit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit Symbols", meta = (ClampMin = "0.0", Units = "cm"))
	float NameDistance = 1200.f;

	/** Only for portals without an Exit Symbol in their room: how high above the portal one appears. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit Symbols", meta = (ClampMin = "0.0", Units = "cm"))
	float HeightAbovePortal = 400.f;

	/** Cyan light on an open exit. 0 = no light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit Symbols", meta = (ClampMin = "0.0"))
	float LightIntensity = 20000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exit Symbols", meta = (ClampMin = "0.0", Units = "cm"))
	float LightRadius = 1200.f;

	// ---------- Hit arrow (sizes in pixels at 1080p) ----------

	/** Seconds the arrow stays after a hit from off screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Arrow", meta = (ClampMin = "0.1", Units = "s"))
	float HitArrowTime = 1.5f;

	/** The last part of that time, in which it fades out. Also used when the player turns toward the attacker. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Arrow", meta = (ClampMin = "0.01", Units = "s"))
	float HitArrowFadeTime = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Arrow", meta = (ClampMin = "1.0"))
	float HitArrowSize = 72.f;

	/** Distance between the middle of the arrow and the screen edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Arrow", meta = (ClampMin = "0.0"))
	float HitArrowMargin = 80.f;
};

/** The rules behind the widgets, without any widget, so they can be tested. */
struct PATHFINDEROTHEREARTH_API FGuidanceMath
{
	/** Place on the compass bar: 0 = straight ahead, -1 / 1 = left / right end. Everything beyond an end waits at the nearer one. */
	static float CompassPosition(float ViewYaw, float TargetYaw, float HalfAngle);

	/** 1 when far away, up to Row.NearScale when close. */
	static float DistanceScale(float Distance, const FGuidanceRow& Row);

	/** Point near the edge of a screen. Angle: 0 = up (ahead of the player), 90 = right, 180 = down (behind). */
	static FVector2D EdgePoint(float AngleDegrees, const FVector2D& ScreenSize, float Margin);

	/** True once the player walked out through a doorway, into the passage that leads to its portal. Outward points out of the arena. */
	static bool IsInPassage(const FVector& Player, const FVector& Doorway, const FVector& Outward, const FVector& Portal);
};
