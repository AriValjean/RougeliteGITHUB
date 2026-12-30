// LookDirector.h
// Place one per level: it owns the sun, sky light, fog, sky dome and post-processing, and shows a Look Preset with them.
//   - In a run: the preset the current stage and room get (URoomFlowSubsystem::GetCurrentLook).
//   - Everywhere else (camp, test maps, the editor viewport): its own Look.
// A level with a Look Director needs no other sun, sky light, fog, sky or unbound post-process volume: two of each add up.
//
// It also sets the two values shared by the environment materials (MPC_Look): NightAmount and SunDirection.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LookDirector.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class ULookPreset;
class UPostProcessComponent;
class USkyLightComponent;
class UStaticMeshComponent;

UCLASS()
class PATHFINDEROTHEREARTH_API ALookDirector : public AActor
{
	GENERATED_BODY()

public:
	ALookDirector();

	/** Shows the right preset again in every Look Director of a level. Called when the run enters a room. */
	static void RefreshAll(UWorld* World);

	/** Picks the preset (the run's, or its own Look) and shows it. */
	UFUNCTION(BlueprintCallable, Category = "Look")
	void RefreshLook();

	/** Shows this preset now. */
	UFUNCTION(BlueprintCallable, Category = "Look")
	void ShowLook(ULookPreset* Preset);

	UFUNCTION(BlueprintPure, Category = "Look")
	ULookPreset* GetShownLook() const { return ShownLook; }

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostRegisterAllComponents() override;

protected:
	virtual void BeginPlay() override;

	/** Shown in the editor, and in play when no run is active. In a run, the stage's look replaces it. Switch it to preview day and night. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<ULookPreset> Look;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UExponentialHeightFogComponent> Fog;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SkyDome;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPostProcessComponent> PostProcess;

private:
	/** NightAmount and SunDirection for every material in this world. */
	void SetSharedMaterialValues(const ULookPreset& Preset) const;

	UPROPERTY(Transient)
	TObjectPtr<ULookPreset> ShownLook;
};
