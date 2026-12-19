// RoomPlaytestSubsystem.cpp
// See RoomPlaytestSubsystem.h for what is recorded and the console commands.
//
// Drop into: Source/PathfinderOtherEarth/RoomFlow/RoomPlaytestSubsystem.cpp

#include "RoomFlow/RoomPlaytestSubsystem.h"
#include "RoomFlow/RoomDirector.h"
#include "Combat/HealthComponent.h"
#include "Items/PathfinderTypes.h"
#include "Items/WeaponManagerComponent.h"
#include "Skills/SkillComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogRoomPlaytest, Log, All);

static TAutoConsoleVariable<int32> CVarPlaytestEnabled(
	TEXT("Playtest.Enabled"),
	1,
	TEXT("Room playtest stats: 1 = record rooms to Saved/Playtest/RoomPlaytest.csv (default), 0 = off."),
	ECVF_Default);

static TAutoConsoleVariable<FString> CVarPlaytestLabel(
	TEXT("Playtest.Label"),
	TEXT(""),
	TEXT("Room playtest stats: a tag written into the following rows, e.g. Playtest.Label ramps_v2."),
	ECVF_Default);

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommandWithWorld GRoomPlaytestStatsCommand(
	TEXT("Playtest.Stats"),
	TEXT("Prints the current room's playtest stats (fight time, hits taken, lowest health...)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (const URoomPlaytestSubsystem* Playtest = URoomPlaytestSubsystem::Get(World))
		{
			Playtest->PrintCurrentStats();
		}
		else
		{
			UE_LOG(LogRoomPlaytest, Warning, TEXT("Playtest.Stats: only works while playing (PIE or Standalone)."));
		}
	}));
#endif

namespace RoomPlaytest
{
	/** Keeps a value from breaking the CSV columns. */
	static FString CsvSafe(const FString& In)
	{
		FString Out = In;
		Out.ReplaceInline(TEXT(","), TEXT(";"));
		Out.ReplaceInline(TEXT("\""), TEXT("'"));
		Out.ReplaceInline(TEXT("\n"), TEXT(" "));
		Out.ReplaceInline(TEXT("\r"), TEXT(" "));
		return Out;
	}

	static int32 ToPercent(float Fraction)
	{
		return FMath::RoundToInt(Fraction * 100.f);
	}
}

URoomPlaytestSubsystem* URoomPlaytestSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<URoomPlaytestSubsystem>() : nullptr;
}

bool URoomPlaytestSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
#if UE_BUILD_SHIPPING
	return false;
#else
	return Super::ShouldCreateSubsystem(Outer);
#endif
}

bool URoomPlaytestSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Only real play sessions, never the editor world or editor previews.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void URoomPlaytestSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	TryBindPlayer();
}

void URoomPlaytestSubsystem::Deinitialize()
{
	// Leaving the map (portal, death travel) or stopping PIE ends the room.
	if (bTracking && !bRowWritten)
	{
		FinishRoom(Stats.bCleared ? TEXT("Cleared") : TEXT("Quit"));
	}
	UnbindPlayer();
	Super::Deinitialize();
}

double URoomPlaytestSubsystem::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

double URoomPlaytestSubsystem::GetFightSeconds() const
{
	if (Stats.FightStartTime < 0.0)
	{
		return 0.0;
	}
	double FightEnd = Now();
	if (Stats.ClearTime >= 0.0)
	{
		FightEnd = Stats.ClearTime;
	}
	else if (Stats.EndTime >= 0.0)
	{
		FightEnd = Stats.EndTime;
	}
	return FMath::Max(0.0, FightEnd - Stats.FightStartTime);
}

// ---------- Room events (called by ARoomDirector) ----------

void URoomPlaytestSubsystem::BeginRoom(ARoomDirector* Director)
{
	if (CVarPlaytestEnabled.GetValueOnGameThread() == 0)
	{
		return;
	}

	// A streamed room starting while another is still tracked: finish the old one first.
	if (bTracking && !bRowWritten)
	{
		FinishRoom(Stats.bCleared ? TEXT("Cleared") : TEXT("Left"));
	}

	Stats = FRoomPlaytestStats();
	const UWorld* World = GetWorld();
	Stats.MapName = World ? UWorld::RemovePIEPrefix(World->GetMapName()) : FString(TEXT("Unknown"));
	Stats.Label = CVarPlaytestLabel.GetValueOnGameThread();
	Stats.RoomStartTime = Now();

	bTracking = true;
	bRowWritten = false;

	TryBindPlayer();
}

