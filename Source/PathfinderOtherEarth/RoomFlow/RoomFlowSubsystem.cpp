// RoomFlowSubsystem.cpp

#include "RoomFlow/RoomFlowSubsystem.h"
#include "RoomFlow/RoomFlowSettings.h"
#include "RoomFlow/RoomPortal.h"
#include "RoomFlow/RunSummarySubsystem.h"
#include "Core/PathfinderRunSubsystem.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Look/LookDirector.h"
#include "Look/LookPreset.h"
#include "Enemies/EnemyInfoComponent.h"
#include "Meta/PathfinderMetaSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogRoomFlow, Log, All);

static TAutoConsoleVariable<int32> CVarForceCave(
	TEXT("Rooms.ForceCave"), 0,
	TEXT("Cave entrance room, testing: 1 = the cave mouth is always open, 2 = always blocked. 0 = normal. Set it before entering the room."), ECVF_Cheat);

static TAutoConsoleVariable<int32> CVarForceTime(
	TEXT("Rooms.ForceTime"), 0,
	TEXT("Testing: 1 = every room is day, 2 = every room is night. 0 = normal. Caves and rooms with their own look don't change. Set it before entering the room."), ECVF_Cheat);

namespace RoomFlow
{
	const UPathfinderRoomFlowSettings* Settings() { return GetDefault<UPathfinderRoomFlowSettings>(); }
	UDataTable* Worlds() { return Settings()->WorldsTable.LoadSynchronous(); }
	UDataTable* Stages() { return Settings()->StagesTable.LoadSynchronous(); }
	UDataTable* Rooms()  { return Settings()->RoomsTable.LoadSynchronous(); }
}

// ---------------------------------------------------------------- Run start / end

bool URoomFlowSubsystem::StartRun(FName WorldId, int32 Seed)
{
	return StartRunAtStage(1, WorldId, Seed);
}

bool URoomFlowSubsystem::StartRunAtStage(int32 StageNumber, FName WorldId, int32 Seed)
{
	if (WorldId.IsNone())
	{
		WorldId = RoomFlow::Settings()->StartingWorld;
	}

	UDataTable* WorldsTable = RoomFlow::Worlds();
	const FWorldRow* WorldRow = WorldsTable ? WorldsTable->FindRow<FWorldRow>(WorldId, TEXT("StartRun")) : nullptr;
	if (!WorldRow)
	{
		UE_LOG(LogRoomFlow, Error, TEXT("StartRun: World '%s' not found. Check Project Settings > Room Flow > Worlds Table."), *WorldId.ToString());
		return false;
	}
	if (StageNumber < 1 || StageNumber > WorldRow->Stages.Num())
	{
		UE_LOG(LogRoomFlow, Error, TEXT("StartRun: World '%s' has %d stages; stage %d doesn't exist."), *WorldId.ToString(), WorldRow->Stages.Num(), StageNumber);
		return false;
	}

	RunSeed = (Seed != 0) ? Seed : FMath::Rand();
	Stream.Initialize(RunSeed);

	const bool bWasInRun = bRunActive;
	bRunActive = true;
	CurrentWorld = WorldId;
	CurrentStageIndex = StageNumber - 1;
	RoomsCompletedThisRun = 0;
	Path = FRoomPathState();
	ResetStageState();

	const FName StageId = GetStageIdAt(CurrentStageIndex);
	FPortalOption Start;
	Start.RoomId = FindStartRoom(StageId);
	Start.RoomType = ERoomType::Start;
	if (Start.RoomId.IsNone())
	{
		UE_LOG(LogRoomFlow, Error, TEXT("StartRun: no Start room for stage '%s' in DT_RoomsCPP."), *StageId.ToString());
		bRunActive = false;
		return false;
	}

	if (UPathfinderMetaSubsystem* Meta = GetMeta())
	{
		if (bWasInRun)
		{
			Meta->RecordRunEnded(ERunResult::Abandoned); // a new run started without ending the old one
		}
		Meta->RecordRunStarted(GetOverallStageNumber());
	}
	// The level opens next frame, so the first room already finds a clean run state.
	ResetRunState();
	PendingResult = ERunResult::Abandoned;
	if (URunSummarySubsystem* Summary = GetSummary())
	{
		Summary->BeginRun();
	}

	UE_LOG(LogRoomFlow, Log, TEXT("Run started: World '%s', stage %d ('%s'), seed %d."), *CurrentWorld.ToString(), StageNumber, *StageId.ToString(), RunSeed);
	return OpenRoom(Start);
}

