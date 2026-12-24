// RoomPathPlanner.cpp

#include "RoomFlow/RoomPathPlanner.h"

DEFINE_LOG_CATEGORY_STATIC(LogRoomPath, Log, All);

void FRoomPathState::ResetStage()
{
	RoomsCleared = 0;
	CombatRoomsCleared = 0;
	ShopsOffered = 0;
	ElitesOffered = 0;
	RoomsSinceCave = INDEX_NONE;
	bInCave = false;
	CaveFightsCleared = 0;
	CaveShopsOffered = 0;
	bBossShop = false;
	bCaveOpen = false;
	bCaveExitRoom = false;
}

namespace
{
	const FRoomPathRoom* PickWeighted(const TArray<const FRoomPathRoom*>& Pool, FRandomStream& Stream)
	{
		float Total = 0.f;
		for (const FRoomPathRoom* Room : Pool)
		{
			Total += Room->Weight;
		}
		float Roll = Stream.FRandRange(0.f, Total);
		for (const FRoomPathRoom* Room : Pool)
		{
			Roll -= Room->Weight;
			if (Roll <= 0.f)
			{
				return Room;
			}
		}
		return Pool.IsEmpty() ? nullptr : Pool.Last();
	}

	/** Rolls the exits of one room. */
	struct FExitRoller
	{
		FRoomPathState& State;
		const FStageRow& Rules;
		const TArray<FRoomPathRoom>& Rooms;
		FRandomStream& Stream;
		TArray<FPortalOption> Options;
		TSet<FName> Taken; // two exits never lead to the same room

		TArray<const FRoomPathRoom*> Find(ERoomType Type, TFunctionRef<bool(const FRoomPathRoom&)> Allowed) const
		{
			TArray<const FRoomPathRoom*> Pool;
			for (const FRoomPathRoom& Room : Rooms)
			{
				if (Room.Type == Type && Room.Weight > 0.f && !Taken.Contains(Room.Id) && Allowed(Room))
				{
					Pool.Add(&Room);
				}
			}
			return Pool;
		}

		bool IsUnused(const FRoomPathRoom& Room) const
		{
			return !RoomPathPlanner::IsOncePerRun(Room.Type) || !State.VisitedRooms.Contains(Room.Id);
		}

		FPortalOption* Add(int32 PortalIndex, const FRoomPathRoom* Room)
		{
			if (!Room)
			{
				return nullptr;
			}
			Taken.Add(Room->Id);
			FPortalOption& Option = Options.AddDefaulted_GetRef();
			Option.PortalIndex = PortalIndex;
			Option.RoomId = Room->Id;
			Option.RoomType = Room->Type;
			return &Option;
		}

		FPortalOption* AddUnused(int32 PortalIndex, ERoomType Type, ERoomArea Area)
		{
			return Add(PortalIndex, PickWeighted(Find(Type, [&](const FRoomPathRoom& Room) { return Room.Area == Area && IsUnused(Room); }), Stream));
		}

		/** A fight on the surface. The cave entrance is one of them, but late in the stage only when nothing else is left. */
		FPortalOption* AddSurfaceFight(int32 PortalIndex, bool bMayRepeat)
		{
			const bool bEntranceInTime = State.RoomsCleared < Rules.CaveEntranceMaxRoom;
			auto IsSurface = [](const FRoomPathRoom& Room) { return Room.Area == ERoomArea::Surface || Room.Area == ERoomArea::CaveEntrance; };

			TArray<const FRoomPathRoom*> Pool = Find(ERoomType::Combat, [&](const FRoomPathRoom& Room)
			{
				return IsSurface(Room) && IsUnused(Room) && (bEntranceInTime || Room.Area != ERoomArea::CaveEntrance);
			});
			if (Pool.IsEmpty())
			{
				Pool = Find(ERoomType::Combat, [&](const FRoomPathRoom& Room) { return IsSurface(Room) && IsUnused(Room); });
			}
			if (Pool.IsEmpty() && bMayRepeat)
			{
				UE_LOG(LogRoomPath, Warning, TEXT("No unused fights left, so a room repeats. Add more rooms to DT_RoomsCPP."));
				Pool = Find(ERoomType::Combat, [&](const FRoomPathRoom& Room) { return IsSurface(Room) && Room.Id != State.RoomId; });
				if (Pool.IsEmpty())
				{
					Pool = Find(ERoomType::Combat, IsSurface);
				}
			}
			return Add(PortalIndex, PickWeighted(Pool, Stream));
		}

