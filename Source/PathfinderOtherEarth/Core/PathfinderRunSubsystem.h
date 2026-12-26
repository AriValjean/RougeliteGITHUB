// PathfinderRunSubsystem.h
// Lives as long as the Game Instance, so data here survives level travel (camp -> run -> camp).
// Components copy their state in whenever it changes (and in EndPlay), and read it back in BeginPlay.
//
// Permanent data here (weapons, class, crafting materials) is also written to disk:
// UPathfinderMetaSubsystem copies it into the MetaProgress save file and loads it back on startup.
// The subclass is RUN-ONLY: it is never written to disk and is cleared whenever no run is active.
//
// The player's accessories and health are RUN-ONLY too (FPlayerRunState). Every room is a new level with a new character, so:
//   Room Flow calls Save Player before it opens the next room,
//   BP_PlayerCharacter calls Restore Player once its stats are set up,
//   Room Flow calls Reset Run when a run starts and when it ends. Nothing else should reset run data.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Items/WeaponManagerComponent.h"
#include "Inventory/InventoryTypes.h"
#include "PathfinderRunSubsystem.generated.h"

class APawn;

/** What the player takes from one room to the next. Gone when the run is over. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FPlayerRunState
{
    GENERATED_BODY()

    /** False = nothing saved: the player starts fresh (first room of a run, camp). */
    UPROPERTY(BlueprintReadOnly, Category = "Run State|Player")
    bool bHasData = false;

    /** Accessory row -> how many copies. */
    UPROPERTY(BlueprintReadOnly, Category = "Run State|Player")
    TMap<FName, int32> AccessoryCounts;

    UPROPERTY(BlueprintReadOnly, Category = "Run State|Player")
    float CurrentHealth = 0.f;
};

UCLASS()
class PATHFINDEROTHEREARTH_API UPathfinderRunSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    /** Weapon collection, current class and last weapon per class. Written/read by UWeaponManagerComponent. */
    UPROPERTY(BlueprintReadWrite, Category = "Run State")
    FWeaponManagerSaveData WeaponSave;

    /** False until the inventory has stored something, so a new game keeps BPC_InventoryManager's defaults. */
    UPROPERTY(BlueprintReadOnly, Category = "Run State")
    bool bHasInventoryData = false;

    /** Crafting material stacks. Written/read by UInventoryManagerComponent. Kept on death. */
    UPROPERTY(BlueprintReadOnly, Category = "Run State")
    TArray<FInventoryEntry> InventorySave;

    /** Subclass picked at the stage 3 NPC this run (None = no subclass). Written/read by USkillComponent. */
    UPROPERTY(BlueprintReadOnly, Category = "Run State|Subclass")
    ESubclass Subclass = ESubclass::None;

    /** True once the player picked OR declined a subclass this run, so the NPC doesn't offer again. */
    UPROPERTY(BlueprintReadOnly, Category = "Run State|Subclass")
    bool bSubclassChoiceMade = false;

    /** This run's subclass weapon row (None = class weapon). Run-only like Subclass. Written by UWeaponManagerComponent. */
    UPROPERTY(BlueprintReadOnly, Category = "Run State|Subclass")
    FName SubclassWeaponRow;

    /** The player's accessories and health, for the next room. Filled by Save Player. */
    UPROPERTY(BlueprintReadOnly, Category = "Run State|Player")
    FPlayerRunState PlayerState;

    /** Remembers the player's accessories and health for the next room. Does nothing for a missing or dead player. */
    UFUNCTION(BlueprintCallable, Category = "Run State|Player")
    void SavePlayer(const APawn* Player);

    /** Gives a new room's character what Save Player remembered. Does nothing if nothing was saved.
     *  Call it once the character's class and stats are set up: accessories first, then health, because accessories can raise Max Health. */
    UFUNCTION(BlueprintCallable, Category = "Run State|Player")
    void RestorePlayer(APawn* Player);

    /** Forgets everything that only lasts one run: accessories, health and the subclass. Weapons and materials stay.
     *  Called by Room Flow when a run starts and when it ends. */
    UFUNCTION(BlueprintCallable, Category = "Run State")
    void ResetRun();

    /** Clears the stored weapon data so the next level uses Class Defaults (e.g. starting a brand-new game). */
    UFUNCTION(BlueprintCallable, Category = "Run State")
    void ResetWeaponSave() { WeaponSave = FWeaponManagerSaveData(); }

    /** Forgets this run's subclass choice (run ended, or the Subclass.Reset debug command). */
    UFUNCTION(BlueprintCallable, Category = "Run State|Subclass")
    void ResetSubclass()
    {
       Subclass = ESubclass::None;
       bSubclassChoiceMade = false;
       SubclassWeaponRow = NAME_None;
    }

    /** Clears stored weapons, inventory and everything about the current run (used by Meta.ResetSave / a new game). */
    UFUNCTION(BlueprintCallable, Category = "Run State")
    void ResetAll()
    {
       ResetWeaponSave();
       bHasInventoryData = false;
       InventorySave.Reset();
       ResetRun();
    }
};