UPathfinderMetaSubsystem* URoomFlowSubsystem::GetMeta() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr;
}

UPathfinderRunSubsystem* URoomFlowSubsystem::GetRunData() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UPathfinderRunSubsystem>() : nullptr;
}

void URoomFlowSubsystem::ResetRunState()
{
	if (UPathfinderRunSubsystem* RunData = GetRunData())
	{
		RunData->ResetRun(); // accessories, health, subclass
	}
	if (UPathfinderMetaSubsystem* Meta = GetMeta())
	{
		Meta->BeginRun(); // Gold, "earned this run", Death Defiance
	}
}

void URoomFlowSubsystem::SavePlayer()
{
	const UGameInstance* GI = GetGameInstance();
	const APlayerController* Player = GI ? GI->GetFirstLocalPlayerController() : nullptr;
	if (UPathfinderRunSubsystem* RunData = GetRunData())
	{
		RunData->SavePlayer(Player ? Player->GetPawn() : nullptr);
	}
}

URunSummarySubsystem* URoomFlowSubsystem::GetSummary() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<URunSummarySubsystem>() : nullptr;
}

void URoomFlowSubsystem::NotifyPlayerDied(const AActor* Killer, bool bGaveUp)
{
	if (!bRunActive)
	{
		return;
	}

	PendingResult = bGaveUp ? ERunResult::Abandoned : ERunResult::Died;
	PendingKillerId = NAME_None;
	PendingKillerName.Reset();
	PendingKillerTitle.Reset();
	if (URunSummarySubsystem* Summary = GetSummary())
	{
		Summary->FreezeRun(); // now, because the death animation still runs and the player Blueprint resets things after it
	}

	if (const UEnemyInfoComponent* Enemy = UEnemyInfoComponent::FindEnemyInfo(Killer))
	{
		PendingKillerId = Enemy->GetEnemyId();
		PendingKillerName = Enemy->GetDisplayName().ToString();
		if (PendingKillerName.IsEmpty())
		{
			// No Display Name set on the enemy: BP_Enemy_ThornSpite_C -> Thorn Spite.
			PendingKillerName = PendingKillerId.ToString();
			PendingKillerName.RemoveFromEnd(TEXT("_C"));
			PendingKillerName.RemoveFromStart(TEXT("BP_"));
			PendingKillerName.RemoveFromStart(TEXT("Enemy_"));
			PendingKillerName = FName::NameToDisplayString(PendingKillerName, false);
		}
		PendingKillerTitle = PendingKillerName;
		if (Enemy->GetTier() == EEnemyTier::Standard)
		{
			const bool bVowel = FString(TEXT("AEIOU")).Contains(PendingKillerName.Left(1));
			PendingKillerName = (bVowel ? TEXT("an ") : TEXT("a ")) + PendingKillerName;
		}
	}
}