		/** Out of the cave: the cave exit room, or a normal fight while the stage has none. */
		void AddWayOut(int32 PortalIndex)
		{
			FPortalOption* Option = Add(PortalIndex, PickWeighted(Find(ERoomType::Combat, [](const FRoomPathRoom& Room) { return Room.Area == ERoomArea::CaveExit; }), Stream));
			if (!Option)
			{
				Option = AddSurfaceFight(PortalIndex, true);
			}
			if (Option)
			{
				Option->bLeavesCave = true;
			}
		}

		void RollCave(const TArray<int32>& Slots)
		{
			// The elite's room has one way: out.
			if (State.RoomType == ERoomType::Elite)
			{
				AddWayOut(Slots[0]);
				return;
			}

			const bool bLastLevel = State.CaveFightsCleared >= Rules.CaveFights
				|| Find(ERoomType::Combat, [&](const FRoomPathRoom& Room) { return Room.Area == ERoomArea::Cave && IsUnused(Room); }).IsEmpty();
			if (bLastLevel)
			{
				// Lower exit (the first one) = elite, upper exit = out.
				if (Slots.Num() > 1 && AddUnused(Slots[0], ERoomType::Elite, ERoomArea::Cave))
				{
					++State.ElitesOffered;
				}
				AddWayOut(Slots.Num() > 1 ? Slots[1] : Slots[0]);
				return;
			}

			AddUnused(Slots[0], ERoomType::Combat, ERoomArea::Cave);
			int32 Next = 1;
			const bool bShopAllowed = State.CaveShopsOffered < Rules.MaxCaveShops && State.CaveFightsCleared >= 1 && State.RoomType != ERoomType::Shop;
			if (Next < Slots.Num() && bShopAllowed && Stream.FRand() < Rules.CaveShopChance && AddUnused(Slots[Next], ERoomType::Shop, ERoomArea::Cave))
			{
				++State.CaveShopsOffered;
				++Next;
			}
			for (; Next < Slots.Num(); ++Next)
			{
				AddUnused(Slots[Next], ERoomType::Combat, ERoomArea::Cave);
			}
		}

		void RollSurface(const TArray<int32>& Slots)
		{
			if (State.RoomType == ERoomType::Start)
			{
				AddSurfaceFight(Slots[0], true);
				return;
			}

			// The boss only ever opens from a shop, and that shop leads nowhere else.
			const bool bEnoughRooms = State.RoomsCleared >= Rules.MinRoomsBeforeBoss;
			const bool bEnoughSinceCave = State.RoomsSinceCave == INDEX_NONE || State.RoomsSinceCave >= Rules.RoomsAfterCave;
			if (State.bBossShop || (bEnoughRooms && bEnoughSinceCave && State.RoomType == ERoomType::Shop))
			{
				AddUnused(Slots[0], ERoomType::Boss, ERoomArea::Surface);
				return;
			}
			if (bEnoughRooms && bEnoughSinceCave)
			{
				if (FPortalOption* Shop = AddUnused(Slots[0], ERoomType::Shop, ERoomArea::Surface))
				{
					Shop->bBossShop = true;
				}
				else
				{
					UE_LOG(LogRoomPath, Warning, TEXT("This stage has no shop in DT_RoomsCPP, so the boss opens without one."));
					AddUnused(Slots[0], ERoomType::Boss, ERoomArea::Surface);
				}
				return;
			}

			// First exit: a fight, so an elite or a shop can always be skipped.
			AddSurfaceFight(Slots[0], true);
			int32 Next = 1;

			// Elite: by chance, or for certain at the last roll before the boss. Never two in a row.
			const bool bLastRoll = State.RoomsCleared >= Rules.MinRoomsBeforeBoss - 1;
			const bool bEliteAllowed = State.RoomsCleared >= 1 && State.RoomType != ERoomType::Elite
				&& State.ElitesOffered < FMath::Max(Rules.MinElitesPerStage, Rules.MaxElitesPerStage);
			const bool bEliteForced = bEliteAllowed && bLastRoll && State.ElitesOffered < Rules.MinElitesPerStage;
			auto TryElite = [&]()
			{
				if (Next < Slots.Num() && AddUnused(Slots[Next], ERoomType::Elite, ERoomArea::Surface))
				{
					++State.ElitesOffered;
					++Next;
					return true;
				}
				return false;
			};
			const bool bEliteAdded = bEliteForced && TryElite();

			// Early shop. Not on the last roll: the shop before the boss comes right after it.
			const bool bShopAllowed = State.RoomsCleared >= 1 && State.RoomType != ERoomType::Shop && !bLastRoll
				&& State.ShopsOffered < Rules.MaxShopsBeforeBoss;
			if (Next < Slots.Num() && bShopAllowed && Stream.FRand() < Rules.ShopChance && AddUnused(Slots[Next], ERoomType::Shop, ERoomArea::Surface))
			{
				++State.ShopsOffered;
				++Next;
			}

			if (bEliteAllowed && !bEliteAdded && Next < Slots.Num() && Stream.FRand() < Rules.EliteChance)
			{
				TryElite();
			}

			for (; Next < Slots.Num(); ++Next)
			{
				AddSurfaceFight(Slots[Next], false);
			}
		}
	};
}

