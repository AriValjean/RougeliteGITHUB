#include "Settings/PathfinderGameUserSettings.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "UI/PathfinderUISettings.h"

UPathfinderGameUserSettings::UPathfinderGameUserSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Only our own fields; the engine base sets its defaults in its own SetToDefaults.
	MasterVolume = 1.0f;
	MusicVolume = 0.8f;
	SfxVolume = 1.0f;
	MouseSensitivity = 1.0f;
	bInvertLookY = false;
	CameraShakeScale = 1.0f;
}

UPathfinderGameUserSettings* UPathfinderGameUserSettings::GetPathfinderGameUserSettings()
{
	return Cast<UPathfinderGameUserSettings>(UGameUserSettings::GetGameUserSettings());
}

void UPathfinderGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();

	MasterVolume = 1.0f;
	MusicVolume = 0.8f;
	SfxVolume = 1.0f;
	MouseSensitivity = 1.0f;
	bInvertLookY = false;
	CameraShakeScale = 1.0f;
}

void UPathfinderGameUserSettings::ApplyNonResolutionSettings()
{
	Super::ApplyNonResolutionSettings();
	ApplyAudioSettings();
}

void UPathfinderGameUserSettings::SetMasterVolume(float NewVolume) { MasterVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f); }
void UPathfinderGameUserSettings::SetMusicVolume(float NewVolume)  { MusicVolume  = FMath::Clamp(NewVolume, 0.0f, 1.0f); }
void UPathfinderGameUserSettings::SetSfxVolume(float NewVolume)    { SfxVolume    = FMath::Clamp(NewVolume, 0.0f, 1.0f); }

void UPathfinderGameUserSettings::SetMouseSensitivity(float NewSensitivity)
{
	MouseSensitivity = FMath::Clamp(NewSensitivity, MinMouseSensitivity, MaxMouseSensitivity);
}

void UPathfinderGameUserSettings::SetCameraShakeScale(float NewScale)
{
	CameraShakeScale = FMath::Clamp(NewScale, 0.0f, 1.0f);
}

void UPathfinderGameUserSettings::ApplyAudioSettings()
{
	// Settings objects have no world; use the game viewport's world.
	UWorld* World = (GEngine && GEngine->GameViewport) ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	const UPathfinderUISettings* UISettings = UPathfinderUISettings::Get();
	USoundMix* Mix = UISettings->SettingsSoundMix.LoadSynchronous();
	if (!Mix)
	{
		return; // Audio assets not set up yet.
	}

	auto ApplyClass = [World, Mix](const TSoftObjectPtr<USoundClass>& ClassRef, float Volume)
	{
		if (USoundClass* SoundClass = ClassRef.LoadSynchronous())
		{
			UGameplayStatics::SetSoundMixClassOverride(World, Mix, SoundClass, Volume, 1.0f, 0.0f, true);
		}
	};

	ApplyClass(UISettings->MasterSoundClass, MasterVolume);
	ApplyClass(UISettings->MusicSoundClass, MusicVolume);
	ApplyClass(UISettings->SfxSoundClass, SfxVolume);

	UGameplayStatics::PushSoundMixModifier(World, Mix);
}