void URoomFlowSubsystem::EndRun(bool bTravelToCamp)
{
	URunSummarySubsystem* Summary = GetSummary();
	if (Summary && Summary->IsScreenOpen())
	{
		return; // already ended: Continue on the run-end screen goes to camp
	}

	if (UPathfinderMetaSubsystem* Meta = GetMeta(); Meta && bRunActive)
	{
		Meta->RecordRunEnded(PendingResult, PendingKillerId, PendingKillerName);
	}

	const bool bShowSummary = Summary && bRunActive && bTravelToCamp && PendingResult != ERunResult::Abandoned;
	if (Summary && bRunActive)
	{
		Summary->FreezeRun(); // does nothing if the player died: that was already the end
		Summary->EditSummary().Result = PendingResult;
		Summary->EditSummary().KillerName = FText::FromString(PendingResult == ERunResult::Died ? PendingKillerTitle : FString());
		Summary->StopRun();
	}
	PendingResult = ERunResult::Abandoned;
	PendingKillerId = NAME_None;
	PendingKillerName.Reset();
	PendingKillerTitle.Reset();

	bRunActive = false;
	CurrentWorld = NAME_None;
	CurrentStageIndex = 0;
	CurrentRoomId = NAME_None;
	CurrentRoomType = ERoomType::Start;
	RoomsCompletedThisRun = 0;
	Path = FRoomPathState();
	ResetStageState();
	ResetRunState(); // after the run-end screen's numbers were frozen above

	UE_LOG(LogRoomFlow, Log, TEXT("Run ended."));

	if (!bTravelToCamp)
	{
		return;
	}
	if (bShowSummary && Summary->ShowScreen(Summary->GetSummary(), [this]() { OpenCamp(); }))
	{
		return;
	}
	OpenCamp();
}

void URoomFlowSubsystem::OpenCamp()
{
	const TSoftObjectPtr<UWorld>& Camp = RoomFlow::Settings()->CampLevel;
	if (Camp.IsNull())
	{
		UE_LOG(LogRoomFlow, Error, TEXT("EndRun: Camp Level is not set in Project Settings > Room Flow."));
		return;
	}
	UGameplayStatics::OpenLevelBySoftObjectPtr(GetGameInstance(), Camp);
}

void URoomFlowSubsystem::ResetStageState()
{
	Path.ResetStage();
	RoomsCompletedThisStage = 0;
	CombatRoomsCompletedThisStage = 0;
	bCurrentRoomCleared = false;
	PortalOptions.Reset();
}

// ---------------------------------------------------------------- Room entered (debug readout)

void URoomFlowSubsystem::NotifyRoomEntered()
{
	if (!bRunActive)
	{
		EnsureRunForCurrentLevel();
	}
	if (!bRunActive)
	{
		return;
	}
	ALookDirector::RefreshAll(GetGameInstance()->GetWorld()); // a debug run only starts here, after the level's own Begin Play

	int32 MinRooms = 0;
	if (UDataTable* StagesTable = RoomFlow::Stages())
	{
		if (const FStageRow* Stage = StagesTable->FindRow<FStageRow>(GetCurrentStageId(), TEXT("NotifyRoomEntered")))
		{
			MinRooms = Stage->MinRoomsBeforeBoss;
		}
	}

	const FString TypeName = StaticEnum<ERoomType>()->GetDisplayNameTextByValue(static_cast<int64>(CurrentRoomType)).ToString();

	// Which room this is on the way to the boss (Start and Boss rooms aren't counted).
	FString Progress;
	if (CurrentRoomType == ERoomType::Start)
	{
		Progress = TEXT("Start room");
	}
	else if (CurrentRoomType == ERoomType::Boss)
	{
		Progress = TEXT("Boss room");
	}
	else if (Path.bBossShop)
	{
		Progress = TEXT("Shop before the boss");
	}
	else if (Path.bCaveExitRoom)
	{
		Progress = TEXT("Out of the cave");
	}
	else if (Path.bInCave)
	{
		Progress = FString::Printf(TEXT("In the cave, %d fight(s) cleared"), Path.CaveFightsCleared);
	}
	else if (Path.RoomArea == ERoomArea::CaveEntrance)
	{
		Progress = FString::Printf(TEXT("Room %d of %d before boss, cave mouth %s"), RoomsCompletedThisStage + 1, MinRooms, Path.bCaveOpen ? TEXT("OPEN") : TEXT("blocked"));
	}
	else if (CurrentRoomType == ERoomType::Elite)
	{
		Progress = FString::Printf(TEXT("Elite room, %d of %d before boss"), RoomsCompletedThisStage + 1, MinRooms);
	}
	else
	{
		Progress = FString::Printf(TEXT("Room %d of %d before boss"), RoomsCompletedThisStage + 1, MinRooms);
	}

	const FString Message = FString::Printf(TEXT("Room: %s (%s)  |  Stage %d: %s  |  %s  |  Seed %d"),
		*CurrentRoomId.ToString(), *TypeName, GetStageNumber(), *GetCurrentStageId().ToString(),
		*Progress, RunSeed);

	UE_LOG(LogRoomFlow, Log, TEXT("Entered -> %s"), *Message);

#if !UE_BUILD_SHIPPING
	if (GEngine && RoomFlow::Settings()->bShowRoomDebugMessage)
	{
		// Fixed key so each new room replaces the previous line instead of stacking.
		GEngine->AddOnScreenDebugMessage(7701, 8.f, FColor::Cyan, Message);
	}
#endif
}