bool RoomPathPlanner::IsOncePerRun(ERoomType Type)
{
	return Type == ERoomType::Combat || Type == ERoomType::NPC || Type == ERoomType::Elite;
}

FName RoomPathPlanner::PickStartRoom(const TArray<FRoomPathRoom>& Rooms, FRandomStream& Stream)
{
	TArray<const FRoomPathRoom*> Pool;
	for (const FRoomPathRoom& Room : Rooms)
	{
		if (Room.Type == ERoomType::Start && Room.Weight > 0.f)
		{
			Pool.Add(&Room);
		}
	}
	const FRoomPathRoom* Start = PickWeighted(Pool, Stream);
	return Start ? Start->Id : NAME_None;
}

void RoomPathPlanner::EnterRoom(FRoomPathState& State, const FRoomPathRoom& Room, const FPortalOption& Via,
	const FStageRow& Rules, const TArray<FRoomPathRoom>& Rooms, FRandomStream& Stream)
{
	State.RoomId = Room.Id;
	State.RoomType = Room.Type;
	State.RoomArea = Room.Area;
	State.CavePortalIndex = Room.CavePortalIndex;
	State.bBossShop = Via.bBossShop;
	State.bCaveExitRoom = Via.bLeavesCave;
	State.bCaveOpen = false;

	if (Via.bLeavesCave)
	{
		State.RoomsSinceCave = 0;
	}
	const bool bInCave = Room.Area == ERoomArea::Cave;
	if (bInCave && !State.bInCave)
	{
		State.bCaveVisited = true;
		State.CaveFightsCleared = 0;
		State.CaveShopsOffered = 0;
	}
	State.bInCave = bInCave;

	if (Room.Area == ERoomArea::CaveEntrance)
	{
		const bool bLucky = Stream.FRand() < Rules.CaveOpenChance; // always rolled, so the rest of the seed doesn't shift
		const bool bHasCave = Rooms.ContainsByPredicate([&](const FRoomPathRoom& Other)
		{
			return Other.Area == ERoomArea::Cave && Other.Type == ERoomType::Combat && Other.Weight > 0.f && !State.VisitedRooms.Contains(Other.Id);
		});
		State.bCaveOpen = bLucky && bHasCave && !State.bCaveVisited && State.RoomsCleared < Rules.CaveEntranceMaxRoom;
	}

	if (IsOncePerRun(Room.Type))
	{
		State.VisitedRooms.Add(Room.Id);
	}
}

void RoomPathPlanner::ClearRoom(FRoomPathState& State)
{
	if (State.RoomType == ERoomType::Start || State.RoomType == ERoomType::Boss)
	{
		return;
	}
	++State.RoomsCleared;
	if (State.RoomType == ERoomType::Combat)
	{
		++State.CombatRoomsCleared;
		State.CaveFightsCleared += State.bInCave ? 1 : 0;
	}
	if (State.RoomsSinceCave != INDEX_NONE && !State.bCaveExitRoom && State.RoomType != ERoomType::Shop)
	{
		++State.RoomsSinceCave;
	}
}

TArray<FPortalOption> RoomPathPlanner::RollExits(FRoomPathState& State, const FStageRow& Rules, const TArray<FRoomPathRoom>& Rooms,
	TArray<int32> PortalIndexes, FRandomStream& Stream)
{
	FExitRoller Roller{ State, Rules, Rooms, Stream };
	if (PortalIndexes.IsEmpty())
	{
		return Roller.Options;
	}
	PortalIndexes.Sort();

	// The cave mouth is never a normal exit: open it leads into the cave, blocked it stays shut.
	TArray<int32> Slots = PortalIndexes;
	if (State.RoomArea == ERoomArea::CaveEntrance && PortalIndexes.Num() > 1 && Slots.Remove(State.CavePortalIndex) > 0 && State.bCaveOpen)
	{
		if (FPortalOption* Mouth = Roller.AddUnused(State.CavePortalIndex, ERoomType::Combat, ERoomArea::Cave))
		{
			Mouth->bEntersCave = true;
		}
	}
	Slots.SetNum(FMath::Min(Slots.Num(), FMath::Max(1, Rules.MaxExits)));

	if (State.bInCave)
	{
		Roller.RollCave(Slots);
	}
	else
	{
		Roller.RollSurface(Slots);
	}
	Roller.Options.StableSort([](const FPortalOption& A, const FPortalOption& B) { return A.PortalIndex < B.PortalIndex; });
	return Roller.Options;
}
