// WeaponManagerComponent.cpp
// Drop into: Source/PathfinderOtherEarth/Items/WeaponManagerComponent.cpp (same folder as before)

#include "WeaponManagerComponent.h"

#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Core/PathfinderGameMode.h"
#include "Core/PathfinderRunSubsystem.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "Engine/GameInstance.h"
#include "WeaponBase.h"
#include "Balance/WeaponBalance.h"
#include "Engine/Texture2D.h"

DEFINE_LOG_CATEGORY_STATIC(LogWeaponManager, Log, All);

static UPathfinderRunSubsystem* GetRunSubsystem(const UActorComponent* Component);
static UPathfinderMetaSubsystem* GetMetaSubsystem(const UActorComponent* Component);

/** Drops weapon rows that no longer exist in the table (renamed / deleted rows in old saves). */
static void PurgeMissingWeaponRows(const UDataTable* Table, TArray<FName>& Owned, TMap<ECharacterClass, FName>& LastPerClass)
{
	if (!Table)
	{
		return;
	}
	static const FString Context(TEXT("PurgeMissingWeaponRows"));
	Owned.RemoveAll([Table](const FName& Row)
	{
		const bool bMissing = !Table->FindRow<FWeaponData>(Row, Context, false);
		if (bMissing)
		{
			UE_LOG(LogWeaponManager, Warning, TEXT("Saved weapon '%s' no longer exists in %s: removed."), *Row.ToString(), *GetNameSafe(Table));
		}
		return bMissing;
	});
	for (auto It = LastPerClass.CreateIterator(); It; ++It)
	{
		if (!Table->FindRow<FWeaponData>(It.Value(), Context, false))
		{
			It.RemoveCurrent();
		}
	}
}

/**
 * Every class always owns its starter weapon (the Starter Weapon Row in DT_ClassDefinitionsCPP), whether or not
 * the player has played that class yet. Fixes old saves / Class Defaults that name renamed starter rows.
 */
static void GrantAllStarterWeapons(UWeaponManagerComponent* Manager)
{
	if (!Manager)
	{
		return;
	}
	for (const ECharacterClass Class : { ECharacterClass::Rogue, ECharacterClass::Ranger, ECharacterClass::Wizard, ECharacterClass::Warrior })
	{
		const FName Starter = Manager->GetStarterWeaponForClass(Class);
		if (!Starter.IsNone() && !Manager->OwnsWeapon(Starter))
		{
			Manager->AddOwnedWeapon(Starter);
		}
	}
}

UWeaponManagerComponent::UWeaponManagerComponent()
{
	// Event-driven component: nothing to do every frame.
	PrimaryComponentTick.bCanEverTick = false;
}

// ----------------------------------------------------------------------
// Player-facing
// ----------------------------------------------------------------------

bool UWeaponManagerComponent::CanEquipWeapon(FName WeaponRow, EEquipBlockReason& Reason) const
{
	FWeaponData Data;
	if (!GetWeaponData(WeaponRow, Data) || !Data.WeaponActorClass)
	{
		Reason = EEquipBlockReason::InvalidWeapon;
		return false;
	}

	if (!OwnsWeapon(WeaponRow))
	{
		Reason = EEquipBlockReason::NotOwned;
		return false;
	}

	if (Data.OwnerClass != CurrentClass)
	{
		Reason = EEquipBlockReason::WrongClass;
		return false;
	}

	if (WeaponRow == EquippedWeaponRow && IsValid(EquippedWeapon))
	{
		Reason = EEquipBlockReason::AlreadyEquipped;
		return false;
	}

	// The subclass weapon stays in hand for the rest of the run.
	if (HasSubclassWeapon())
	{
		Reason = EEquipBlockReason::NotAllowedHere;
		return false;
	}

	if (!LevelAllowsLoadoutChanges())
	{
		Reason = EEquipBlockReason::NotAllowedHere;
		return false;
	}

	Reason = EEquipBlockReason::None;
	return true;
}