// ---------------------------------------------------------------- Room cleared -> portals

void URoomFlowSubsystem::NotifyRoomCleared()
{
	if (!bRunActive)
	{
		EnsureRunForCurrentLevel();
	}
	if (!bRunActive || bCurrentRoomCleared)
	{
		return;
	}

	bCurrentRoomCleared = true;

	if (CurrentRoomType != ERoomType::Start)
	{
		++RoomsCompletedThisRun;
	}
	RoomPathPlanner::ClearRoom(Path);
	ShowState();

	RollPortals();

	UE_LOG(LogRoomFlow, Log, TEXT("Room '%s' cleared (%d this stage). %d portal option(s)."),
		*CurrentRoomId.ToString(), RoomsCompletedThisStage, PortalOptions.Num());

	OnPortalsReady.Broadcast(PortalOptions);
}

void URoomFlowSubsystem::RollPortals()
{
	PortalOptions.Reset();

	const TArray<int32> PortalIndexes = FindPortalIndexes();

	// Boss room: one exit, to the next stage's Start room or back to camp.
	if (CurrentRoomType == ERoomType::Boss)
	{
		FPortalOption Exit;
		Exit.PortalIndex = PortalIndexes[0];
		if (CurrentStageIndex + 1 < GetStageCount())
		{
			const FName NextStart = FindStartRoom(GetStageIdAt(CurrentStageIndex + 1));
			if (!NextStart.IsNone())
			{
				Exit.RoomId = NextStart;
				Exit.RoomType = ERoomType::Start;
				Exit.bAdvancesStage = true;
			}
			else
			{
				UE_LOG(LogRoomFlow, Error, TEXT("No Start room for stage '%s'. Ending the run instead."), *GetStageIdAt(CurrentStageIndex + 1).ToString());
				Exit.bEndsRun = true;
			}
		}
		else
		{
			Exit.bEndsRun = true;
		}
		PortalOptions.Add(Exit);
		return;
	}

	const FName StageId = GetStageIdAt(CurrentStageIndex);
	FStageRow Stage;
	GetStageData(StageId, Stage);
	PortalOptions = RoomPathPlanner::RollExits(Path, Stage, GetPathRooms(StageId), PortalIndexes, Stream);

	// Elite / Boss: carry who's behind the portal so it can show their name and symbol.
	for (FPortalOption& Option : PortalOptions)
	{
		FRoomRow Row;
		if (GetRoomData(Option.RoomId, Row))
		{
			Option.EncounterName = Row.EncounterName;
			Option.EncounterIcon = Row.EncounterIcon;
		}
	}
	if (PortalOptions.IsEmpty())
	{
		UE_LOG(LogRoomFlow, Error, TEXT("Room '%s' leads nowhere: DT_RoomsCPP has no room left for stage '%s'."), *CurrentRoomId.ToString(), *StageId.ToString());
	}
}

