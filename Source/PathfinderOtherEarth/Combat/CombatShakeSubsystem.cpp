// CombatShakeSubsystem.cpp
// Drop into: Source/PathfinderOtherEarth/Combat/CombatShakeSubsystem.cpp

#include "Combat/CombatShakeSubsystem.h"

#include "Settings/PathfinderGameUserSettings.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

const FCombatShakeEntry& UCombatFeedbackSettings::GetEntry(ECombatShake Type) const
{
	switch (Type)
	{
	case ECombatShake::CriticalHit: return CriticalHit;
	case ECombatShake::Kill:        return Kill;
	case ECombatShake::Stagger:     return Stagger;
	case ECombatShake::PlayerHit:   return PlayerHit;
	default:                        return MeleeHit;
	}
}

void UCombatShakeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Load every shake now (level start) so playing one never loads anything mid-fight.
	const UCombatFeedbackSettings* Settings = GetDefault<UCombatFeedbackSettings>();
	const int32 Count = static_cast<int32>(ECombatShake::PlayerHit) + 1;
	LoadedShakes.SetNum(Count);
	for (int32 i = 0; i < Count; ++i)
	{
		const FCombatShakeEntry& Entry = Settings->GetEntry(static_cast<ECombatShake>(i));
		LoadedShakes[i] = Entry.Shake.IsNull() ? nullptr : Entry.Shake.LoadSynchronous();
	}
}

bool UCombatShakeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCombatShakeSubsystem::PlayCombatShake(const UObject* WorldContextObject, ECombatShake Type, AActor* ForActor, float ScaleMultiplier)
{
	if (!ForActor)
	{
		return;
	}
	if (UWorld* World = ForActor->GetWorld())
	{
		if (UCombatShakeSubsystem* Shakes = World->GetSubsystem<UCombatShakeSubsystem>())
		{
			Shakes->PlayShakeInternal(Type, ForActor, ScaleMultiplier);
		}
	}
}

void UCombatShakeSubsystem::PlayShakeInternal(ECombatShake Type, AActor* ForActor, float ScaleMultiplier)
{
	// Find the local player behind ForActor (a pawn or a controller).
	APlayerController* PC = Cast<APlayerController>(ForActor);
	if (!PC)
	{
		if (const APawn* Pawn = Cast<APawn>(ForActor))
		{
			PC = Cast<APlayerController>(Pawn->GetController());
		}
	}
	if (!PC || !PC->IsLocalController() || !PC->PlayerCameraManager)
	{
		return;
	}

	const int32 Index = static_cast<int32>(Type);
	TSubclassOf<UCameraShakeBase> ShakeClass = LoadedShakes.IsValidIndex(Index) ? LoadedShakes[Index] : nullptr;
	if (!ShakeClass)
	{
		return;
	}

	// The player's "Camera Shake" option (0 = off). Read live, so changing it in Options applies right away.
	float UserScale = 1.f;
	if (const UPathfinderGameUserSettings* UserSettings = UPathfinderGameUserSettings::GetPathfinderGameUserSettings())
	{
		UserScale = UserSettings->GetCameraShakeScale();
	}

	const UCombatFeedbackSettings* Settings = GetDefault<UCombatFeedbackSettings>();
	const float FinalScale = Settings->GetEntry(Type).Scale * Settings->GlobalShakeScale * UserScale * FMath::Max(0.f, ScaleMultiplier);
	if (FinalScale <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	PC->PlayerCameraManager->StartCameraShake(ShakeClass, FinalScale);
}
