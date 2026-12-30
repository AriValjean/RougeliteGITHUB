// LookDirector.cpp

#include "Look/LookDirector.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Look/LookPreset.h"
#include "Look/LookSettings.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogLook, Log, All);

namespace
{
	/** Parameter names in MPC_Look. */
	const FName NightAmountName(TEXT("NightAmount"));
	const FName SunDirectionName(TEXT("SunDirection"));

	/** The engine sphere is 1 m wide, so this dome is 6 km wide. */
	constexpr float DomeScale = 6000.f;
}

ALookDirector::ALookDirector()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(Root);
	Sun->SetMobility(EComponentMobility::Movable);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(Root);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	SkyDome = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SkyDome"));
	SkyDome->SetupAttachment(Root);
	SkyDome->SetStaticMesh(Sphere.Object);
	SkyDome->SetRelativeScale3D(FVector(DomeScale));
	SkyDome->SetCollisionProfileName(TEXT("NoCollision")); // the player is inside this sphere: with collision they get pushed out
	SkyDome->SetGenerateOverlapEvents(false);
	SkyDome->SetCanEverAffectNavigation(false);
	SkyDome->SetCastShadow(false);
	SkyDome->bAffectDynamicIndirectLighting = false;
	SkyDome->bAffectDistanceFieldLighting = false;
	SkyDome->bVisibleInRayTracing = false;

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	PostProcess->SetupAttachment(Root);
	PostProcess->bUnbound = true;
}

void ALookDirector::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ShowLook(Look);
}

void ALookDirector::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();

	// The lights are saved with the level, but the shared material values are not: set them again when a level is opened in the editor.
	const UWorld* World = GetWorld();
	if (Look && World && !World->IsGameWorld() && !IsTemplate())
	{
		ShownLook = Look;
		SetSharedMaterialValues(*Look);
	}
}

void ALookDirector::BeginPlay()
{
	Super::BeginPlay();
	RefreshLook();
}

void ALookDirector::RefreshAll(UWorld* World)
{
	if (World)
	{
		for (TActorIterator<ALookDirector> It(World); It; ++It)
		{
			It->RefreshLook();
		}
	}
}

void ALookDirector::RefreshLook()
{
	const UGameInstance* GI = GetGameInstance();
	const URoomFlowSubsystem* RoomFlow = GI ? GI->GetSubsystem<URoomFlowSubsystem>() : nullptr;
	ULookPreset* RunLook = RoomFlow ? RoomFlow->GetCurrentLook() : nullptr;
	ShowLook(RunLook ? RunLook : Look.Get());
}

void ALookDirector::ShowLook(ULookPreset* Preset)
{
	ShownLook = Preset;
	if (!Preset)
	{
		UE_LOG(LogLook, Verbose, TEXT("%s has no Look Preset to show."), *GetName());
		return;
	}

	Sun->SetVisibility(Preset->bHasSun);
	Sun->SetRelativeRotation(Preset->SunRotation);
	Sun->SetIntensity(Preset->SunIntensity);
	Sun->SetLightColor(FLinearColor(Preset->SunColor));
	Sun->SetLightSourceAngle(Preset->SunSourceAngle);
	Sun->SetIndirectLightingIntensity(Preset->SunBounce);

	SkyDome->SetVisibility(Preset->SkyMaterial != nullptr);
	SkyDome->SetMaterial(0, Preset->SkyMaterial);

	const bool bUseCubemap = Preset->SkyLightCubemap != nullptr;
	SkyLight->SourceType = bUseCubemap ? SLS_SpecifiedCubemap : SLS_CapturedScene;
	SkyLight->SetCubemap(Preset->SkyLightCubemap);
	SkyLight->SetRealTimeCapture(!bUseCubemap);
	SkyLight->SetIntensity(Preset->SkyLightIntensity);
	SkyLight->SetLightColor(FLinearColor(Preset->SkyLightColor));

	Fog->SetFogDensity(Preset->FogDensity);
	Fog->SetFogInscatteringColor(Preset->FogColor);
	Fog->SetFogHeightFalloff(Preset->FogHeightFalloff);
	Fog->SetStartDistance(Preset->FogStartDistance);
	Fog->SetFogMaxOpacity(Preset->FogMaxOpacity);

	PostProcess->Settings = Preset->PostProcess;

	SetSharedMaterialValues(*Preset);
}

void ALookDirector::SetSharedMaterialValues(const ULookPreset& Preset) const
{
	UWorld* World = GetWorld();
	UMaterialParameterCollection* Collection = UPathfinderLookSettings::Get()->MaterialValues.LoadSynchronous();
	UMaterialParameterCollectionInstance* Values = World && Collection ? World->GetParameterCollectionInstance(Collection) : nullptr;
	if (!Values)
	{
		return;
	}
	Values->SetScalarParameterValue(NightAmountName, Preset.NightAmount);
	const FVector TowardSun = -Preset.SunRotation.Vector();
	Values->SetVectorParameterValue(SunDirectionName, FLinearColor(TowardSun.X, TowardSun.Y, TowardSun.Z, 0.f));
}
