// ArmorComponent.cpp
// Drop into: Source/PathfinderOtherEarth/Items/ArmorComponent.cpp

#include "Items/ArmorComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "HAL/IConsoleManager.h"
#include "Items/WeaponManagerComponent.h"
#include "Materials/MaterialInterface.h"
#include "Skills/SkillComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogArmor, Log, All);

static TAutoConsoleVariable<int32> CVarArmorShow(
	TEXT("Armor.Show"),
	1,
	TEXT("1 = the player wears the suit from DT_CharacterArmor, 0 = plain body. Works while playing."),
	ECVF_Default);

// Named, so helpers with the same name in other files can't clash in a unity build.
namespace ArmorHelpers
{
	/** "BattleMage", "Wizard": the enum value's name, which is also the row name. */
	template <typename TEnum>
	FName ToRowName(TEnum Value)
	{
		return FName(*StaticEnum<TEnum>()->GetNameStringByValue(static_cast<int64>(Value)));
	}

	/** Armor is for looks: it must never block, overlap or touch the navmesh. */
	void MakeLooksOnly(UPrimitiveComponent* Mesh)
	{
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCanEverAffectNavigation(false);
	}

	/** Same outline as the body, so the line goes around the armor and not around the skin under it. */
	void CopyOutline(const UPrimitiveComponent* From, UPrimitiveComponent* To)
	{
		To->SetCustomDepthStencilValue(From->CustomDepthStencilValue);
		To->SetRenderCustomDepth(From->bRenderCustomDepth);
	}
}

UArmorComponent::UArmorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UArmorComponent::BeginPlay()
{
	Super::BeginPlay();

	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	Body = Character ? Character->GetMesh() : nullptr;
	if (!Body || !ArmorTable)
	{
		UE_LOG(LogArmor, Warning, TEXT("Armor on %s needs a Character owner and an Armor Table. No armor."), *GetNameSafe(GetOwner()));
		SetComponentTickEnabled(false);
		return;
	}

	Weapons = GetOwner()->FindComponentByClass<UWeaponManagerComponent>();
	if (Weapons)
	{
		Weapons->OnClassChanged.AddUniqueDynamic(this, &UArmorComponent::HandleClassChanged);
		Weapons->OnEquippedWeaponChanged.AddUniqueDynamic(this, &UArmorComponent::HandleWeaponChanged);
	}
	Skills = GetOwner()->FindComponentByClass<USkillComponent>();
	if (Skills)
	{
		Skills->OnSubclassChanged.AddUniqueDynamic(this, &UArmorComponent::HandleSubclassChanged);
	}
	// Editing the table while playing (Wear Armor, a new clip) shows right away.
	ArmorTable->OnDataTableChanged().AddUObject(this, &UArmorComponent::RefreshArmor);

	bShownByConsole = CVarArmorShow.GetValueOnGameThread() != 0;
	RefreshArmor();
}

void UArmorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Weapons)
	{
		Weapons->OnClassChanged.RemoveDynamic(this, &UArmorComponent::HandleClassChanged);
		Weapons->OnEquippedWeaponChanged.RemoveDynamic(this, &UArmorComponent::HandleWeaponChanged);
	}
	if (Skills)
	{
		Skills->OnSubclassChanged.RemoveDynamic(this, &UArmorComponent::HandleSubclassChanged);
	}
	if (ArmorTable)
	{
		ArmorTable->OnDataTableChanged().RemoveAll(this);
	}
	RemoveClips();
	if (ArmorMesh)
	{
		ArmorMesh->DestroyComponent();
		ArmorMesh = nullptr;
	}
	bWearing = false;

	Super::EndPlay(EndPlayReason);
}

void UArmorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const bool bShow = CVarArmorShow.GetValueOnGameThread() != 0;
	if (bShow != bShownByConsole)
	{
		bShownByConsole = bShow;
		RefreshArmor();
	}

	// Body effects (dash nebula, hit flash) are overlay materials on the body, which the suit covers: show them on the suit too.
	if (bWearing && ArmorMesh && Body)
	{
		UMaterialInterface* Overlay = Body->GetOverlayMaterial();
		if (ArmorMesh->GetOverlayMaterial() != Overlay)
		{
			ArmorMesh->SetOverlayMaterial(Overlay);
		}
	}
}

void UArmorComponent::HandleClassChanged(ECharacterClass NewClass)
{
	RefreshArmor();
}

void UArmorComponent::HandleSubclassChanged(ESubclass NewSubclass)
{
	RefreshArmor();
}

void UArmorComponent::HandleWeaponChanged(FName WeaponRow)
{
	RefreshArmor();
}

