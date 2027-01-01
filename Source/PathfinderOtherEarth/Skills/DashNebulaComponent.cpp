// DashNebulaComponent.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/DashNebulaComponent.cpp

#include "Skills/DashNebulaComponent.h"

#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Items/WeaponManagerComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Skills/SkillBase.h"
#include "Skills/DashNebulaProfile.h"
#include "Combat/CombatFX.h"
#include "Skills/SkillComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogDashNebula, Log, All);

namespace DashNebula
{
	static const FName Color(TEXT("Color"));
	static const FName Fill(TEXT("Fill"));
	static const FName Dissolve(TEXT("Dissolve"));
	static const FName Seed(TEXT("Seed"));
	static const FName BodyOpacity(TEXT("BodyOpacity"));
	static const FName CameraFade(TEXT("CameraFade"));
	static const FName Shell(TEXT("Shell"));
	static const FName Swell(TEXT("Swell"));
	static const FName Intensity(TEXT("Intensity"));
}

UDashNebulaComponent::UDashNebulaComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// After movement and animation, so each after image copies this frame's finished pose.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UDashNebulaComponent::BeginPlay()
{
	Super::BeginPlay();

	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		SourceMesh = Character->GetMesh();
	}

	if (!SourceMesh) return;
	Skills = GetOwner()->FindComponentByClass<USkillComponent>();
	if (Skills)
	{
		Skills->OnSkillActivated.AddUniqueDynamic(this, &UDashNebulaComponent::HandleSkillActivated);
		PrepareProfile();
	}
}

void UDashNebulaComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Skills)
	{
		Skills->OnSkillActivated.RemoveDynamic(this, &UDashNebulaComponent::HandleSkillActivated);
	}
	RemoveCastOverlay();
	for (FNebulaAfterImage& Image : Images)
	{
		if (Image.Mesh)
		{
			Image.Mesh->DestroyComponent();
		}
	}
	Images.Reset();

	Super::EndPlay(EndPlayReason);
}

bool UDashNebulaComponent::PrepareProfile()
{
	USkillBase* Dash = Skills ? Skills->GetSkill(ESkillSlot::Dash) : nullptr;
	const FCombatFXRow* Row = Dash && Dash->CombatFXTable
		? Dash->CombatFXTable->FindRow<FCombatFXRow>(Dash->GetSkillRow(), TEXT("Dash Nebula"), false) : nullptr;
	UDashNebulaProfile* Selected = Row ? Row->DashNebulaProfile.Get() : nullptr;
	if (!Selected || !Selected->Material || !SourceMesh) return false;
	TrackedDash = Dash;
	const int32 Count = FMath::Clamp(Selected->ImageCount, 1, 20);
	if (Profile == Selected && CastMaterial && NebulaMaterial == Selected->Material && Images.Num() == Count) return true;
	RemoveCastOverlay();
	for (FNebulaAfterImage& Image : Images)
	{
		if (Image.Mesh) Image.Mesh->DestroyComponent();
	}
	Images.Reset();
	NextImage = 0;
	Profile = Selected;
	NebulaMaterial = Profile->Material;
	MaxImages = Count;
	FallbackColor = Profile->MainColor;
	ImageSpacing = FMath::Max(1.f, Profile->Spacing);
	ImageHoldTime = FMath::Max(0.f, Profile->HoldTime);
	ImageDissolveTime = FMath::Max(0.01f, Profile->DissolveTime);
	CastFillTime = FMath::Max(0.01f, Profile->FillTime);
	CastDissolveTime = FMath::Max(0.01f, Profile->BurnTime);
	CastMaterial = UMaterialInstanceDynamic::Create(NebulaMaterial, this);
	CastMaterial->SetScalarParameterValue(DashNebula::BodyOpacity, Profile->CastOpacity);
	CastMaterial->SetScalarParameterValue(DashNebula::CameraFade, 0.f);
	CastMaterial->SetScalarParameterValue(DashNebula::Shell, 0.f);
	CastMaterial->SetScalarParameterValue(DashNebula::Swell, 7.f);
	CastMaterial->SetScalarParameterValue(DashNebula::Intensity, Profile->CastIntensity);
	CreateImages();
	return true;
}

void UDashNebulaComponent::ApplyPalette(UMaterialInstanceDynamic* Instance) const
{
	Instance->SetVectorParameterValue(DashNebula::Color, Color);
	Instance->SetVectorParameterValue(TEXT("DeepColor"), Profile->DeepColor);
	Instance->SetVectorParameterValue(TEXT("HighlightColor"), Profile->HighlightColor);
}