bool UWeaponManagerComponent::TryEquipWeapon(FName WeaponRow, EEquipBlockReason& Reason)
{
	if (!CanEquipWeapon(WeaponRow, Reason))
	{
		return false;
	}
	return EquipWeapon(WeaponRow);
}

bool UWeaponManagerComponent::SetClass(ECharacterClass NewClass)
{
	const bool bChanged = (NewClass != CurrentClass);
	CurrentClass = NewClass;

	const bool bEquipped = EquipWeaponForClass(NewClass);

	if (bChanged)
	{
		OnClassChanged.Broadcast(NewClass);
		PushToRunState();
	}
	return bEquipped;
}

// ----------------------------------------------------------------------
// Mechanics
// ----------------------------------------------------------------------

bool UWeaponManagerComponent::EquipWeapon(FName WeaponRow)
{
	// --- Validate ---------------------------------------------------------
	if (!OwnsWeapon(WeaponRow))
	{
		UE_LOG(LogWeaponManager, Warning, TEXT("EquipWeapon: '%s' is not owned."), *WeaponRow.ToString());
		return false;
	}

	// Already holding this exact weapon: nothing to swap.
	if (WeaponRow == EquippedWeaponRow && IsValid(EquippedWeapon))
	{
		return true;
	}

	FWeaponData Data;
	if (!GetWeaponData(WeaponRow, Data))
	{
		return false; // GetWeaponData logged why
	}

	return SpawnAndEquip(WeaponRow, Data, /*bRememberAsLast*/ true);
}

bool UWeaponManagerComponent::SpawnAndEquip(FName WeaponRow, const FWeaponData& Data, bool bRememberAsLast)
{
	if (!Data.WeaponActorClass)
	{
		UE_LOG(LogWeaponManager, Warning, TEXT("EquipWeapon: row '%s' has no WeaponActorClass."), *WeaponRow.ToString());
		return false;
	}

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UWorld* World = GetWorld();
	if (!Character || !World)
	{
		UE_LOG(LogWeaponManager, Error, TEXT("EquipWeapon: owner is not a Character."));
		return false;
	}

	// --- Swap weapon ------------------------------------------------------
	DestroyEquippedWeapon();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = Character;        // Get Owner inside the weapon returns the character
	SpawnParams.Instigator = Character;   // Get Instigator returns the character (who did the damage)
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AWeaponBase* NewWeapon = World->SpawnActor<AWeaponBase>(Data.WeaponActorClass, Character->GetActorTransform(), SpawnParams);
	if (!NewWeapon)
	{
		UE_LOG(LogWeaponManager, Error, TEXT("EquipWeapon: failed to spawn %s."), *GetNameSafe(Data.WeaponActorClass));
		return false;
	}

	// Blueprint side: Initialize Weapon From Data Table + Attach To Character.
	NewWeapon->OnEquipped(Character, WeaponRow);

	// --- Record & broadcast -----------------------------------------------
	EquippedWeapon = NewWeapon;
	EquippedWeaponRow = WeaponRow;
	if (bRememberAsLast)
	{
		LastWeaponPerClass.Add(Data.OwnerClass, WeaponRow);
	}

	OnEquippedWeaponChanged.Broadcast(WeaponRow);
	if (bRememberAsLast)
	{
		PushToRunState(); // last weapon per class changed
	}
	return true;
}

