// RoomPathPlanner.h
// Decides which rooms the exits of a cleared room lead to. Plain C++ with no world or assets, so thousands of runs can be
// tested in a second (Tests/RoomPathTests.cpp). The Room Flow Subsystem feeds it the tables and opens the rooms.
//
// Rules: the Claude Doc "Run rules: rooms, encounters, rewards and progression". Numbers: DT_StagesCPP.
//   Areas      Surface, cave entrance, cave and cave exit rooms are never mixed.
//   Surface    First exit a fight; the others an elite, a shop or more fights.
//   Boss       After Min Rooms Before Boss the only exit is a shop, and that shop's only exit is the boss.
//   Cave       Entered only through the cave mouth of the cave entrance room. Cave rooms only, until the way out.
//   Way out    Always leads to the cave exit room (a normal fight while a stage has none), then at least
//              Rooms After Cave more surface rooms before the shop that leads to the boss.

#pragma once

#include "CoreMinimal.h"
#include "RoomFlow/RoomFlowTypes.h"

/** A room the planner may pick: the part of its table row that matters here. */
struct FRoomPathRoom
{
	FName Id;
	ERoomType Type = ERoomType::Combat;
	ERoomArea Area = ERoomArea::Surface;
	float Weight = 1.f;
	/** Cave entrance rooms: the exit that is the cave mouth. */
	int32 CavePortalIndex = 0;
};

/** Where the run is and what it has offered so far. */
struct FRoomPathState
{
	// ---------- Current room ----------
	FName RoomId;
	ERoomType RoomType = ERoomType::Start;
	ERoomArea RoomArea = ERoomArea::Surface;
	int32 CavePortalIndex = 0;
	/** The shop right before the boss. */
	bool bBossShop = false;
	/** Cave entrance room: the cave mouth is open. Decided on arrival. */
	bool bCaveOpen = false;
	/** The room the way out of the cave led to. */
	bool bCaveExitRoom = false;

	// ---------- This stage ----------
	int32 RoomsCleared = 0;			// without the start and boss rooms
	int32 CombatRoomsCleared = 0;
	int32 ShopsOffered = 0;			// without the shop before the boss
	int32 ElitesOffered = 0;
	/** Rooms cleared since the cave exit room, without shops. INDEX_NONE = no cave this stage. */
	int32 RoomsSinceCave = INDEX_NONE;

	// ---------- Cave ----------
	bool bInCave = false;
	int32 CaveFightsCleared = 0;
	int32 CaveShopsOffered = 0;

	// ---------- Whole run ----------
	bool bCaveVisited = false;
	TSet<FName> VisitedRooms;		// only types that never repeat

	/** Call when a new stage starts. */
	void ResetStage();
};

namespace RoomPathPlanner
{
	/** Fights, elites and encounters are once per run; start, shop and boss rooms can repeat. */
	PATHFINDEROTHEREARTH_API bool IsOncePerRun(ERoomType Type);

	/** A start room of the stage these rooms belong to. None if there is none. */
	PATHFINDEROTHEREARTH_API FName PickStartRoom(const TArray<FRoomPathRoom>& Rooms, FRandomStream& Stream);

	/** The player arrives in Room through the exit Via (a default option when there was none). Decides if a cave mouth is open. */
	PATHFINDEROTHEREARTH_API void EnterRoom(FRoomPathState& State, const FRoomPathRoom& Room, const FPortalOption& Via,
		const FStageRow& Rules, const TArray<FRoomPathRoom>& Rooms, FRandomStream& Stream);

	/** The current room was cleared. Call before RollExits. */
	PATHFINDEROTHEREARTH_API void ClearRoom(FRoomPathState& State);

	/** What the exits of the current room lead to, sorted by Portal Index. Not for boss rooms: those lead to the next stage.
	 *  PortalIndexes = the exits this room has. */
	PATHFINDEROTHEREARTH_API TArray<FPortalOption> RollExits(FRoomPathState& State, const FStageRow& Rules,
		const TArray<FRoomPathRoom>& Rooms, TArray<int32> PortalIndexes, FRandomStream& Stream);
}
