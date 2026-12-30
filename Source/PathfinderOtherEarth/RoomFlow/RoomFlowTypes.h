// RoomFlowTypes.h
// Data types for the run's room flow: World -> Stage -> Room.
// Rows are edited in DT_WorldsCPP, DT_StagesCPP and DT_RoomsCPP.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Waves/WaveTypes.h"
#include "RoomFlowTypes.generated.h"

class ULookPreset;
class UWorld;
struct FRoomRow;

/** What happens when the player arrives in a room. New values are only ever added at the END (saved tables keep working). */
UENUM(BlueprintType)
enum class ERoomType : uint8
{
	Combat UMETA(DisplayName = "Combat"),
	Shop   UMETA(DisplayName = "Shop"),
	Boss   UMETA(DisplayName = "Boss"),
	Start  UMETA(DisplayName = "Start"),  // fixed first room of each stage; doesn't count toward the boss threshold
	NPC    UMETA(DisplayName = "NPC"),    // non-combat character encounter (Hades "!" door); none built yet
	Elite  UMETA(DisplayName = "Elite")   // one handcrafted level per elite (mini-boss)
};

/** Which part of a stage a room belongs to. Rooms of different areas are never mixed (rules: RoomPathPlanner.h).
 *  New values are only ever added at the END. */
UENUM(BlueprintType)
enum class ERoomArea : uint8
{
	Surface      UMETA(DisplayName = "Surface"),
	CaveEntrance UMETA(DisplayName = "Cave Entrance"), // a surface fight; one of its exits is the cave mouth
	Cave         UMETA(DisplayName = "Cave"),          // only after walking through the cave mouth
	CaveExit     UMETA(DisplayName = "Cave Exit")      // a surface fight; only right after leaving the cave
};

/** One choice a portal can offer. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FPortalOption
{
	GENERATED_BODY()

	/** The portal this option is for. An exit without an option stays closed. */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow")
	int32 PortalIndex = 0;

	/** Row name in DT_RoomsCPP. None when bEndsRun is true. */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow")
	FName RoomId;

	UPROPERTY(BlueprintReadOnly, Category = "Room Flow")
	ERoomType RoomType = ERoomType::Combat;

	/** True on the boss room's exit: using it moves to the next stage. */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow")
	bool bAdvancesStage = false;

	/** True on the last boss's exit: using it ends the run and returns to camp. */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow")
	bool bEndsRun = false;

	/** The cave mouth: the only way into the cave. */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow")
	bool bEntersCave = false;

	/** Leads out of the cave, to the cave exit room. */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow")
	bool bLeavesCave = false;

	/** The shop right before the boss: its only exit is the boss. */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow")
	bool bBossShop = false;

	/** Elite / Boss: who's behind this portal (from the room row). Empty for other rooms. */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow")
	FText EncounterName;

	/** Elite / Boss: the portal symbol (from the room row). */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow")
	TSoftObjectPtr<UTexture2D> EncounterIcon;

	/** The option for a portal, or null if that exit isn't offered. */
	static const FPortalOption* Find(const TArray<FPortalOption>& Options, int32 Index)
	{
		return Options.FindByPredicate([Index](const FPortalOption& Option) { return Option.PortalIndex == Index; });
	}
};

