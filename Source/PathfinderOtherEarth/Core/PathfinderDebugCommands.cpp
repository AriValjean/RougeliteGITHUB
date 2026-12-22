// PathfinderDebugCommands.cpp
// Debug-only console commands that don't belong to one subsystem.
// Not compiled into Shipping builds.
//
//   Run.ReturnToCamp       Ends the current run exactly like a death (death animation, Save Run State,
//                          Reset Run Progress, End Run -> camp) by killing the player instantly.
//                          Ignores Death Defiance / invincibility. Does nothing outside a run.
//
//   Run.StartAtStage <N>   Starts a new run at the Start room of stage N (e.g. 3 = the subclass stage).
//                          Use it from camp, like the Start Run portal (the player's run state isn't reset).
//
//   Room.KillEnemies       Kills every enemy alive right now (the player gets the rewards). The next wave still comes.
//
//   Subclass.Reset         Forgets this run's subclass pick / decline and goes back to the base kit,
//                          so the subclass NPC offers again.
//
// Drop into: Source/PathfinderOtherEarth/Core/PathfinderDebugCommands.cpp

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Combat/HealthComponent.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "Skills/SkillComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogPathfinderDebug, Log, All);

static FAutoConsoleCommandWithWorld GPathfinderReturnToCampCommand(
    TEXT("Run.ReturnToCamp"),
    TEXT("Debug: ends the current run like a death and travels to camp."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
       const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
       const URoomFlowSubsystem* RoomFlow = GI ? GI->GetSubsystem<URoomFlowSubsystem>() : nullptr;
       if (!RoomFlow || !RoomFlow->IsRunActive())
       {
          UE_LOG(LogPathfinderDebug, Warning, TEXT("Run.ReturnToCamp: no run is active (already at camp?)."));
          return;
       }

       APlayerController* PC = World->GetFirstPlayerController();
       APawn* Pawn = PC ? PC->GetPawn() : nullptr;
       UHealthComponent* Health = UHealthComponent::FindHealthComponent(Pawn);
       if (!Health)
       {
          UE_LOG(LogPathfinderDebug, Warning, TEXT("Run.ReturnToCamp: player has no Health Component."));
          return;
       }

       // Uses the normal death flow (Player Death event on BP_PlayerCharacter), so the run ends exactly like a real death.
       UE_LOG(LogPathfinderDebug, Log, TEXT("Run.ReturnToCamp: ending the run."));
       Health->Kill(nullptr);
    }),
    ECVF_Cheat);

static FAutoConsoleCommandWithWorldAndArgs GPathfinderStartAtStageCommand(
    TEXT("Run.StartAtStage"),
    TEXT("Debug: Run.StartAtStage <N> starts a new run at the Start room of stage N (e.g. 3). Use from camp."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
       UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
       URoomFlowSubsystem* RoomFlow = GI ? GI->GetSubsystem<URoomFlowSubsystem>() : nullptr;
       if (!RoomFlow)
       {
          UE_LOG(LogPathfinderDebug, Warning, TEXT("Run.StartAtStage: Room Flow subsystem not found."));
          return;
       }
       if (Args.Num() < 1 || !Args[0].IsNumeric())
       {
          UE_LOG(LogPathfinderDebug, Warning, TEXT("Run.StartAtStage: give a stage number, e.g. Run.StartAtStage 3"));
          return;
       }
       if (RoomFlow->IsRunActive())
       {
          UE_LOG(LogPathfinderDebug, Warning, TEXT("Run.StartAtStage: a run is already active; starting a new one anyway (use it from camp for a clean test)."));
       }

       const int32 Stage = FCString::Atoi(*Args[0]);
       UE_LOG(LogPathfinderDebug, Log, TEXT("Run.StartAtStage: starting a run at stage %d."), Stage);
       RoomFlow->StartRunAtStage(Stage);
    }),
    ECVF_Cheat);

static FAutoConsoleCommandWithWorld GPathfinderKillEnemiesCommand(
    TEXT("Room.KillEnemies"),
    TEXT("Debug: kills every living enemy in the level."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
       APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
       if (!World)
       {
          return;
       }
       for (TActorIterator<AEnemyCharacterBase> It(World); It; ++It)
       {
          if (UHealthComponent* Health = It->IsDead() ? nullptr : UHealthComponent::FindHealthComponent(*It))
          {
             Health->Kill(PC ? PC->GetPawn() : nullptr);
          }
       }
    }),
    ECVF_Cheat);

static FAutoConsoleCommandWithWorld GPathfinderSubclassResetCommand(
    TEXT("Subclass.Reset"),
    TEXT("Debug: forgets this run's subclass pick / decline and goes back to the base kit."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
       APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
       APawn* Pawn = PC ? PC->GetPawn() : nullptr;
       USkillComponent* Skills = Pawn ? Pawn->FindComponentByClass<USkillComponent>() : nullptr;
       if (!Skills)
       {
          UE_LOG(LogPathfinderDebug, Warning, TEXT("Subclass.Reset: player has no Skill Component."));
          return;
       }
       Skills->ResetSubclassChoice();
       UE_LOG(LogPathfinderDebug, Log, TEXT("Subclass.Reset: subclass choice cleared."));
    }),
    ECVF_Cheat);

#endif // !UE_BUILD_SHIPPING
