// RoomFlowSubsystem.h
// Owns the run's room progression: World -> Stage -> Room.
// Lives as long as the Game Instance, so it survives every level change.
//
// Flow:
//   StartRun()          -> opens the first stage's Start room
//   StartRunAtStage()   -> testing: same, but opens a later stage's Start room
//   NotifyRoomCleared() -> called by the room when it's cleared; rolls the portal options
//   GetPortalOptions()  -> what each portal should offer (index 0 = Portal A, 1 = Portal B)
//   TravelToPortal()    -> called by the portal the player uses; opens the next room
//   EndRun()            -> resets, shows the run-end screen (killed or won, not when giving up) and returns to camp
//
// Rules (see the Room Flow Design doc):
//   Start room            -> one Combat portal
//   Below the threshold   -> Portal A Combat; Portal B Elite (guaranteed Min per stage, else chance),
//                            Shop (chance, limited) or a second Combat
//   Threshold reached     -> Portal A Boss; Portal B Shop (guaranteed, unless you're in a shop)
//   Boss room             -> one portal to the next stage's Start room, or back to camp after the last stage
//   Combat, NPC and Elite rooms never repeat in a run; Start, Shop and Boss rooms may.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RoomFlow/RoomFlowTypes.h"
#include "Story/StoryTypes.h"
#include "RoomFlowSubsystem.generated.h"

class UDataTable;

/** One choice a portal can offer. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FPortalOption
{
	GENERATED_BODY()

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

	/** Elite / Boss: who's behind this portal (from the room row). Empty for other rooms. */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow")
	FText EncounterName;

	/** Elite / Boss: the portal symbol (from the room row). */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow")
	TSoftObjectPtr<UTexture2D> EncounterIcon;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPortalsReady, const TArray<FPortalOption>&, Options);