void URoomPlaytestSubsystem::NotifyEnemyRegistered(ARoomDirector* Director)
{
	if (!bTracking)
	{
		BeginRoom(Director);
	}
	if (!bTracking || bRowWritten)
	{
		return;
	}

	if (!Stats.bHadEnemies)
	{
		// First enemy = the fight starts (today on load; later when the arena trigger fires).
		Stats.bHadEnemies = true;
		Stats.FightStartTime = Now();

		TryBindPlayer();
		if (PlayerHealth.IsValid())
		{
			Stats.StartHealthPercent = PlayerHealth->GetHealthPercent();
			Stats.LowestHealthPercent = Stats.StartHealthPercent;
		}
	}

	if (Director)
	{
		Stats.PeakAlive = FMath::Max(Stats.PeakAlive, Director->GetAliveEnemyCount());
	}
}

void URoomPlaytestSubsystem::NotifyEnemyKilled()
{
	if (bTracking && !bRowWritten)
	{
		++Stats.EnemiesKilled;
	}
}

void URoomPlaytestSubsystem::NotifyRoomCleared()
{
	if (!bTracking || bRowWritten || !Stats.bHadEnemies || Stats.bCleared)
	{
		return;
	}
	Stats.bCleared = true;
	Stats.ClearTime = Now();
	CacheClassNames();
	LogSummary(TEXT("Room cleared"));
}

// ---------- Player events ----------

void URoomPlaytestSubsystem::TryBindPlayer()
{
	if (PlayerHealth.IsValid())
	{
		return;
	}

	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	UHealthComponent* Health = UHealthComponent::FindHealthComponent(Pawn);
	if (!Health)
	{
		return; // Pawn not spawned yet; tried again when the first enemy registers.
	}

	Health->OnDamaged.AddUniqueDynamic(this, &URoomPlaytestSubsystem::HandlePlayerDamaged);
	Health->OnDamageBlocked.AddUniqueDynamic(this, &URoomPlaytestSubsystem::HandlePlayerDamageBlocked);
	Health->OnDeath.AddUniqueDynamic(this, &URoomPlaytestSubsystem::HandlePlayerDeath);
	Health->OnDeathDefied.AddUniqueDynamic(this, &URoomPlaytestSubsystem::HandlePlayerDeathDefied);
	PlayerHealth = Health;

	CacheClassNames();
}

void URoomPlaytestSubsystem::UnbindPlayer()
{
	if (UHealthComponent* Health = PlayerHealth.Get())
	{
		Health->OnDamaged.RemoveDynamic(this, &URoomPlaytestSubsystem::HandlePlayerDamaged);
		Health->OnDamageBlocked.RemoveDynamic(this, &URoomPlaytestSubsystem::HandlePlayerDamageBlocked);
		Health->OnDeath.RemoveDynamic(this, &URoomPlaytestSubsystem::HandlePlayerDeath);
		Health->OnDeathDefied.RemoveDynamic(this, &URoomPlaytestSubsystem::HandlePlayerDeathDefied);
	}
	PlayerHealth.Reset();
}

void URoomPlaytestSubsystem::CacheClassNames()
{
	const APawn* Pawn = PlayerHealth.IsValid() ? Cast<APawn>(PlayerHealth->GetOwner()) : nullptr;
	if (!Pawn)
	{
		return;
	}

	if (const UWeaponManagerComponent* Weapons = Pawn->FindComponentByClass<UWeaponManagerComponent>())
	{
		Stats.ClassName = StaticEnum<ECharacterClass>()->GetDisplayNameTextByValue(static_cast<int64>(Weapons->GetCurrentClass())).ToString();
	}

	if (const USkillComponent* Skills = Pawn->FindComponentByClass<USkillComponent>())
	{
		const FString SubclassName = StaticEnum<ESubclass>()->GetDisplayNameTextByValue(static_cast<int64>(Skills->GetCurrentSubclass())).ToString();
		Stats.SubclassName = SubclassName.Equals(TEXT("None"), ESearchCase::IgnoreCase) ? FString(TEXT("-")) : SubclassName;
	}
}

void URoomPlaytestSubsystem::HandlePlayerDamaged(const FDamageInfo& DamageInfo, float FinalDamage)
{
	if (!bTracking || bRowWritten)
	{
		return;
	}
	++Stats.HitsTaken;
	Stats.DamageTaken += FinalDamage;
	if (PlayerHealth.IsValid())
	{
		Stats.LowestHealthPercent = FMath::Min(Stats.LowestHealthPercent, PlayerHealth->GetHealthPercent());
	}
}

void URoomPlaytestSubsystem::HandlePlayerDamageBlocked(const FDamageInfo& DamageInfo, float BlockedDamage)
{
	if (bTracking && !bRowWritten)
	{
		++Stats.HitsAvoided;
	}
}

void URoomPlaytestSubsystem::HandlePlayerDeath(AActor* Killer)
{
	if (!bTracking || bRowWritten)
	{
		return;
	}
	Stats.bPlayerDied = true;
	Stats.LowestHealthPercent = 0.f;
	CacheClassNames();
	LogSummary(TEXT("Player died"));
	FinishRoom(TEXT("Died"));
}