bool UWeaponManagerComponent::EquipWeaponForClass(ECharacterClass CharacterClass)
{
	// Subclass weapon lent for this run (stage 3 pick). Not owned on purpose, so it skips EquipWeapon's ownership check.
	if (!SubclassWeaponRow.IsNone())
	{
		if (SubclassWeaponRow == EquippedWeaponRow && IsValid(EquippedWeapon))
		{
			return true;
		}

		FWeaponData SubclassData;
		if (GetWeaponData(SubclassWeaponRow, SubclassData) && SubclassData.OwnerClass == CharacterClass
			&& SpawnAndEquip(SubclassWeaponRow, SubclassData, /*bRememberAsLast*/ false))
		{
			return true;
		}

		// Wrong class (class changed) or a bad row: drop it and fall back to the class weapon.
		UE_LOG(LogWeaponManager, Warning, TEXT("Subclass weapon '%s' can't be equipped for this class; using the class weapon."), *SubclassWeaponRow.ToString());
		SubclassWeaponRow = NAME_None;
		if (UPathfinderRunSubsystem* RunState = GetRunSubsystem(this))
		{
			RunState->SubclassWeaponRow = NAME_None;
		}
	}

	// Last weapon this class used.
	const FName LastWeapon = GetLastWeaponForClass(CharacterClass);
	if (!LastWeapon.IsNone())
	{
		if (EquipWeapon(LastWeapon))
		{
			return true;
		}
		// Stale entry (row renamed / no longer owned): forget it and use the starter instead.
		UE_LOG(LogWeaponManager, Warning, TEXT("Last weapon '%s' for this class can't be equipped; using the starter weapon."), *LastWeapon.ToString());
		LastWeaponPerClass.Remove(CharacterClass);
	}

	// Fallback: the class's starter weapon.
	const FName Starter = GetStarterWeaponForClass(CharacterClass);
	if (Starter.IsNone())
	{
		return false; // GetStarterWeaponForClass logged why
	}

	// A class always owns its starter weapon.
	if (!OwnsWeapon(Starter))
	{
		AddOwnedWeapon(Starter);
	}
	return EquipWeapon(Starter);
}

// ----------------------------------------------------------------------
// Subclass weapon (run-only)
// ----------------------------------------------------------------------

bool UWeaponManagerComponent::SetSubclassWeapon(FName WeaponRow)
{
	// Same weapon already out: nothing to do (e.g. SkillComponent restoring after a level load).
	if (WeaponRow == SubclassWeaponRow && (WeaponRow.IsNone() || (WeaponRow == EquippedWeaponRow && IsValid(EquippedWeapon))))
	{
		return true;
	}

	if (!WeaponRow.IsNone())
	{
		FWeaponData Data;
		if (!GetWeaponData(WeaponRow, Data))
		{
			return false; // GetWeaponData logged why
		}
		if (Data.OwnerClass != CurrentClass)
		{
			UE_LOG(LogWeaponManager, Warning, TEXT("SetSubclassWeapon: '%s' has Owner Class %s, but the player is %s. Set Owner Class to the parent class."),
				*WeaponRow.ToString(),
				*StaticEnum<ECharacterClass>()->GetNameStringByValue(static_cast<int64>(Data.OwnerClass)),
				*StaticEnum<ECharacterClass>()->GetNameStringByValue(static_cast<int64>(CurrentClass)));
			return false;
		}
		if (Data.OwnerSubclass == ESubclass::None)
		{
			UE_LOG(LogWeaponManager, Warning, TEXT("SetSubclassWeapon: '%s' has no Owner Subclass set (it works, but tick it so the Weapons tab / crafting can tell it apart)."), *WeaponRow.ToString());
		}
	}

	SubclassWeaponRow = WeaponRow;
	if (UPathfinderRunSubsystem* RunState = GetRunSubsystem(this))
	{
		RunState->SubclassWeaponRow = WeaponRow; // survives room-to-room level loads, cleared with the subclass
	}

	// Subclass weapon if set, otherwise back to the class's own weapon.
	return EquipWeaponForClass(CurrentClass);
}

bool UWeaponManagerComponent::IsRunActive() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const URoomFlowSubsystem* RoomFlow = GameInstance ? GameInstance->GetSubsystem<URoomFlowSubsystem>() : nullptr;
	return RoomFlow && RoomFlow->IsRunActive();
}

