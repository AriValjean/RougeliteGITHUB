// LookPreset.h
// One mood of a stage as an asset: sun, sky light, fog, sky and post-processing, for example DA_Look_Forest_Night.
// Every room with a BP_LookDirector shows a preset, so changing one here changes every room that uses it.
// Which preset a room gets in a run: Day Look, Night Look, Cave Look and Night From Room in DT_StagesCPP, or Look in DT_RoomsCPP.
// All settings are explained in the Claude Doc "Aesthetic guide".

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/Scene.h"
#include "LookPreset.generated.h"

class UMaterialInterface;
class UTextureCube;

UCLASS(BlueprintType)
class PATHFINDEROTHEREARTH_API ULookPreset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** 0 = the day colors of the environment materials, 1 = their night colors. Values in between mix them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Materials", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float NightAmount = 0.f;

	// ---------- Sun ----------

	/** Off = no sun or moon (caves). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sun")
	bool bHasSun = true;

	/** Height (Y) and direction (Z) of the light. The planets and clouds are lit from the same side by themselves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sun", meta = (EditCondition = "bHasSun"))
	FRotator SunRotation = FRotator(-42.f, -40.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sun", meta = (ClampMin = "0.0", EditCondition = "bHasSun"))
	float SunIntensity = 7.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sun", meta = (EditCondition = "bHasSun"))
	FColor SunColor = FColor(255, 226, 184);

	/** Higher = softer shadow edges. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sun", meta = (ClampMin = "0.0", ClampMax = "5.0", EditCondition = "bHasSun"))
	float SunSourceAngle = 1.2f;

	/** Strength of the sun's bounced light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sun", meta = (ClampMin = "0.0", ClampMax = "6.0", EditCondition = "bHasSun"))
	float SunBounce = 1.3f;

	// ---------- Sky ----------

	/** Material of the sky dome. Empty = no dome (caves). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sky")
	TObjectPtr<UMaterialInterface> SkyMaterial;

	/** Light from the sky. Higher = brighter shadows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sky", meta = (ClampMin = "0.0"))
	float SkyLightIntensity = 2.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sky")
	FColor SkyLightColor = FColor::White;

	/** Where the sky light gets its color without a sky, for caves. Empty = from the sky dome. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sky")
	TObjectPtr<UTextureCube> SkyLightCubemap;

	// ---------- Fog ----------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fog", meta = (ClampMin = "0.0"))
	float FogDensity = 0.012f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fog")
	FLinearColor FogColor = FLinearColor(0.45f, 0.5f, 0.85f);

	/** Higher = the haze stays lower. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fog", meta = (ClampMin = "0.001", ClampMax = "2.0"))
	float FogHeightFalloff = 0.12f;

	/** Clear space around the camera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fog", meta = (ClampMin = "0.0", Units = "cm"))
	float FogStartDistance = 1800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fog", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FogMaxOpacity = 0.75f;

	// ---------- Post-processing ----------

	/** The same settings as a Post Process Volume. Tick a setting to use it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Post Process")
	FPostProcessSettings PostProcess;

#if WITH_EDITOR
	/** Shows the change at once in every open level that uses this preset. */
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};