void UDashNebulaComponent::CreateImages()
{
	// Made once and reused, so a dash never creates components in the middle of combat.
	Images.SetNum(MaxImages);
	for (FNebulaAfterImage& Image : Images)
	{
		UPoseableMeshComponent* Mesh = NewObject<UPoseableMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		Mesh->SetSkinnedAssetAndUpdate(SourceMesh->GetSkinnedAsset());
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCastShadow(false);
		Mesh->SetReceivesDecals(false);
		// No custom depth, so the outline post process ignores after images.
		Mesh->SetRenderCustomDepth(false);
		// The gas layer puffs outside the mesh. Without this it can pop out at the screen edge.
		Mesh->SetBoundsScale(1.4f);
		Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		Mesh->SetVisibility(false);
		// Not attached to anything: an after image stays where it was left.
		Mesh->RegisterComponent();

		Image.Mesh = Mesh;
		Image.BodyMaterial = UMaterialInstanceDynamic::Create(NebulaMaterial, this);
		Image.BodyMaterial->SetScalarParameterValue(DashNebula::Fill, 1.0f);
		Image.BodyMaterial->SetScalarParameterValue(DashNebula::BodyOpacity, Profile->ImageOpacity);
		Image.BodyMaterial->SetScalarParameterValue(DashNebula::CameraFade, Profile->bCameraFade ? 1.f : 0.f);
		Image.BodyMaterial->SetScalarParameterValue(DashNebula::Shell, 0.0f);

		Image.GasMaterial = UMaterialInstanceDynamic::Create(NebulaMaterial, this);
		Image.GasMaterial->SetScalarParameterValue(DashNebula::Fill, 1.0f);
		Image.GasMaterial->SetScalarParameterValue(DashNebula::CameraFade, Profile->bCameraFade ? 1.f : 0.f);
		Image.GasMaterial->SetScalarParameterValue(DashNebula::Shell, 1.0f);
		Image.GasMaterial->SetScalarParameterValue(DashNebula::Intensity, Profile->ImageIntensity);
		Image.BodyMaterial->SetScalarParameterValue(DashNebula::Intensity, Profile->ImageIntensity);
	}
}

FLinearColor UDashNebulaComponent::FindWeaponColor() const
{
	const UWeaponManagerComponent* Weapons = GetOwner() ? GetOwner()->FindComponentByClass<UWeaponManagerComponent>() : nullptr;
	FWeaponData Weapon;
	if (Weapons && Weapons->GetWeaponData(Weapons->GetEquippedWeaponRow(), Weapon))
	{
		// Alpha 0 = this slot has no color set.
		if (Weapon.MeleeSlot.FXColor.A > 0.f)
		{
			return Weapon.MeleeSlot.FXColor;
		}
		if (Weapon.RangedSlot.FXColor.A > 0.f)
		{
			return Weapon.RangedSlot.FXColor;
		}
	}
	return FallbackColor;
}

void UDashNebulaComponent::HandleSkillActivated(ESkillSlot Slot)
{
	if (Slot == ESkillSlot::Dash)
	{
		// Sent just before the skill moves the character, so the trail starts where a Blink leaves from.
		BeginDashFX();
		bFollowingDashSkill = true;
	}
}

void UDashNebulaComponent::BeginDashFX()
{
	if (!PrepareProfile())
	{
		return;
	}

	Color = Profile->bUseWeaponMainColor ? FindWeaponColor() : Profile->MainColor;
	DashTime = 0.0f;
	DissolveTime = 0.0f;
	bLeavingImages = true;
	bFirstImagePending = true;
	bFollowingDashSkill = false;
	NextImageLocation = SourceMesh->GetComponentLocation();

	if (SourceMesh->GetOverlayMaterial() != CastMaterial)
	{
		PreviousOverlay = SourceMesh->GetOverlayMaterial();
	}
	ApplyPalette(CastMaterial);
	CastMaterial->SetScalarParameterValue(DashNebula::Seed, FMath::FRandRange(0.0f, 8.0f));
	CastMaterial->SetScalarParameterValue(DashNebula::Fill, 0.0f);
	CastMaterial->SetScalarParameterValue(DashNebula::Dissolve, 0.0f);
	SourceMesh->SetOverlayMaterial(CastMaterial);
	CastPhase = ECastPhase::On;
}

void UDashNebulaComponent::EndDashFX()
{
	bLeavingImages = false;
}

void UDashNebulaComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!SourceMesh)
	{
		return;
	}

	UpdateImages(DeltaTime);

	if (bLeavingImages)
	{
		DashTime += DeltaTime;
		LeaveImagesAlongPath();

		// Checked after placing images: a Blink has already ended by now, but its path still needs the trail.
		const USkillBase* Dash = bFollowingDashSkill && Skills ? Skills->GetSkill(ESkillSlot::Dash) : nullptr;
		if ((bFollowingDashSkill && (!Dash || Dash != TrackedDash.Get() || !Dash->IsActive())) || DashTime >= MaxDashTime)
		{
			EndDashFX();
		}
	}

	UpdateCast(DeltaTime);
}