FName UWeaponManagerComponent::GetStarterWeaponForClass(ECharacterClass CharacterClass) const
{
	if (!ClassDefinitionTable)
	{
		UE_LOG(LogWeaponManager, Error, TEXT("ClassDefinitionTable is not set on %s."), *GetNameSafe(this));
		return NAME_None;
	}

	// DT_ClassDefinitions row names match the enum names (Rogue, Ranger...).
	const FName ClassRow(*StaticEnum<ECharacterClass>()->GetNameStringByValue(static_cast<int64>(CharacterClass)));

	static const FString Context(TEXT("UWeaponManagerComponent::GetStarterWeaponForClass"));
	const FClassDefinition* ClassDef = ClassDefinitionTable->FindRow<FClassDefinition>(ClassRow, Context, false);
	if (!ClassDef)
	{
		UE_LOG(LogWeaponManager, Warning, TEXT("No class row '%s' in %s."), *ClassRow.ToString(), *GetNameSafe(ClassDefinitionTable));
		return NAME_None;
	}
	return ClassDef->StarterWeaponRow;
}

FName UWeaponManagerComponent::GetCompareWeaponRow(FName SelectedRow) const
{
	FWeaponData Selected;
	if (!GetWeaponData(SelectedRow, Selected))
	{
		return NAME_None;
	}

	// Last weapon used with the selected weapon's class; never used yet -> that class's starter weapon.
	FName Compare = GetLastWeaponForClass(Selected.OwnerClass);
	if (Compare.IsNone())
	{
		Compare = GetStarterWeaponForClass(Selected.OwnerClass);
	}

	// Comparing a weapon with itself is pointless: the card shows no differences.
	return (Compare == SelectedRow) ? NAME_None : Compare;
}

// ----------------------------------------------------------------------
// Collection
// ----------------------------------------------------------------------

void UWeaponManagerComponent::AddOwnedWeapon(FName WeaponRow)
{
	// Check first so the dispatcher only fires for weapons that are actually new.
	if (WeaponRow.IsNone() || OwnedWeapons.Contains(WeaponRow))
	{
		return;
	}

	OwnedWeapons.Add(WeaponRow);
	OnOwnedWeaponsChanged.Broadcast(WeaponRow);
	PushToRunState();
}

bool UWeaponManagerComponent::OwnsWeapon(FName WeaponRow) const
{
	return OwnedWeapons.Contains(WeaponRow);
}

// ----------------------------------------------------------------------
// Persistence
// ----------------------------------------------------------------------

FWeaponManagerSaveData UWeaponManagerComponent::GetSaveData() const
{
	FWeaponManagerSaveData SaveData;
	SaveData.bHasData = true;
	SaveData.OwnedWeapons = OwnedWeapons;
	SaveData.LastWeaponPerClass = LastWeaponPerClass;
	SaveData.CurrentClass = CurrentClass;
	return SaveData;
}

void UWeaponManagerComponent::LoadSaveData(const FWeaponManagerSaveData& SaveData)
{
	if (!SaveData.bHasData)
	{
		return; // First level of a new game: keep Class Defaults.
	}

	OwnedWeapons = SaveData.OwnedWeapons;
	LastWeaponPerClass = SaveData.LastWeaponPerClass;
	CurrentClass = SaveData.CurrentClass;

	// Old saves can name rows that were renamed since (Swordsman_Base_Weapon...): drop them.
	PurgeMissingWeaponRows(WeaponDataTable, OwnedWeapons, LastWeaponPerClass);

	// None = "whole list changed", so bound widgets refresh.
	OnOwnedWeaponsChanged.Broadcast(NAME_None);
	OnClassChanged.Broadcast(CurrentClass);
}

// ----------------------------------------------------------------------
// Getters
// ----------------------------------------------------------------------

