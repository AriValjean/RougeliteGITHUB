// DifficultySubsystem.cpp

#include "Difficulty/DifficultySubsystem.h"
#include "Difficulty/DifficultySettings.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogDifficulty, Log, All);

UDifficultySubsystem* UDifficultySubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UDifficultySubsystem>() : nullptr;
}

float UDifficultySubsystem::GetDifficultyLevel() const
{
	const UPathfinderDifficultySettings* Settings = UPathfinderDifficultySettings::Get();
	const UGameInstance* GI = GetGameInstance();
	URoomFlowSubsystem* RoomFlow = GI ? GI->GetSubsystem<URoomFlowSubsystem>() : nullptr;
	if (!RoomFlow || !Settings)
	{
		return 1.f;
	}

	const int32 Stage = FMath::Max(1, RoomFlow->GetOverallStageNumber());
	const int32 RoomsThisStage = FMath::Max(0, RoomFlow->RoomsCompletedThisStage);

	return 1.f
		+ Settings->LevelsPerStage * (Stage - 1)
		+ Settings->LevelsPerRoom * RoomsThisStage;
}

float UDifficultySubsystem::ScaleFromLevel(float PerLevel) const
{
	return 1.f + FMath::Max(0.f, PerLevel) * (GetDifficultyLevel() - 1.f);
}

float UDifficultySubsystem::GetEnemyHealthMultiplier() const
{
	return ScaleFromLevel(UPathfinderDifficultySettings::Get()->HealthPerLevel);
}

float UDifficultySubsystem::GetEnemyDamageMultiplier() const
{
	return ScaleFromLevel(UPathfinderDifficultySettings::Get()->DamagePerLevel);
}

float UDifficultySubsystem::GetCreditMultiplier() const
{
	return ScaleFromLevel(UPathfinderDifficultySettings::Get()->CreditsPerLevel);
}

float UDifficultySubsystem::GetRewardMultiplier() const
{
	return ScaleFromLevel(UPathfinderDifficultySettings::Get()->RewardsPerLevel);
}

void UDifficultySubsystem::PrintDifficulty() const
{
	const FString Line = FString::Printf(TEXT("Difficulty Level %.2f | Health x%.2f | Damage x%.2f | Credits x%.2f | Rewards x%.2f"),
		GetDifficultyLevel(), GetEnemyHealthMultiplier(), GetEnemyDamageMultiplier(), GetCreditMultiplier(), GetRewardMultiplier());

	UE_LOG(LogDifficulty, Log, TEXT("%s"), *Line);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 6.f, FColor::Orange, Line);
	}
}

// Console: Difficulty.Print
static FAutoConsoleCommandWithWorld GDifficultyPrintCommand(
	TEXT("Difficulty.Print"),
	TEXT("Prints the current difficulty level and multipliers."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (const UDifficultySubsystem* Difficulty = UDifficultySubsystem::Get(World))
		{
			Difficulty->PrintDifficulty();
		}
	}));