TArray<int32> URoomFlowSubsystem::FindPortalIndexes() const
{
	TArray<int32> Indexes;
	if (UWorld* World = GetGameInstance()->GetWorld())
	{
		for (TActorIterator<ARoomPortal> It(World); It; ++It)
		{
			if (!It->StartsRun())
			{
				Indexes.AddUnique(It->GetPortalIndex());
			}
		}
	}
	if (Indexes.IsEmpty())
	{
		// Roll something anyway, in case the portals of a large map load later.
		UE_LOG(LogRoomFlow, Error, TEXT("Room '%s' has no portals, so the player can't leave. Add BP_BasePortal or set the room's Weight to 0 in DT_RoomsCPP."), *CurrentRoomId.ToString());
		Indexes = { 0, 1 };
	}
	Indexes.Sort();
	return Indexes;
}

TArray<FRoomPathRoom> URoomFlowSubsystem::GetPathRooms(FName StageId) const
{
	TArray<FRoomPathRoom> Result;
	if (const UDataTable* RoomsTable = RoomFlow::Rooms())
	{
		RoomsTable->ForeachRow<FRoomRow>(TEXT("GetPathRooms"), [&](const FName& Key, const FRoomRow& Row)
		{
			if (Row.Stage == StageId)
			{
				Result.Add({ Key, Row.RoomType, Row.Area, Row.Weight, Row.CavePortalIndex });
			}
		});
	}
	else
	{
		UE_LOG(LogRoomFlow, Error, TEXT("Rooms Table is not set in Project Settings > Room Flow."));
	}
	return Result;
}

FName URoomFlowSubsystem::FindStartRoom(FName StageId)
{
	return RoomPathPlanner::PickStartRoom(GetPathRooms(StageId), Stream);
}

void URoomFlowSubsystem::EnterRoom(const FPortalOption& Via)
{
	const FName StageId = GetStageIdAt(CurrentStageIndex);
	const TArray<FRoomPathRoom> Rooms = GetPathRooms(StageId);
	const FRoomPathRoom* Room = Rooms.FindByPredicate([&](const FRoomPathRoom& Other) { return Other.Id == Via.RoomId; });
	FStageRow Stage;
	GetStageData(StageId, Stage);
	if (Room)
	{
		RoomPathPlanner::EnterRoom(Path, *Room, Via, Stage, Rooms, Stream);
		const int32 Force = CVarForceCave.GetValueOnGameThread();
		if (Force > 0 && Room->Area == ERoomArea::CaveEntrance)
		{
			Path.bCaveOpen = Force == 1;
		}
	}
	bCurrentRoomCleared = false;
	PortalOptions.Reset();
	ShowState();
	PickLook();
}

void URoomFlowSubsystem::PickLook()
{
	CurrentLook = nullptr;
	FStageRow Stage;
	FRoomRow Room;
	if (!GetStageData(GetStageIdAt(CurrentStageIndex), Stage) || !GetRoomData(CurrentRoomId, Room))
	{
		return;
	}
	const int32 Force = CVarForceTime.GetValueOnGameThread();
	if (Force > 0)
	{
		Stage.NightFromRoom = Force == 2 ? 1 : 0;
	}
	CurrentLook = Stage.PickLook(Room, RoomsCompletedThisStage).LoadSynchronous();
}

void URoomFlowSubsystem::ShowState()
{
	CurrentRoomId = Path.RoomId;
	CurrentRoomType = Path.RoomType;
	RoomsCompletedThisStage = Path.RoomsCleared;
	CombatRoomsCompletedThisStage = Path.CombatRoomsCleared;
}

// ---------------------------------------------------------------- Travel

