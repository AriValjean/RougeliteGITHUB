// Saved player options (GameUserSettings.ini). Display & graphics come from the engine base class;
// this adds audio volumes and mouse & camera options.
// Set it in Project Settings → Engine → General Settings → Default Classes → Game User Settings Class.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "PathfinderGameUserSettings.generated.h"

UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class PATHFINDEROTHEREARTH_API UPathfinderGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	UPathfinderGameUserSettings(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|Settings", meta = (DisplayName = "Get Pathfinder Game User Settings"))
	static UPathfinderGameUserSettings* GetPathfinderGameUserSettings();

	virtual void SetToDefaults() override;
	virtual void ApplyNonResolutionSettings() override;

	// ---- Audio (0 to 1) ----
	UFUNCTION(BlueprintPure, Category = "Pathfinder|Settings|Audio")
	float GetMasterVolume() const { return MasterVolume; }
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Settings|Audio")
	void SetMasterVolume(float NewVolume);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|Settings|Audio")
	float GetMusicVolume() const { return MusicVolume; }
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Settings|Audio")
	void SetMusicVolume(float NewVolume);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|Settings|Audio")
	float GetSfxVolume() const { return SfxVolume; }
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Settings|Audio")
	void SetSfxVolume(float NewVolume);

	/** Pushes the three volumes to the Sound Mix set in Project Settings → Pathfinder UI. Sliders call this for live preview. */
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Settings|Audio")
	void ApplyAudioSettings();

	// ---- Mouse & camera ----
	UFUNCTION(BlueprintPure, Category = "Pathfinder|Settings|Controls")
	float GetMouseSensitivity() const { return MouseSensitivity; }
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Settings|Controls")
	void SetMouseSensitivity(float NewSensitivity);

	UFUNCTION(BlueprintPure, Category = "Pathfinder|Settings|Controls")
	bool GetInvertLookY() const { return bInvertLookY; }
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Settings|Controls")
	void SetInvertLookY(bool bNewInvert) { bInvertLookY = bNewInvert; }

	/** 0 = no camera shake, 1 = full. Multiply camera shake scale by this. */
	UFUNCTION(BlueprintPure, Category = "Pathfinder|Settings|Controls")
	float GetCameraShakeScale() const { return CameraShakeScale; }
	UFUNCTION(BlueprintCallable, Category = "Pathfinder|Settings|Controls")
	void SetCameraShakeScale(float NewScale);

	static constexpr float MinMouseSensitivity = 0.1f;
	static constexpr float MaxMouseSensitivity = 5.0f;

protected:
	UPROPERTY(Config) float MasterVolume;
	UPROPERTY(Config) float MusicVolume;
	UPROPERTY(Config) float SfxVolume;
	UPROPERTY(Config) float MouseSensitivity;
	UPROPERTY(Config) bool  bInvertLookY;
	UPROPERTY(Config) float CameraShakeScale;
};
