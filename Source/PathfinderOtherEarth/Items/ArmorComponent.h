// ArmorComponent.h
// The suit the player wears over SKM_Quinn. One row per class or subclass in DT_CharacterArmor decides what is worn:
//
//   - Armor Mesh      : that class's suit. All classes share the base suit (SKM_ChromeSuit) until theirs is made.
//   - Nebula Material : goes on the suit's (and the clips') M_Nebula slot, so one suit works in every class color.
//   - Holster Clips   : small pieces that hold a weapon on the suit. Each names the holster socket it belongs to, the same
//                       name the weapon row uses in DT_WeaponDataCPP, and only shows while the equipped weapon uses that
//                       socket. Kept apart from the suit, so a suit never has an empty clip and clips can be shared.
//
// Taking it off: untick Wear Armor in a row (works while playing too), or type Armor.Show 0 (Armor.Show 1 puts it back).
// Looks only: no collision, no stats. Suits must be skinned to SK_Mannequin; they copy the body's pose.
//
// Add it to BP_PlayerCharacter and pick DT_CharacterArmor as Armor Table.
//
// Drop into: Source/PathfinderOtherEarth/Items/ArmorComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "Items/PathfinderTypes.h"
#include "ArmorComponent.generated.h"

class UMaterialInterface;
class USkeletalMesh;
class USkeletalMeshComponent;
class USkillComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UWeaponManagerComponent;

/** A piece on the suit that holds one holstered weapon. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FArmorHolsterClip
{
	GENERATED_BODY()

	/** The holster socket this clip is for: same name as Holster Socket / Off Hand Holster Socket in DT_WeaponDataCPP. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clip", meta = (DisplayName = "Holster Socket"))
	FName HolsterSocket;

	/** Model it with its origin where the weapon's own origin sits in the holster. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clip", meta = (DisplayName = "Clip Mesh"))
	TSoftObjectPtr<UStaticMesh> ClipMesh;

	/** Moves the clip from the socket. Moving the socket itself moves the weapon and the clip together. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clip")
	FTransform Offset;
};

/** DT_CharacterArmor row. Row Name = a subclass (e.g. "BattleMage") or a class ("Wizard"). A subclass without a row uses its class's. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FCharacterArmorRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Off = this class shows the plain body. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor", meta = (DisplayName = "Wear Armor"))
	bool bWearArmor = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor", meta = (DisplayName = "Armor Mesh"))
	TSoftObjectPtr<USkeletalMesh> ArmorMesh;

	/** Empty = the material set on the mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor", meta = (DisplayName = "Nebula Material"))
	TSoftObjectPtr<UMaterialInterface> NebulaMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Armor", meta = (DisplayName = "Holster Clips"))
	TArray<FArmorHolsterClip> HolsterClips;
};

UCLASS(ClassGroup = (Pathfinder), meta = (BlueprintSpawnableComponent, DisplayName = "Armor"))
class PATHFINDEROTHEREARTH_API UArmorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UArmorComponent();

	/** Puts on what the current class, subclass and weapon should wear. Runs by itself when any of them changes. */
	UFUNCTION(BlueprintCallable, Category = "Armor")
	void RefreshArmor();

	/** The suit, or None before one was ever worn. Use it for effects that should sit on the armor. */
	UFUNCTION(BlueprintPure, Category = "Armor")
	USkeletalMeshComponent* GetArmorMesh() const { return ArmorMesh; }

	UFUNCTION(BlueprintPure, Category = "Armor")
	bool IsWearingArmor() const { return bWearing; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** DT_CharacterArmor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.CharacterArmorRow"))
	TObjectPtr<UDataTable> ArmorTable;

	/** Material slot that gets the class's Nebula Material, on suits and clips. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor")
	FName NebulaSlotName = TEXT("M_Nebula");

private:
	UFUNCTION()
	void HandleClassChanged(ECharacterClass NewClass);

	UFUNCTION()
	void HandleSubclassChanged(ESubclass NewSubclass);

	UFUNCTION()
	void HandleWeaponChanged(FName WeaponRow);

	const FCharacterArmorRow* FindRow() const;
	void WearSuit(USkeletalMesh* Mesh, UMaterialInterface* Nebula);
	void WearClips(const FCharacterArmorRow& Row, UMaterialInterface* Nebula);
	void TakeOff();
	void RemoveClips();
	TArray<FName> GetHolsterSocketsInUse() const;

	/** The character's own mesh: the suit copies its pose, outline and overlay effects. */
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Body;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> ArmorMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> ClipMeshes;

	UPROPERTY(Transient)
	TObjectPtr<UWeaponManagerComponent> Weapons;

	UPROPERTY(Transient)
	TObjectPtr<USkillComponent> Skills;

	bool bWearing = false;
	bool bShownByConsole = true;
};