bool URoomFlowSubsystem::TravelToPortal(const FPortalOption& InOption)
{
	const FPortalOption Option = InOption; // may be one of our own Portal Options, which are cleared on the way
	if (!bRunActive)
	{
		UE_LOG(LogRoomFlow, Warning, TEXT("TravelToPortal called with no active run."));
		return false;
	}

	if (Option.bEndsRun)
	{
		PendingResult = ERunResult::Won;
		EndRun(true);
		return true;
	}

	if (Option.bAdvancesStage)
	{
		++CurrentStageIndex;
		ResetStageState();
		if (UPathfinderMetaSubsystem* Meta = GetMeta())
		{
			Meta->RecordRunStage(GetOverallStageNumber());
		}
		UE_LOG(LogRoomFlow, Log, TEXT("Advancing to stage %d ('%s')."), GetStageNumber(), *GetCurrentStageId().ToString());
	}

	SavePlayer();
	return OpenRoom(Option);
}

bool URoomFlowSubsystem::OpenRoom(const FPortalOption& Via)
{
	const FName RoomId = Via.RoomId;
	UDataTable* RoomsTable = RoomFlow::Rooms();
	const FRoomRow* Row = RoomsTable ? RoomsTable->FindRow<FRoomRow>(RoomId, TEXT("OpenRoom")) : nullptr;
	if (!Row || Row->Level.IsNull())
	{
		UE_LOG(LogRoomFlow, Error, TEXT("OpenRoom: room '%s' is missing or has no Level set in DT_RoomsCPP."), *RoomId.ToString());
		return false;
	}

	EnterRoom(Via);

	UE_LOG(LogRoomFlow, Log, TEXT("Opening room '%s' (%s)."), *RoomId.ToString(), *UEnum::GetValueAsString(Row->RoomType));
	UGameplayStatics::OpenLevelBySoftObjectPtr(GetGameInstance(), Row->Level);
	return true;
}

// ---------------------------------------------------------------- Lookups

bool URoomFlowSubsystem::GetRoomData(FName RoomId, FRoomRow& OutRow) const
{
	UDataTable* RoomsTable = RoomFlow::Rooms();
	const FRoomRow* Row = RoomsTable ? RoomsTable->FindRow<FRoomRow>(RoomId, TEXT("GetRoomData"), false) : nullptr;
	if (!Row)
	{
		return false;
	}
	OutRow = *Row;
	return true;
}

FName URoomFlowSubsystem::GetCurrentStageId() const
{
	return bRunActive ? GetStageIdAt(CurrentStageIndex) : NAME_None;
}

int32 URoomFlowSubsystem::GetOverallStageNumber() const
{
	int32 StagesBefore = 0;
	if (UDataTable* WorldsTable = RoomFlow::Worlds())
	{
		// Rows are visited in table order, so earlier Worlds come first.
		bool bFound = false;
		WorldsTable->ForeachRow<FWorldRow>(TEXT("GetOverallStageNumber"), [&](const FName& Key, const FWorldRow& Row)
		{
			if (bFound) return;
			if (Key == CurrentWorld) { bFound = true; return; }
			StagesBefore += Row.Stages.Num();
		});
		if (!bFound)
		{
			StagesBefore = 0;
		}
	}
	return StagesBefore + GetStageNumber();
}

bool URoomFlowSubsystem::GetStageData(FName StageId, FStageRow& OutRow) const
{
	UDataTable* StagesTable = RoomFlow::Stages();
	const FStageRow* Row = StagesTable ? StagesTable->FindRow<FStageRow>(StageId, TEXT("GetStageData"), false) : nullptr;
	if (!Row)
	{
		return false;
	}
	OutRow = *Row;
	return true;
}

FName URoomFlowSubsystem::GetStageIdAt(int32 Index) const
{
	UDataTable* WorldsTable = RoomFlow::Worlds();
	const FWorldRow* World = WorldsTable ? WorldsTable->FindRow<FWorldRow>(CurrentWorld, TEXT("GetStageIdAt")) : nullptr;
	return (World && World->Stages.IsValidIndex(Index)) ? World->Stages[Index] : NAME_None;
}

