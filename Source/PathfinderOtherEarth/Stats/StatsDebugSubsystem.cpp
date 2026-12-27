// StatsDebugSubsystem.cpp
// Location: Source/PathfinderOtherEarth/Stats/StatsDebugSubsystem.cpp

#include "Stats/StatsDebugSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Stats/StatsManagerComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogStatsDebug, Log, All);

namespace PathfinderStatsDebug
{
	/** Owner name of the test bonuses on the Stats Manager. */
	static const FName Source(TEXT("DebugStats"));

	/** Prints to the Output Log and to the top left of the screen. */
	static void Report(const FString& Message, bool bSuccess, float Seconds = 5.f)
	{
		if (bSuccess)
		{
			UE_LOG(LogStatsDebug, Log, TEXT("%s"), *Message);
		}
		else
		{
			UE_LOG(LogStatsDebug, Warning, TEXT("%s"), *Message);
		}

		if (GEngine)
		{
			// Newer lines go below older ones, so Stats.Show reads top to bottom.
			GEngine->AddOnScreenDebugMessage(INDEX_NONE, Seconds, bSuccess ? FColor::Green : FColor::Orange, Message, false);
		}
	}
}

// ----------------------------------------------------------------------------
// Subsystem
// ----------------------------------------------------------------------------

bool UStatsDebugSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
#if UE_BUILD_SHIPPING
	return false;
#else
	return Super::ShouldCreateSubsystem(Outer);
#endif
}

void UStatsDebugSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UGameInstance* GI = GetGameInstance())
	{
		GI->GetOnPawnControllerChanged().AddUniqueDynamic(this, &UStatsDebugSubsystem::HandlePawnControllerChanged);
	}
}

void UStatsDebugSubsystem::Deinitialize()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		GI->GetOnPawnControllerChanged().RemoveDynamic(this, &UStatsDebugSubsystem::HandlePawnControllerChanged);
	}
	if (UStatsManagerComponent* Stats = PlayerStats.Get())
	{
		Stats->OnStatsChanged.RemoveDynamic(this, &UStatsDebugSubsystem::HandleStatsChanged);
	}

	Super::Deinitialize();
}

float UStatsDebugSubsystem::AddBonus(UStatsManagerComponent& Stats, ECharacterStatType Stat, EModifierMode Mode, float Amount, float LowestTotal)
{
	Follow(Stats);

	FTestBonus& Bonus = Bonuses.FindOrAdd(Stat);
	Bonus.Mode = Mode;
	Bonus.Amount = FMath::Max(LowestTotal, Bonus.Amount + Amount);

	const float NewAmount = Bonus.Amount;
	Stats.SetSourceModifier(PathfinderStatsDebug::Source, Stat, Mode, NewAmount);
	return NewAmount;
}

bool UStatsDebugSubsystem::ClearBonus(UStatsManagerComponent& Stats, ECharacterStatType Stat)
{
	FTestBonus Removed;
	if (!Bonuses.RemoveAndCopyValue(Stat, Removed))
	{
		return false;
	}

	if (Bonuses.IsEmpty())
	{
		Stats.RemoveSourceModifiers(PathfinderStatsDebug::Source);
	}
	else
	{
		// Set to 0 instead of removing the whole source, so the other test bonuses (e.g. Max Health) don't flicker off and on.
		Stats.SetSourceModifier(PathfinderStatsDebug::Source, Stat, Removed.Mode, 0.f);
	}
	return true;
}

void UStatsDebugSubsystem::ClearAll(UStatsManagerComponent& Stats)
{
	// Forget them first, or HandleStatsChanged would put them straight back.
	Bonuses.Empty();
	Stats.RemoveSourceModifiers(PathfinderStatsDebug::Source);
}

float UStatsDebugSubsystem::GetBonus(ECharacterStatType Stat) const
{
	const FTestBonus* Bonus = Bonuses.Find(Stat);
	return Bonus ? Bonus->Amount : 0.f;
}

void UStatsDebugSubsystem::Follow(UStatsManagerComponent& Stats)
{
	if (UStatsManagerComponent* Old = PlayerStats.Get(); Old && Old != &Stats)
	{
		Old->OnStatsChanged.RemoveDynamic(this, &UStatsDebugSubsystem::HandleStatsChanged);
	}
	PlayerStats = &Stats;
	Stats.OnStatsChanged.AddUniqueDynamic(this, &UStatsDebugSubsystem::HandleStatsChanged);
}

void UStatsDebugSubsystem::ApplyAll(UStatsManagerComponent& Stats) const
{
	for (const TPair<ECharacterStatType, FTestBonus>& Pair : Bonuses)
	{
		Stats.SetSourceModifier(PathfinderStatsDebug::Source, Pair.Key, Pair.Value.Mode, Pair.Value.Amount);
	}
}