void URoomPlaytestSubsystem::HandlePlayerDeathDefied(int32 ChargesRemaining)
{
	if (bTracking && !bRowWritten)
	{
		++Stats.DeathDefiances;
	}
}

// ---------- Output ----------

void URoomPlaytestSubsystem::FinishRoom(const TCHAR* Result)
{
	if (!bTracking || bRowWritten)
	{
		return;
	}
	bRowWritten = true;
	Stats.EndTime = Now();

	// Start, Shop and NPC rooms have nothing to measure.
	if (Stats.bHadEnemies)
	{
		WriteCsvRow(Result);
	}
}

void URoomPlaytestSubsystem::WriteCsvRow(const TCHAR* Result) const
{
	using namespace RoomPlaytest;

	const FString Folder = FPaths::ProjectSavedDir() / TEXT("Playtest");
	IFileManager::Get().MakeDirectory(*Folder, true);
	const FString FilePath = Folder / TEXT("RoomPlaytest.csv");

	FString Out;
	if (!IFileManager::Get().FileExists(*FilePath))
	{
		Out += TEXT("Date,Map,Class,Subclass,Label,Result,FightSeconds,RoomSeconds,EnemiesKilled,PeakAlive,HitsTaken,HitsAvoided,DamageTaken,StartHealthPercent,LowestHealthPercent,DeathDefiances");
		Out += LINE_TERMINATOR;
	}

	const double RoomSeconds = Stats.RoomStartTime >= 0.0 ? FMath::Max(0.0, Stats.EndTime - Stats.RoomStartTime) : 0.0;

	Out += FString::Printf(TEXT("%s,%s,%s,%s,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d"),
		*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M")),
		*CsvSafe(Stats.MapName),
		*CsvSafe(Stats.ClassName),
		*CsvSafe(Stats.SubclassName),
		*CsvSafe(Stats.Label),
		Result,
		FMath::RoundToInt(GetFightSeconds()),
		FMath::RoundToInt(RoomSeconds),
		Stats.EnemiesKilled,
		Stats.PeakAlive,
		Stats.HitsTaken,
		Stats.HitsAvoided,
		FMath::RoundToInt(Stats.DamageTaken),
		ToPercent(Stats.StartHealthPercent),
		ToPercent(Stats.LowestHealthPercent),
		Stats.DeathDefiances);
	Out += LINE_TERMINATOR;

	if (FFileHelper::SaveStringToFile(Out, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append))
	{
		UE_LOG(LogRoomPlaytest, Log, TEXT("Room stats saved (%s) to %s"), Result, *FPaths::ConvertRelativePathToFull(FilePath));
	}
	else
	{
		UE_LOG(LogRoomPlaytest, Warning, TEXT("Could not write %s (is it open in Excel? Close it and play the room again)."), *FilePath);
	}
}

void URoomPlaytestSubsystem::LogSummary(const TCHAR* Heading) const
{
	using namespace RoomPlaytest;

	UE_LOG(LogRoomPlaytest, Log,
		TEXT("%s | %s | %s%s%s | fight %d s | %d killed, peak %d alive | %d hits taken (%d damage), %d avoided | health %d%% -> lowest %d%% | label '%s'"),
		Heading,
		*Stats.MapName,
		*Stats.ClassName,
		Stats.SubclassName.IsEmpty() || Stats.SubclassName == TEXT("-") ? TEXT("") : TEXT(" / "),
		Stats.SubclassName.IsEmpty() || Stats.SubclassName == TEXT("-") ? TEXT("") : *Stats.SubclassName,
		FMath::RoundToInt(GetFightSeconds()),
		Stats.EnemiesKilled,
		Stats.PeakAlive,
		Stats.HitsTaken,
		FMath::RoundToInt(Stats.DamageTaken),
		Stats.HitsAvoided,
		ToPercent(Stats.StartHealthPercent),
		ToPercent(Stats.LowestHealthPercent),
		*Stats.Label);
}

void URoomPlaytestSubsystem::PrintCurrentStats() const
{
	if (!bTracking)
	{
		UE_LOG(LogRoomPlaytest, Log, TEXT("Playtest.Stats: no room is being tracked (Playtest.Enabled is %d)."), CVarPlaytestEnabled.GetValueOnGameThread());
		return;
	}
	if (!Stats.bHadEnemies)
	{
		UE_LOG(LogRoomPlaytest, Log, TEXT("Playtest.Stats: %s has no enemies yet, so there is nothing to measure."), *Stats.MapName);
		return;
	}
	LogSummary(Stats.bCleared ? TEXT("Cleared") : TEXT("In progress"));
}