TArray<FName> UWeaponManagerComponent::GetOwnedWeaponsSorted() const
{
	TArray<FName> Sorted = OwnedWeapons;
	if (!WeaponDataTable)
	{
		return Sorted;
	}

	static const FString Context(TEXT("UWeaponManagerComponent::GetOwnedWeaponsSorted"));

	// Stable sort keeps the owned order for weapons that compare equal (e.g. rows missing from the table).
	Sorted.StableSort([this](const FName& A, const FName& B)
	{
		const FWeaponData* DataA = WeaponDataTable->FindRow<FWeaponData>(A, Context, false);
		const FWeaponData* DataB = WeaponDataTable->FindRow<FWeaponData>(B, Context, false);
		if (!DataA || !DataB)
		{
			return DataA != nullptr; // valid rows before missing ones
		}

		// 1. Class, in enum order (Rogue, Ranger, Wizard, Swordsman).
		if (DataA->OwnerClass != DataB->OwnerClass)
		{
			return static_cast<uint8>(DataA->OwnerClass) < static_cast<uint8>(DataB->OwnerClass);
		}

		// 2. Rarity, highest first.
		if (DataA->Rarity != DataB->Rarity)
		{
			return static_cast<uint8>(DataA->Rarity) > static_cast<uint8>(DataB->Rarity);
		}

		// 3. Display name, alphabetical.
		return DataA->DisplayName.CompareTo(DataB->DisplayName) < 0;
	});

	return Sorted;
}

FName UWeaponManagerComponent::GetLastWeaponForClass(ECharacterClass CharacterClass) const
{
	const FName* Found = LastWeaponPerClass.Find(CharacterClass);
	return Found ? *Found : NAME_None;
}

bool UWeaponManagerComponent::GetWeaponData(FName WeaponRow, FWeaponData& OutData) const
{
	if (!WeaponDataTable)
	{
		UE_LOG(LogWeaponManager, Error, TEXT("WeaponDataTable is not set on %s."), *GetNameSafe(this));
		return false;
	}

	static const FString Context(TEXT("UWeaponManagerComponent::GetWeaponData"));
	const FWeaponData* Found = WeaponDataTable->FindRow<FWeaponData>(WeaponRow, Context, /*bWarnIfRowMissing*/ false);
	if (!Found)
	{
		UE_LOG(LogWeaponManager, Warning, TEXT("No row '%s' in %s."), *WeaponRow.ToString(), *GetNameSafe(WeaponDataTable));
		return false;
	}

	OutData = *Found;

	// Balance numbers (damage, attack speed, crit) come from DT_WeaponBalanceCPP when it has this row,
	// so weapon cards / comparisons show the same numbers the weapon fights with.
	UWeaponBalanceLibrary::ApplyWeaponBalance(WeaponRow, OutData);
	return true;
}

// ----------------------------------------------------------------------
// Rules & cleanup
// ----------------------------------------------------------------------

bool UWeaponManagerComponent::LevelAllowsLoadoutChanges() const
{
	const UWorld* World = GetWorld();
	const APathfinderGameMode* GameMode = World ? World->GetAuthGameMode<APathfinderGameMode>() : nullptr;
	if (!GameMode)
	{
		UE_LOG(LogWeaponManager, Warning, TEXT("This level's Game Mode is not a PathfinderGameMode, so loadout changes are blocked."));
		return false;
	}
	return GameMode->AllowsLoadoutChanges();
}

static UPathfinderRunSubsystem* GetRunSubsystem(const UActorComponent* Component)
{
	const UWorld* World = Component ? Component->GetWorld() : nullptr;
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UPathfinderRunSubsystem>() : nullptr;
}

static UPathfinderMetaSubsystem* GetMetaSubsystem(const UActorComponent* Component)
{
	const UWorld* World = Component ? Component->GetWorld() : nullptr;
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr;
}