void UStatsDebugSubsystem::HandlePawnControllerChanged(APawn* Pawn, AController* Controller)
{
	// Enemies are possessed too: only the player's character counts.
	if (Bonuses.IsEmpty() || !Pawn || !Controller || !Controller->IsPlayerController())
	{
		return;
	}

	if (UStatsManagerComponent* Stats = Pawn->FindComponentByClass<UStatsManagerComponent>())
	{
		Follow(*Stats);
		ApplyAll(*Stats);
		PathfinderStatsDebug::Report(TEXT("Stats: test bonuses are still on (Stats.Show / Stats.Clear)."), true);
	}
}

void UStatsDebugSubsystem::HandleStatsChanged()
{
	// Applying broadcasts this event again, but by then the source exists, so it can't loop.
	UStatsManagerComponent* Stats = PlayerStats.Get();
	if (Stats && !Bonuses.IsEmpty() && !Stats->HasSourceModifiers(PathfinderStatsDebug::Source))
	{
		ApplyAll(*Stats);
	}
}

// ----------------------------------------------------------------------------
// Console commands
// ----------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

namespace PathfinderStatsDebug
{
	/** How one stat is typed, added and printed. */
	struct FStatInfo
	{
		ECharacterStatType Stat;
		/** The name shown in messages. */
		const TCHAR* Name;
		/** Same mode real accessories use for this stat. */
		EModifierMode Mode;
		/** Typed number x this = the modifier (0.01 turns 50 into 0.5). */
		float InputScale;
		/** Lowest test bonus, so a big negative number can't stop attacks or movement, or leave no health. */
		float LowestTotal;
		/** Stat total x this = the printed number. */
		float ShowScale;
		/** Printed after the number. */
		const TCHAR* Unit;
		/** Accepted names: lower case, no spaces. */
		TArray<FString> Aliases;
	};

	static const TArray<FStatInfo>& GetStatInfos()
	{
		static const TArray<FStatInfo> Infos = {
			{ ECharacterStatType::AttackDamage,      TEXT("damage"),      EModifierMode::Percent, 0.01f, -0.9f,   100.f, TEXT("%"), { TEXT("damage"), TEXT("attackdamage"), TEXT("dmg") } },
			{ ECharacterStatType::AttackSpeed,       TEXT("attackspeed"), EModifierMode::Percent, 0.01f, -0.9f,   100.f, TEXT("%"), { TEXT("attackspeed"), TEXT("atkspeed"), TEXT("as") } },
			{ ECharacterStatType::MovementSpeed,     TEXT("movespeed"),   EModifierMode::Percent, 0.01f, -0.9f,   1.f,   TEXT(""),  { TEXT("movespeed"), TEXT("movementspeed"), TEXT("movement"), TEXT("speed"), TEXT("ms") } },
			{ ECharacterStatType::CriticalRate,      TEXT("crit"),        EModifierMode::Flat,    0.01f, -1.f,    100.f, TEXT("%"), { TEXT("crit"), TEXT("critrate"), TEXT("critchance"), TEXT("criticalrate") } },
			{ ECharacterStatType::CriticalDamage,    TEXT("critdamage"),  EModifierMode::Flat,    0.01f, -1.f,    100.f, TEXT("%"), { TEXT("critdamage"), TEXT("criticaldamage"), TEXT("critdmg") } },
			{ ECharacterStatType::CooldownReduction, TEXT("cooldown"),    EModifierMode::Flat,    0.01f, -1.f,    100.f, TEXT("%"), { TEXT("cooldown"), TEXT("cooldownreduction"), TEXT("cdr") } },
			{ ECharacterStatType::MaxHealth,         TEXT("health"),      EModifierMode::Flat,    1.f,   -100.f,  1.f,   TEXT(""),  { TEXT("health"), TEXT("maxhealth"), TEXT("hp") } },
			{ ECharacterStatType::Defense,           TEXT("defense"),     EModifierMode::Flat,    1.f,   -1000.f, 1.f,   TEXT(""),  { TEXT("defense"), TEXT("defence"), TEXT("def") } },
		};
		return Infos;
	}

	/** Finds the stat for what was typed ("Attack Speed", "attack_speed" and "attackspeed" are the same). Reports the valid names if none fits. */
	static const FStatInfo* FindStat(const FString& Typed)
	{
		FString Wanted;
		for (const TCHAR Char : Typed)
		{
			if (FChar::IsAlnum(Char))
			{
				Wanted.AppendChar(FChar::ToLower(Char));
			}
		}

		TArray<FString> Names;
		for (const FStatInfo& Info : GetStatInfos())
		{
			if (Info.Aliases.Contains(Wanted))
			{
				return &Info;
			}
			Names.Add(Info.Name);
		}

		Report(FString::Printf(TEXT("Stats: no stat called '%s'. Use: %s"), *Typed, *FString::Join(Names, TEXT(", "))), false);
		return nullptr;
	}

