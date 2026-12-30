// OutlineSubsystem.cpp

#include "Core/OutlineSubsystem.h"

#include "Components/SkinnedMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogOutline, Log, All);

bool UOutlineSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UOutlineSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	const UPathfinderOutlineSettings* Settings = UPathfinderOutlineSettings::Get();
	if (Settings->OutlineMaterial.IsNull())
	{
		return; // switched off
	}
	UMaterialInterface* Material = Settings->OutlineMaterial.LoadSynchronous();
	if (!Material)
	{
		UE_LOG(LogOutline, Warning, TEXT("Outline material %s could not be loaded: no outlines."), *Settings->OutlineMaterial.ToString());
		return;
	}

	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Volume = InWorld.SpawnActor<APostProcessVolume>(Params);
	if (Volume)
	{
		Volume->bUnbound = true;
		Volume->Settings.AddBlendable(Material, 1.f);
	}
}

void UOutlineSubsystem::MarkActor(const AActor* Actor, EOutlineKind Kind)
{
	if (!Actor)
	{
		return;
	}
	TInlineComponentArray<UMeshComponent*> Meshes(Actor);
	for (UMeshComponent* Mesh : Meshes)
	{
		// Other mesh components are things like health bars (Widget Component): never outlined.
		if (Mesh->IsA<UStaticMeshComponent>() || Mesh->IsA<USkinnedMeshComponent>())
		{
			MarkMesh(Mesh, Kind);
		}
	}
}

void UOutlineSubsystem::MarkMesh(UMeshComponent* Mesh, EOutlineKind Kind)
{
	if (Mesh)
	{
		Mesh->SetCustomDepthStencilValue(UPathfinderOutlineSettings::Get()->GetStencil(Kind));
		Mesh->SetRenderCustomDepth(true);
	}
}