void UDashNebulaComponent::LeaveImagesAlongPath()
{
	// By distance, not time: the trail looks the same at any frame rate, for a dash, a charge or a teleport.
	const FVector Current = SourceMesh->GetComponentLocation();

	const FVector ToCurrent = Current - NextImageLocation;
	const float Distance = static_cast<float>(ToCurrent.Size());

	if (bFirstImagePending)
	{
		// Wait for real movement, so a Blink with no room doesn't leave an image on top of the player.
		if (Distance < 20.0f)
		{
			return;
		}
		bFirstImagePending = false;
		PlaceImage(NextImageLocation);
	}

	// A long teleport spreads its images over the whole path instead of running out partway.
	const int32 MaxThisFrame = FMath::Max(1, Images.Num() - 2);
	const float Spacing = FMath::Max(ImageSpacing, Distance / static_cast<float>(MaxThisFrame));
	const int32 Count = FMath::Min(FMath::FloorToInt(Distance / Spacing), MaxThisFrame);
	const FVector Step = ToCurrent.GetSafeNormal() * Spacing;

	for (int32 Index = 0; Index < Count; ++Index)
	{
		NextImageLocation += Step;
		PlaceImage(NextImageLocation);
	}
}

void UDashNebulaComponent::PlaceImage(const FVector& Location)
{
	if (Images.IsEmpty() || !SourceMesh->IsRegistered() || SourceMesh->GetBoneSpaceTransforms().Num() == 0)
	{
		return;
	}

	FNebulaAfterImage& Image = Images[NextImage];
	NextImage = (NextImage + 1) % Images.Num();
	if (!Image.Mesh || !Image.Mesh->IsRegistered())
	{
		return;
	}

	// A subclass can swap the character model, so keep the after image on the current one.
	if (Image.Mesh->GetSkinnedAsset() != SourceMesh->GetSkinnedAsset())
	{
		Image.Mesh->SetSkinnedAssetAndUpdate(SourceMesh->GetSkinnedAsset());
	}
	for (int32 Slot = 0; Slot < Image.Mesh->GetNumMaterials(); ++Slot)
	{
		Image.Mesh->SetMaterial(Slot, Image.BodyMaterial);
	}
	Image.Mesh->SetOverlayMaterial(Image.GasMaterial);

	FTransform Placement = SourceMesh->GetComponentTransform();
	Placement.SetLocation(Location);
	Image.Mesh->SetWorldTransform(Placement);
	Image.Mesh->SetVisibility(true);
	Image.Mesh->CopyPoseFromSkeletalComponent(SourceMesh);
	Image.Mesh->RefreshBoneTransforms();

	const float Seed = FMath::FRandRange(0.0f, 8.0f);
	for (UMaterialInstanceDynamic* Material : { Image.BodyMaterial.Get(), Image.GasMaterial.Get() })
	{
		ApplyPalette(Material);
		Material->SetScalarParameterValue(DashNebula::Seed, Seed);
		Material->SetScalarParameterValue(DashNebula::Dissolve, 0.0f);
	}

	Image.Age = 0.0f;
	Image.bActive = true;
}

void UDashNebulaComponent::UpdateImages(float DeltaTime)
{
	for (FNebulaAfterImage& Image : Images)
	{
		if (!Image.bActive || !Image.Mesh)
		{
			continue;
		}

		Image.Age += DeltaTime;
		const float Dissolve = FMath::Clamp((Image.Age - ImageHoldTime) / ImageDissolveTime, 0.0f, 1.0f);
		Image.BodyMaterial->SetScalarParameterValue(DashNebula::Dissolve, Dissolve);
		Image.GasMaterial->SetScalarParameterValue(DashNebula::Dissolve, Dissolve);

		if (Dissolve >= 1.0f)
		{
			Image.bActive = false;
			Image.Mesh->SetVisibility(false);
		}
	}
}

void UDashNebulaComponent::UpdateCast(float DeltaTime)
{
	if (CastPhase == ECastPhase::Off)
	{
		// A hit flash during the dash remembers our overlay and puts it back later. Clear it then.
		if (CastMaterial && SourceMesh->GetOverlayMaterial() == CastMaterial)
		{
			SourceMesh->SetOverlayMaterial(PreviousOverlay);
			PreviousOverlay = nullptr;
		}
		return;
	}

	if (CastPhase == ECastPhase::On)
	{
		// DashTime stops with the dash, so finish the climb even when the dash is very short.
		if (!bLeavingImages)
		{
			DashTime += DeltaTime;
		}
		CastMaterial->SetScalarParameterValue(DashNebula::Fill, FMath::Clamp(DashTime / CastFillTime, 0.0f, 1.0f));
		if (!bLeavingImages && DashTime >= CastFillTime)
		{
			CastPhase = ECastPhase::Dissolving;
			DissolveTime = 0.0f;
		}
		return;
	}

	DissolveTime += DeltaTime;
	const float Dissolve = FMath::Clamp(DissolveTime / CastDissolveTime, 0.0f, 1.0f);
	CastMaterial->SetScalarParameterValue(DashNebula::Dissolve, Dissolve);
	if (Dissolve >= 1.0f)
	{
		RemoveCastOverlay();
	}
}

void UDashNebulaComponent::RemoveCastOverlay()
{
	// Only put the old overlay back if ours is still there, so another effect's overlay is never wiped.
	if (CastPhase != ECastPhase::Off && SourceMesh && SourceMesh->GetOverlayMaterial() == CastMaterial)
	{
		SourceMesh->SetOverlayMaterial(PreviousOverlay);
		PreviousOverlay = nullptr;
	}
	CastPhase = ECastPhase::Off;
}