UCLASS()
class PATHFINDEROTHEREARTH_API URoomFlowSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Starts a new run in WorldId (None = Starting World from Project Settings) and opens its first Start room.
	 *  Seed 0 = random seed. Returns false if the tables are missing data (see Output Log, LogRoomFlow). */
	UFUNCTION(BlueprintCallable, Category = "Room Flow")
	bool StartRun(FName WorldId = NAME_None, int32 Seed = 0);

	/** Same as StartRun, but opens the Start room of StageNumber (1-based: 3 = the third stage) instead of stage 1.
	 *  For testing (Run.StartAtStage console command). Use it from camp: the player's run state isn't reset. */
	UFUNCTION(BlueprintCallable, Category = "Room Flow")
	bool StartRunAtStage(int32 StageNumber, FName WorldId = NAME_None, int32 Seed = 0);

	/** Called by the room's Room Director on BeginPlay. Starts a debug run if you pressed Play inside a room level,
	 *  and (development builds) prints the current room, stage and progress on screen and in the Output Log. */
	UFUNCTION(BlueprintCallable, Category = "Room Flow")
	void NotifyRoomEntered();

	/** Call when the current room is cleared. Counts the room, rolls the portal options and fires OnPortalsReady.
	 *  Safe to call more than once; only the first call per room does anything.
	 *  If no run is active (you pressed Play inside a room level), a debug run is started from that level. */
	UFUNCTION(BlueprintCallable, Category = "Room Flow")
	void NotifyRoomCleared();

	/** The options rolled for the current room. Empty until the room is cleared. */
	UFUNCTION(BlueprintPure, Category = "Room Flow")
	const TArray<FPortalOption>& GetPortalOptions() const { return PortalOptions; }

	/** Opens the room behind a portal option. Save run state BEFORE calling this. */
	UFUNCTION(BlueprintCallable, Category = "Room Flow")
	bool TravelToPortal(const FPortalOption& Option);

	/** Ends the run and resets all room-flow state. If bTravelToCamp: killed or won = the run-end screen first, and Continue
	 *  opens the Camp Level from Project Settings; given up = straight to camp. */
	UFUNCTION(BlueprintCallable, Category = "Room Flow")
	void EndRun(bool bTravelToCamp = true);

	/** The player died in a run: remembers what killed them, so Run Ended can be recorded with it. Called by the Health
	 *  component. Giving up from the pause menu also kills the player, but without a killer: that counts as abandoned. */
	void NotifyPlayerDied(const AActor* Killer, bool bGaveUp);

	/** 1-based stage number within the current World (Forest = 1). Use this for stage scaling. */
	UFUNCTION(BlueprintPure, Category = "Room Flow")
	int32 GetStageNumber() const { return CurrentStageIndex + 1; }

	/** Stage number counted across Worlds in DT_WorldsCPP order (World 2's first stage = 5 if World 1 has 4).
	 *  Use this for difficulty and shop odds so later Worlds keep getting harder. */
	UFUNCTION(BlueprintPure, Category = "Room Flow")
	int32 GetOverallStageNumber() const;

	/** The run's seeded random stream. C++ systems (shop, waves) roll from this so a seed reproduces the run. */
	FRandomStream& GetRandomStream() { return Stream; }

	/** Stage row name, e.g. Forest. None if no run is active. */
	UFUNCTION(BlueprintPure, Category = "Room Flow")
	FName GetCurrentStageId() const;

	UFUNCTION(BlueprintPure, Category = "Room Flow")
	bool IsRunActive() const { return bRunActive; }

	/** Looks up a row in DT_RoomsCPP (e.g. to read a portal's encounter name/icon). */
	UFUNCTION(BlueprintPure, Category = "Room Flow")
	bool GetRoomData(FName RoomId, FRoomRow& OutRow) const;

	/** Looks up a row in DT_StagesCPP. */
	UFUNCTION(BlueprintPure, Category = "Room Flow")
	bool GetStageData(FName StageId, FStageRow& OutRow) const;

	UFUNCTION(BlueprintPure, Category = "Room Flow")
	bool IsCurrentRoomCleared() const { return bCurrentRoomCleared; }

	/** Fired by NotifyRoomCleared once the options are rolled. Portals listen to this. */
	UPROPERTY(BlueprintAssignable, Category = "Room Flow")
	FOnPortalsReady OnPortalsReady;

	// ---- Read-only state (visible in Blueprint for debugging) ----

	UPROPERTY(BlueprintReadOnly, Category = "Room Flow|State")
	FName CurrentWorld;

	UPROPERTY(BlueprintReadOnly, Category = "Room Flow|State")
	int32 CurrentStageIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Room Flow|State")
	FName CurrentRoomId;

	UPROPERTY(BlueprintReadOnly, Category = "Room Flow|State")
	ERoomType CurrentRoomType = ERoomType::Start;

	/** Rooms cleared in this stage (Start and Boss rooms don't count). Compared against MinRoomsBeforeBoss. */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow|State")
	int32 RoomsCompletedThisStage = 0;

	/** Combat rooms cleared in this stage (shops, elites and the start room don't count). Drives wave budgets and which enemies can appear. */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow|State")
	int32 CombatRoomsCompletedThisStage = 0;

	/** Rooms cleared this run, all stages (Start rooms don't count). For difficulty scaling later. */
	UPROPERTY(BlueprintReadOnly, Category = "Room Flow|State")
	int32 RoomsCompletedThisRun = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Room Flow|State")
	int32 RunSeed = 0;

private:
	void RollPortals();
	bool PickRoom(FName StageId, ERoomType Type, const TSet<FName>& Exclude, bool bAllowRepeatFallback, FName& OutRoomId);
	bool OpenRoom(FName RoomId);
	void ResetStageState();
	void EnsureRunForCurrentLevel();
	void OpenCamp();

	FName GetStageIdAt(int32 Index) const;
	int32 GetStageCount() const;

	class UPathfinderMetaSubsystem* GetMeta() const;
	class URunSummarySubsystem* GetSummary() const;

	/** How the current run will be recorded when End Run is called. */
	ERunResult PendingResult = ERunResult::Abandoned;
	FName PendingKillerId;
	FString PendingKillerName;
	/** Without "a" / "an", for the run-end screen. */
	FString PendingKillerTitle;

	bool bRunActive = false;
	bool bCurrentRoomCleared = false;
	int32 OptionalShopsThisStage = 0;

	/** Elite portals offered this stage (taken or skipped). Compared against Min/Max Elites Per Stage. */
	int32 ElitesOfferedThisStage = 0;

	/** Combat and NPC rooms already used this run. */
	TSet<FName> VisitedRooms;

	TArray<FPortalOption> PortalOptions;

	/** Every roll in the run comes from this, so a seed reproduces the run. */
	FRandomStream Stream;
};