void UWeaponManagerComponent::BeginPlay()
{
	Super::BeginPlay();

	// Restore what the previous level (or the save file) stored. New game: bHasData is false, Class Defaults stay.
	if (UPathfinderRunSubsystem* RunState = GetRunSubsystem(this))
	{
		LoadSaveData(RunState->WeaponSave);

		// Mid-run level load: the character's first equip (Set Class in BeginPlay) goes straight to the subclass
		// weapon, so there is no class-weapon pop. At camp there is no run, so the class weapon comes back.
		SubclassWeaponRow = IsRunActive() ? RunState->SubclassWeaponRow : NAME_None;
	}

	// New game too (Class Defaults can still name old rows), then make sure every class owns its starter.
	PurgeMissingWeaponRows(WeaponDataTable, OwnedWeapons, LastWeaponPerClass);
	GrantAllStarterWeapons(this);

	if (UPathfinderMetaSubsystem* Meta = GetMetaSubsystem(this))
	{
		Meta->OnSaveReset.AddUniqueDynamic(this, &UWeaponManagerComponent::HandleSaveReset);
	}
}

void UWeaponManagerComponent::PushToRunState()
{
	if (UPathfinderRunSubsystem* RunState = GetRunSubsystem(this))
	{
		RunState->WeaponSave = GetSaveData();
	}
	if (UPathfinderMetaSubsystem* Meta = GetMetaSubsystem(this))
	{
		Meta->RequestSave();
	}
}

void UWeaponManagerComponent::HandleSaveReset()
{
	// Class Defaults of BPC_WeaponManager = a brand-new player.
	const UWeaponManagerComponent* Defaults = GetClass()->GetDefaultObject<UWeaponManagerComponent>();
	OwnedWeapons = Defaults->OwnedWeapons;
	LastWeaponPerClass.Reset();
	SubclassWeaponRow = NAME_None;
	CurrentClass = Defaults->CurrentClass;
	PurgeMissingWeaponRows(WeaponDataTable, OwnedWeapons, LastWeaponPerClass);
	GrantAllStarterWeapons(this);

	OnOwnedWeaponsChanged.Broadcast(NAME_None);
	OnClassChanged.Broadcast(CurrentClass);

	// Re-equip the starting class's starter weapon (also pushes the reset state).
	DestroyEquippedWeapon();
	EquipWeaponForClass(CurrentClass);
	PushToRunState();
}

void UWeaponManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Store state for the next level (portal travel, death/respawn).
	if (UPathfinderRunSubsystem* RunState = GetRunSubsystem(this))
	{
		RunState->WeaponSave = GetSaveData();
	}

	if (UPathfinderMetaSubsystem* Meta = GetMetaSubsystem(this))
	{
		Meta->OnSaveReset.RemoveDynamic(this, &UWeaponManagerComponent::HandleSaveReset);
	}

	// The weapon is a separate actor: don't leave it floating in the level if the character goes away.
	DestroyEquippedWeapon();
	Super::EndPlay(EndPlayReason);
}

void UWeaponManagerComponent::DestroyEquippedWeapon()
{
	if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->OnUnequipped();
		EquippedWeapon->Destroy();
	}

	EquippedWeapon = nullptr;
	EquippedWeaponRow = NAME_None;
}

// ----------------------------------------------------------------------
// Crosshair
// ----------------------------------------------------------------------

void UWeaponManagerComponent::GetCrosshairForWeapon(FName WeaponRow, UTexture2D*& Texture, FVector2D& Size) const
{
	FWeaponData Data;
	if (!WeaponRow.IsNone() && GetWeaponData(WeaponRow, Data) && Data.RangedSlot.CrosshairTexture)
	{
		Texture = Data.RangedSlot.CrosshairTexture;
		Size = Data.RangedSlot.CrosshairSize;
		return;
	}

	// Row has no crosshair (or is missing): BPC_WeaponManager's default.
	Texture = DefaultCrosshairTexture;
	Size = DefaultCrosshairSize;
}
