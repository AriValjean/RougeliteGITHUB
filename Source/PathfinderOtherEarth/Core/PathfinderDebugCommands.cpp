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
//   Subclass.Set <Name>    Turns the player into that subclass right away, base class included (e.g. Subclass.Set Monk).
//                          Works anywhere, also in camp. Upper/lower case, spaces and underscores don't matter.
//                          Starting a run clears it, like every run. The base class stays changed, like at the class NPC.
//
//   Subclass.Reset         Forgets this run's subclass pick / decline and goes back to the base kit,
//                          so the subclass NPC offers again.
//
// Drop into: Source/PathfinderOtherEarth/Core/PathfinderDebugCommands.cpp

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Combat/HealthComponent.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "Items/WeaponManagerComponent.h"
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

namespace PathfinderSubclassDebug
{
    /** Prints to the Output Log and to the top left of the screen. */
    static void Report(const FString& Message, bool bSuccess)
    {
       if (bSuccess)
       {
          UE_LOG(LogPathfinderDebug, Log, TEXT("%s"), *Message);
       }
       else
       {
          UE_LOG(LogPathfinderDebug, Warning, TEXT("%s"), *Message);
       }
       if (GEngine)
       {
          GEngine->AddOnScreenDebugMessage(INDEX_NONE, 5.f, bSuccess ? FColor::Green : FColor::Orange, Message);
       }
    }

    /** "Battle Mage", "battle_mage" and "BattleMage" are the same. None if nothing fits; OutNames lists what can be typed. */
    static ESubclass FindSubclass(const FString& Typed, FString& OutNames)
    {
       FString Wanted;
       for (const TCHAR Char : Typed)
       {
          if (FChar::IsAlnum(Char))
          {
             Wanted.AppendChar(Char);
          }
       }

       const UEnum* Enum = StaticEnum<ESubclass>();
       TArray<FString> Names;
       for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index) // the last entry is the hidden _MAX
       {
          const ESubclass Subclass = static_cast<ESubclass>(Enum->GetValueByIndex(Index));
          if (Subclass == ESubclass::None)
          {
             continue;
          }
          const FString Name = Enum->GetNameStringByIndex(Index);
          if (Name.Equals(Wanted, ESearchCase::IgnoreCase))
          {
             return Subclass;
          }
          Names.Add(Name);
       }
       OutNames = FString::Join(Names, TEXT(", "));
       return ESubclass::None;
    }

    static void Set(const TArray<FString>& Args, UWorld* World)
    {
       const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
       const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
       USkillComponent* Skills = Pawn ? Pawn->FindComponentByClass<USkillComponent>() : nullptr;
       UWeaponManagerComponent* Weapons = Pawn ? Pawn->FindComponentByClass<UWeaponManagerComponent>() : nullptr;
       if (!Skills || !Weapons)
       {
          Report(TEXT("Subclass.Set: no player with a Skill Component and Weapon Manager found. Press Play first."), false);
          return;
       }

       FString Names;
       const ESubclass Subclass = FindSubclass(FString::Join(Args, TEXT("")), Names);
       if (Subclass == ESubclass::None)
       {
          Report(FString::Printf(TEXT("Subclass.Set: use one of these names: %s"), *Names), false);
          return;
       }

       FSubclassDefinition Data;
       if (!Skills->GetSubclassData(Subclass, Data))
       {
          Report(TEXT("Subclass.Set: that subclass has no row in DT_SubclassesCPP."), false);
          return;
       }

       // Back to the base kit first, so nothing of the old subclass (weapon, stats, run state) is left over.
       Skills->ResetSubclassChoice();
       if (Weapons->GetCurrentClass() != Data.ParentClass)
       {
          Weapons->SetClass(Data.ParentClass);
       }

       // In a run: pick it like at the NPC, so it stays through the next rooms. In camp there is no run to save it to.
       if (!Skills->CanChooseSubclass() || !Skills->ChooseSubclass(Subclass))
       {
          Skills->SetSubclass(Subclass);
       }
       Report(FString::Printf(TEXT("Subclass.Set: you are now %s."), *StaticEnum<ESubclass>()->GetDisplayNameTextByValue(static_cast<int64>(Subclass)).ToString()), true);
    }
}

static FAutoConsoleCommandWithWorldAndArgs GPathfinderSubclassSetCommand(
    TEXT("Subclass.Set"),
    TEXT("Debug: Subclass.Set <Name> turns the player into that subclass, base class included (e.g. Monk). Works in camp too."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PathfinderSubclassDebug::Set),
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