	/** The player's stats and the subsystem, or false (and a message) when not playing. */
	static bool FindPlayer(const UWorld* World, UStatsManagerComponent*& OutStats, UStatsDebugSubsystem*& OutDebug)
	{
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		OutDebug = GI ? GI->GetSubsystem<UStatsDebugSubsystem>() : nullptr;
		OutStats = Pawn ? Pawn->FindComponentByClass<UStatsManagerComponent>() : nullptr;
		if (!OutStats || !OutDebug)
		{
			Report(TEXT("Stats: no player with a Stats Manager found. Press Play first."), false);
			return false;
		}
		return true;
	}

	/** "attackspeed: 150%  (test bonus +50%)" */
	static FString Describe(const UStatsManagerComponent& Stats, const UStatsDebugSubsystem& Debug, const FStatInfo& Info)
	{
		FString Line = FString::Printf(TEXT("%s: %d%s"), Info.Name, FMath::RoundToInt32(Stats.GetTotal(Info.Stat) * Info.ShowScale), Info.Unit);

		const float Bonus = Debug.GetBonus(Info.Stat);
		if (!FMath::IsNearlyZero(Bonus))
		{
			// Typed numbers that are fractions inside (Input Scale 0.01) are all percents.
			Line += FString::Printf(TEXT("  (test bonus %+d%s)"), FMath::RoundToInt32(Bonus / Info.InputScale), Info.InputScale < 1.f ? TEXT("%") : TEXT(""));
		}
		return Line;
	}

	static void Add(const TArray<FString>& Args, UWorld* World)
	{
		UStatsManagerComponent* Stats = nullptr;
		UStatsDebugSubsystem* Debug = nullptr;
		if (!FindPlayer(World, Stats, Debug))
		{
			return;
		}

		// The last word is the number ("50" or "50%"); everything before it is the stat.
		TArray<FString> NameParts = Args;
		FString Number = NameParts.Num() > 1 ? NameParts.Pop() : FString();
		Number.RemoveFromEnd(TEXT("%"));
		if (!Number.IsNumeric())
		{
			Report(TEXT("Usage: Stats.Add <Stat> <Amount>, e.g. Stats.Add attackspeed 50"), false);
			return;
		}

		const FStatInfo* Info = FindStat(FString::Join(NameParts, TEXT(" ")));
		if (!Info)
		{
			return;
		}

		Debug->AddBonus(*Stats, Info->Stat, Info->Mode, FCString::Atof(*Number) * Info->InputScale, Info->LowestTotal);
		Report(Describe(*Stats, *Debug, *Info), true);
	}

	static void Show(UWorld* World)
	{
		UStatsManagerComponent* Stats = nullptr;
		UStatsDebugSubsystem* Debug = nullptr;
		if (!FindPlayer(World, Stats, Debug))
		{
			return;
		}
		for (const FStatInfo& Info : GetStatInfos())
		{
			Report(Describe(*Stats, *Debug, Info), true, 10.f);
		}
	}

	static void Clear(const TArray<FString>& Args, UWorld* World)
	{
		UStatsManagerComponent* Stats = nullptr;
		UStatsDebugSubsystem* Debug = nullptr;
		if (!FindPlayer(World, Stats, Debug))
		{
			return;
		}

		if (Args.IsEmpty())
		{
			Debug->ClearAll(*Stats);
			Report(TEXT("Stats: all test bonuses removed."), true);
			return;
		}

		if (const FStatInfo* Info = FindStat(FString::Join(Args, TEXT(" "))))
		{
			const bool bRemoved = Debug->ClearBonus(*Stats, Info->Stat);
			Report(bRemoved ? Describe(*Stats, *Debug, *Info) : FString::Printf(TEXT("Stats: %s has no test bonus."), Info->Name), bRemoved);
		}
	}
}

static FAutoConsoleCommandWithWorldAndArgs GPathfinderStatsAddCommand(
	TEXT("Stats.Add"),
	TEXT("Debug: Stats.Add <damage|attackspeed|movespeed|crit|critdamage|cooldown|health|defense> <Amount>, e.g. Stats.Add attackspeed 50. Stacks."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PathfinderStatsDebug::Add),
	ECVF_Cheat);

static FAutoConsoleCommandWithWorld GPathfinderStatsShowCommand(
	TEXT("Stats.Show"),
	TEXT("Debug: prints the player's stats and what Stats.Add added."),
	FConsoleCommandWithWorldDelegate::CreateStatic(&PathfinderStatsDebug::Show),
	ECVF_Cheat);

static FAutoConsoleCommandWithWorldAndArgs GPathfinderStatsClearCommand(
	TEXT("Stats.Clear"),
	TEXT("Debug: Stats.Clear [Stat] removes what Stats.Add added (everything, or one stat)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PathfinderStatsDebug::Clear),
	ECVF_Cheat);

#endif // !UE_BUILD_SHIPPING