const FCharacterArmorRow* UArmorComponent::FindRow() const
{
	const ESubclass Subclass = Skills ? Skills->GetCurrentSubclass() : ESubclass::None;
	if (Subclass != ESubclass::None)
	{
		if (const FCharacterArmorRow* Row = ArmorTable->FindRow<FCharacterArmorRow>(ArmorHelpers::ToRowName(Subclass), TEXT("Armor"), false))
		{
			return Row;
		}
	}
	const ECharacterClass CharacterClass = Weapons ? Weapons->GetCurrentClass() : ECharacterClass::None;
	return ArmorTable->FindRow<FCharacterArmorRow>(ArmorHelpers::ToRowName(CharacterClass), TEXT("Armor"), false);
}

void UArmorComponent::RefreshArmor()
{
	if (!Body || !ArmorTable)
	{
		return;
	}

	const FCharacterArmorRow* Row = bShownByConsole ? FindRow() : nullptr;
	USkeletalMesh* Mesh = Row && Row->bWearArmor ? Row->ArmorMesh.LoadSynchronous() : nullptr;
	if (!Mesh)
	{
		TakeOff();
		return;
	}

	UMaterialInterface* Nebula = Row->NebulaMaterial.LoadSynchronous();
	WearSuit(Mesh, Nebula);
	WearClips(*Row, Nebula);
}

void UArmorComponent::WearSuit(USkeletalMesh* Mesh, UMaterialInterface* Nebula)
{
	if (!ArmorMesh)
	{
		ArmorMesh = NewObject<USkeletalMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		ArmorHelpers::MakeLooksOnly(ArmorMesh);
		ArmorMesh->bUseBoundsFromLeaderPoseComponent = true;
		ArmorMesh->SetupAttachment(Body);
		ArmorMesh->RegisterComponent();
	}

	if (ArmorMesh->GetSkeletalMeshAsset() != Mesh)
	{
		ArmorMesh->SetSkeletalMeshAsset(Mesh);
		ArmorMesh->SetLeaderPoseComponent(Body, true);
	}
	ArmorMesh->EmptyOverrideMaterials(); // back to the mesh's own materials: the last class's nebula or suit can differ
	if (Nebula)
	{
		ArmorMesh->SetMaterialByName(NebulaSlotName, Nebula);
	}
	ArmorHelpers::CopyOutline(Body, ArmorMesh);
	ArmorMesh->SetVisibility(true);
	bWearing = true;
}

void UArmorComponent::WearClips(const FCharacterArmorRow& Row, UMaterialInterface* Nebula)
{
	RemoveClips();
	if (Row.HolsterClips.IsEmpty())
	{
		return;
	}

	const TArray<FName> SocketsInUse = GetHolsterSocketsInUse();
	for (const FArmorHolsterClip& Clip : Row.HolsterClips)
	{
		if (Clip.HolsterSocket.IsNone() || !SocketsInUse.Contains(Clip.HolsterSocket))
		{
			continue;
		}
		UStaticMesh* Mesh = Clip.ClipMesh.LoadSynchronous();
		if (!Mesh || !Body->DoesSocketExist(Clip.HolsterSocket))
		{
			UE_LOG(LogArmor, Warning, TEXT("Holster clip for %s skipped: no Clip Mesh, or the body has no such socket."), *Clip.HolsterSocket.ToString());
			continue;
		}

		UStaticMeshComponent* ClipMesh = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		ArmorHelpers::MakeLooksOnly(ClipMesh);
		ClipMesh->SetStaticMesh(Mesh);
		if (Nebula)
		{
			ClipMesh->SetMaterialByName(NebulaSlotName, Nebula);
		}
		ClipMesh->SetupAttachment(Body, Clip.HolsterSocket);
		ClipMesh->SetRelativeTransform(Clip.Offset);
		ArmorHelpers::CopyOutline(Body, ClipMesh);
		ClipMesh->RegisterComponent();
		ClipMeshes.Add(ClipMesh);
	}
}

TArray<FName> UArmorComponent::GetHolsterSocketsInUse() const
{
	TArray<FName> Sockets;
	FWeaponData Weapon;
	if (Weapons && Weapons->GetWeaponData(Weapons->GetEquippedWeaponRow(), Weapon))
	{
		for (const FAttackSlot* Slot : { &Weapon.RangedSlot, &Weapon.MeleeSlot })
		{
			Sockets.AddUnique(Slot->HolsterSocket);
			// The off hand only holds something when it has a draw socket.
			if (!Slot->OffHandDrawSocket.IsNone())
			{
				Sockets.AddUnique(Slot->OffHandHolsterSocket);
			}
		}
	}
	Sockets.Remove(NAME_None);
	return Sockets;
}

void UArmorComponent::TakeOff()
{
	RemoveClips();
	if (ArmorMesh)
	{
		ArmorMesh->SetOverlayMaterial(nullptr);
		ArmorMesh->SetVisibility(false);
	}
	bWearing = false;
}

void UArmorComponent::RemoveClips()
{
	for (UStaticMeshComponent* Clip : ClipMeshes)
	{
		if (Clip)
		{
			Clip->DestroyComponent();
		}
	}
	ClipMeshes.Reset();
}
