// OutlineSubsystem.h
// Character outlines: one place that switches the outline effect on in every level, so no room needs its own setup.
//
// The effect only draws around meshes that were marked. Each object marks itself when it appears:
//   - enemies, elites and bosses: AEnemyCharacterBase (Enemy)
//   - weapons: AWeaponBase, flying blades: UHoverWeaponsComponent (Hero)
//   - chests and health shards: APathfinderChest, AHealthShard (Loot)
//   - the player: the Mesh in BP_PlayerCharacter has Render CustomDepth Pass on and Custom Depth Stencil Value 1
// Foliage and scenery are never marked (Level design decisions, Dec 30, 2026).
//
// Needs r.CustomDepth=3 (Project Settings → Rendering → Custom Depth-Stencil Pass: Enabled with Stencil).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/OutlineSettings.h"
#include "OutlineSubsystem.generated.h"

class APostProcessVolume;
class UMeshComponent;

UCLASS()
class PATHFINDEROTHEREARTH_API UOutlineSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Outlines every static and skeletal mesh this actor has right now. Meshes added later need Mark Mesh. */
	UFUNCTION(BlueprintCallable, Category = "Outlines")
	static void MarkActor(const AActor* Actor, EOutlineKind Kind);

	UFUNCTION(BlueprintCallable, Category = "Outlines")
	static void MarkMesh(UMeshComponent* Mesh, EOutlineKind Kind);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Covers the whole level. Spawned when play starts, never saved in a map. */
	UPROPERTY(Transient)
	TObjectPtr<APostProcessVolume> Volume;
};