/** One World, e.g. World1: Forest -> Pantheon -> Castle -> Eden. Row name = World ID. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FWorldRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	FText DisplayName;

	/** Stage IDs in play order. Each must match a row name in DT_StagesCPP. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	TArray<FName> Stages;

	/** False = locked until progression unlocks it (e.g. World 2). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	bool bUnlockedByDefault = true;
};

/** Rules for one Stage (theme). Row name = Stage ID, e.g. Forest. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FStageRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage")
	FText DisplayName;

	/** Rooms to clear in this stage before the shop that leads to the boss. Fights, elites, early shops and cave rooms count. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage", meta = (ClampMin = "1"))
	int32 MinRoomsBeforeBoss = 3;

	/** Most exits of a room that open. A room with fewer portals opens all of them. The cave mouth comes on top of this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage", meta = (ClampMin = "1"))
	int32 MaxExits = 3;

	/** Chance (0-1) that a room offers an early shop. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Shop", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ShopChance = 0.35f;

	/** Early shops allowed. The shop right before the boss is always there and does not count. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Shop", meta = (ClampMin = "0"))
	int32 MaxShopsBeforeBoss = 1;

	/**
	 * Elite portals guaranteed per stage. If not reached by the last roll before the boss, that room's second exit is an
	 * Elite. Offered only: the first exit is always a fight, so the player can skip it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Elite", meta = (ClampMin = "0"))
	int32 MinElitesPerStage = 1;

	/** Most Elite portals that can be offered in this stage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Elite", meta = (ClampMin = "0"))
	int32 MaxElitesPerStage = 1;

	/** Chance (0-1) that a room offers an Elite before the guarantee kicks in (so it isn't always at the same spot). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Elite", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EliteChance = 0.35f;

	// ---------- Cave (stages with Cave Entrance and Cave rooms in DT_RoomsCPP) ----------

	/** Chance (0-1) that the cave mouth of the cave entrance room is open. Otherwise fallen rocks block it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Cave", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CaveOpenChance = 0.5f;

	/** The cave mouth can only be open in the first this many rooms of the stage, so a cave run doesn't get too long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Cave", meta = (ClampMin = "0"))
	int32 CaveEntranceMaxRoom = 4;

	/** Fights in the cave before the way out. With fewer unused cave fights, the way out comes earlier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Cave", meta = (ClampMin = "1"))
	int32 CaveFights = 3;

	/** Chance (0-1) that a cave room offers the cave shop, after the first cave fight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Cave", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CaveShopChance = 0.35f;

	/** Most cave shops offered in one cave visit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Cave", meta = (ClampMin = "0"))
	int32 MaxCaveShops = 1;

	/** Rooms to clear after the cave exit room before the shop that leads to the boss. Shops don't count. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Cave", meta = (ClampMin = "0"))
	int32 RoomsAfterCave = 1;

	// ---------- Waves ----------

	/**
	 * Credits per wave: entry 0 = the stage's first combat room, 1 = the second, and so on (the last entry repeats).
	 * Each room rolls a number in its range. Empty = Base Credits Per Wave (BP_RoomDirector) x the difficulty multiplier.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Waves")
	TArray<FRoomBudgetRange> RoomBudgets;

	/** Chance (0-1) that a combat room has a Champion. 0 = never in this stage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Waves", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ChampionChance = 0.f;

	/** Combat rooms that must be cleared in this stage before Champions can appear (1 = from the second one). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Waves", meta = (ClampMin = "0"))
	int32 ChampionMinRoom = 1;

	// ---------- Look (Claude Doc "Aesthetic guide") ----------

	/** Sky, light and colors of the stage's first rooms. Empty = every room keeps the Look of its own Look Director. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Look")
	TSoftObjectPtr<ULookPreset> DayLook;

	/** From Night From Room on. Empty = the stage stays day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Look")
	TSoftObjectPtr<ULookPreset> NightLook;

	/** Cave rooms, by day and by night. Empty = they look like the other rooms. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Look")
	TSoftObjectPtr<ULookPreset> CaveLook;

	/** The first night room: 4 = day until three rooms are cleared (the start room doesn't count). The boss is always at night. 0 = never night. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage|Look", meta = (ClampMin = "0"))
	int32 NightFromRoom = 4;

	/** RoomsCleared = rooms cleared in this stage when the player enters. */
	bool IsNight(ERoomType RoomType, int32 RoomsCleared) const
	{
		return NightFromRoom > 0 && (RoomType == ERoomType::Boss || RoomsCleared + 1 >= NightFromRoom);
	}

	/** The look a room gets: its own, else the cave's, else day or night. */
	inline TSoftObjectPtr<ULookPreset> PickLook(const FRoomRow& Room, int32 RoomsCleared) const;
};

/** One handcrafted room map. Row name = Room ID, e.g. Forest_Beach. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FRoomRow : public FTableRowBase
{
	GENERATED_BODY()

	/** The level to open when a portal leads here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	TSoftObjectPtr<UWorld> Level;

	/** Stage this room belongs to. Must match a row name in DT_StagesCPP. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	FName Stage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	ERoomType RoomType = ERoomType::Combat;

	/** Part of the stage. Cave rooms only ever appear after the cave mouth, and Cave Exit rooms only right after the cave. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	ERoomArea Area = ERoomArea::Surface;

	/** Cave Entrance rooms: the Portal Index of the exit that is the cave mouth. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room", meta = (ClampMin = "0", EditCondition = "Area == ERoomArea::CaveEntrance", EditConditionHides))
	int32 CavePortalIndex = 0;

	/** Relative chance of being picked among valid rooms of the same stage, area and type. 0 = never. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room", meta = (ClampMin = "0.0"))
	float Weight = 1.f;

	/** Elite / Boss rooms: who you'll face, shown on the portal before you enter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Encounter")
	FText EncounterName;

	/** Elite / Boss rooms: the symbol shown on the portal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Encounter")
	TSoftObjectPtr<UTexture2D> EncounterIcon;

	/** Only for a room that should not follow its stage's day and night. Empty = follow the stage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	TSoftObjectPtr<ULookPreset> Look;

	// ---------- Waves (Combat rooms only) ----------

	/** How this Combat room fills with enemies. Other room types always use their placed enemies. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Waves", meta = (EditCondition = "RoomType == ERoomType::Combat", EditConditionHides))
	EEncounterMode EncounterMode = EEncounterMode::Generated;

	/** Generated Waves: how many waves before the room can clear. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Waves", meta = (ClampMin = "1", EditCondition = "RoomType == ERoomType::Combat && EncounterMode == EEncounterMode::Generated", EditConditionHides))
	int32 WaveCount = 3;

	/** Generated Waves: scales this room's credit budget (1 = normal, 1.5 = a harder room, 0.75 = an easier one). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room|Waves", meta = (ClampMin = "0.1", EditCondition = "RoomType == ERoomType::Combat && EncounterMode == EEncounterMode::Generated", EditConditionHides))
	float BudgetMultiplier = 1.f;
};

inline TSoftObjectPtr<ULookPreset> FStageRow::PickLook(const FRoomRow& Room, int32 RoomsCleared) const
{
	if (!Room.Look.IsNull())
	{
		return Room.Look;
	}
	if (Room.Area == ERoomArea::Cave && !CaveLook.IsNull())
	{
		return CaveLook;
	}
	return !NightLook.IsNull() && IsNight(Room.RoomType, RoomsCleared) ? NightLook : DayLook;
}