int32 URoomFlowSubsystem::GetStageCount() const
{
	UDataTable* WorldsTable = RoomFlow::Worlds();
	const FWorldRow* World = WorldsTable ? WorldsTable->FindRow<FWorldRow>(CurrentWorld, TEXT("GetStageCount")) : nullptr;
	return World ? World->Stages.Num() : 0;
}

// ---------------------------------------------------------------- PIE convenience

void URoomFlowSubsystem::EnsureRunForCurrentLevel()
{
	// Lets you press Play directly inside a room level for testing: finds that level in DT_RoomsCPP
	// and starts a debug run from it, as if you had arrived there normally.
	UGameInstance* GI = GetGameInstance();
	if (const URunSummarySubsystem* Summary = GetSummary(); Summary && Summary->IsScreenOpen())
	{
		return; // the run just ended here: don't start a new one behind the run-end screen
	}
	UWorld* World = GI ? GI->GetWorld() : nullptr;
	UDataTable* RoomsTable = RoomFlow::Rooms();
	UDataTable* WorldsTable = RoomFlow::Worlds();
	if (!World || !RoomsTable || !WorldsTable)
	{
		return;
	}

	const FString CurrentPackage = UWorld::RemovePIEPrefix(World->GetPackage()->GetName());

	FName FoundRoom;
	const FRoomRow* FoundRow = nullptr;
	RoomsTable->ForeachRow<FRoomRow>(TEXT("EnsureRun"), [&](const FName& Key, const FRoomRow& Row)
	{
		if (!FoundRow && Row.Level.ToSoftObjectPath().GetLongPackageName() == CurrentPackage)
		{
			FoundRoom = Key;
			FoundRow = &Row;
		}
	});

	if (!FoundRow)
	{
		UE_LOG(LogRoomFlow, Warning, TEXT("No active run and level '%s' is not in DT_RoomsCPP."), *CurrentPackage);
		return;
	}

	// Find which World contains this room's stage.
	FName FoundWorld;
	int32 FoundStageIndex = INDEX_NONE;
	WorldsTable->ForeachRow<FWorldRow>(TEXT("EnsureRun"), [&](const FName& Key, const FWorldRow& Row)
	{
		const int32 Index = Row.Stages.IndexOfByKey(FoundRow->Stage);
		if (FoundStageIndex == INDEX_NONE && Index != INDEX_NONE)
		{
			FoundWorld = Key;
			FoundStageIndex = Index;
		}
	});

	if (FoundStageIndex == INDEX_NONE)
	{
		UE_LOG(LogRoomFlow, Warning, TEXT("Room '%s' uses stage '%s', which no World lists."), *FoundRoom.ToString(), *FoundRow->Stage.ToString());
		return;
	}

	RunSeed = FMath::Rand();
	Stream.Initialize(RunSeed);
	bRunActive = true;
	CurrentWorld = FoundWorld;
	CurrentStageIndex = FoundStageIndex;
	RoomsCompletedThisRun = 0;
	Path = FRoomPathState();
	ResetStageState();

	FPortalOption Here;
	Here.RoomId = FoundRoom;
	EnterRoom(Here);

	if (UPathfinderMetaSubsystem* Meta = GetMeta())
	{
		Meta->RecordRunStarted(GetOverallStageNumber());
	}
	PendingResult = ERunResult::Abandoned;
	if (URunSummarySubsystem* Summary = GetSummary())
	{
		Summary->BeginRun();
	}

	UE_LOG(LogRoomFlow, Log, TEXT("Debug run started from level '%s' (room '%s', stage '%s')."),
		*CurrentPackage, *FoundRoom.ToString(), *FoundRow->Stage.ToString());
}
