// OriginSubsystem.cpp

#include "Classes/OriginSubsystem.h"

#include "Classes/ClassSettings.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "Story/StoryTypes.h"

DEFINE_LOG_CATEGORY_STATIC(LogOrigin, Log, All);

void UOriginSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	UPathfinderMetaSubsystem* Meta = Collection.InitializeDependency<UPathfinderMetaSubsystem>();
	Super::Initialize(Collection);

	OriginTable = GetDefault<UPathfinderClassSettings>()->OriginTable.LoadSynchronous();
	if (!OriginTable)
	{
		UE_LOG(LogOrigin, Warning, TEXT("No Origin Table set in Project Settings > Game > Classes and Origins. The player has no origin."));
	}
	if (Meta)
	{
		Meta->OnSaveReset.AddUniqueDynamic(this, &UOriginSubsystem::HandleSaveReset);
	}
	Stream.GenerateNewSeed();
}

UPathfinderMetaSubsystem* UOriginSubsystem::GetMeta() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr;
}

const FOriginRow* UOriginSubsystem::FindOrigin(FName OriginId) const
{
	return OriginTable && !OriginId.IsNone() ? OriginTable->FindRow<FOriginRow>(OriginId, TEXT("FindOrigin"), false) : nullptr;
}

// ---------------------------------------------------------------- Rules

int32 UOriginSubsystem::GetLifeNumber(const FStoryProgress& Story)
{
	// At camp the player is already living the life of the NEXT run, so starting that run doesn't change the number.
	return Story.Runs.RunsStarted + (Story.Runs.StageInProgress > 0 ? 0 : 1);
}

FName UOriginSubsystem::PickOrigin(TArray<FName> Options, FName Previous, FRandomStream& Random)
{
	if (Options.Num() > 1)
	{
		Options.Remove(Previous);
	}
	return Options.IsEmpty() ? NAME_None : Options[Random.RandRange(0, Options.Num() - 1)];
}

// ---------------------------------------------------------------- Picking

void UOriginSubsystem::BeginLife()
{
	const UPathfinderMetaSubsystem* Meta = GetMeta();
	if (!Meta || !OriginTable)
	{
		return;
	}

	const FStoryProgress& Story = Meta->GetStoryProgress();
	if (Story.OriginLife != GetLifeNumber(Story) || !FindOrigin(Story.CurrentOrigin))
	{
		Roll();
	}
}

void UOriginSubsystem::Roll()
{
	TArray<FName> Options;
	if (OriginTable)
	{
		OriginTable->ForeachRow<FOriginRow>(TEXT("RollOrigin"), [&Options](const FName& Id, const FOriginRow& Row)
		{
			if (Row.bCanBeRolled)
			{
				Options.Add(Id);
			}
		});
	}

	const FName Picked = PickOrigin(MoveTemp(Options), GetCurrentOrigin(), Stream);
	if (Picked.IsNone())
	{
		UE_LOG(LogOrigin, Warning, TEXT("DT_OriginsCPP has no origin that can be rolled."));
		return;
	}
	SetOrigin(Picked);
}

bool UOriginSubsystem::SetOrigin(FName OriginId)
{
	UPathfinderMetaSubsystem* Meta = GetMeta();
	if (!Meta || !FindOrigin(OriginId))
	{
		UE_LOG(LogOrigin, Warning, TEXT("Set Origin: '%s' is not a row in DT_OriginsCPP."), *OriginId.ToString());
		return false;
	}

	FStoryProgress& Story = Meta->EditStoryProgress(); // also saves
	Story.CurrentOrigin = OriginId;
	Story.OriginLife = GetLifeNumber(Story);

	UE_LOG(LogOrigin, Log, TEXT("Life %d: origin '%s'."), Story.OriginLife, *OriginId.ToString());
	OnOriginChanged.Broadcast(OriginId);
	return true;
}

void UOriginSubsystem::HandleSaveReset()
{
	BeginLife();
}

// ---------------------------------------------------------------- Lookups

FName UOriginSubsystem::GetCurrentOrigin() const
{
	const UPathfinderMetaSubsystem* Meta = GetMeta();
	return Meta ? Meta->GetStoryProgress().CurrentOrigin : NAME_None;
}

bool UOriginSubsystem::GetOriginData(FName OriginId, FOriginRow& OutData) const
{
	const FOriginRow* Row = FindOrigin(OriginId);
	if (Row)
	{
		OutData = *Row;
	}
	return Row != nullptr;
}

FText UOriginSubsystem::GetCurrentOriginDisplayName() const
{
	const FOriginRow* Row = FindOrigin(GetCurrentOrigin());
	return Row ? Row->DisplayName : FText::GetEmpty();
}

float UOriginSubsystem::GetStatBonus(ECharacterStatType Stat, EModifierMode Mode) const
{
	float Total = 0.f;
	if (const FOriginRow* Row = FindOrigin(GetCurrentOrigin()))
	{
		for (const FStatModifier& Modifier : Row->StatModifiers)
		{
			Total += Modifier.StatType == Stat && Modifier.Mode == Mode ? Modifier.BaseValue : 0.f;
		}
	}
	return Total;
}

// ---------------------------------------------------------------- Debug console commands

#if !UE_BUILD_SHIPPING
struct FOriginDebugCommands
{
	static UOriginSubsystem* Get(const UWorld* World)
	{
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<UOriginSubsystem>() : nullptr;
	}

	static void Reroll(UWorld* World)
	{
		if (UOriginSubsystem* Origins = Get(World))
		{
			Origins->Roll();
		}
	}
};

static FAutoConsoleCommandWithWorld GOriginPrintCommand(
	TEXT("Origin.Print"),
	TEXT("Prints the origin of this life."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (const UOriginSubsystem* Origins = FOriginDebugCommands::Get(World))
		{
			UE_LOG(LogOrigin, Display, TEXT("Origin: %s (%s)"), *Origins->GetCurrentOriginDisplayName().ToString(), *Origins->GetCurrentOrigin().ToString());
		}
	}),
	ECVF_Cheat);

static FAutoConsoleCommandWithWorldAndArgs GOriginSetCommand(
	TEXT("Origin.Set"),
	TEXT("Origin.Set <row name> - gives this life a certain origin."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UOriginSubsystem* Origins = FOriginDebugCommands::Get(World); Origins && Args.Num() > 0)
		{
			Origins->SetOrigin(FName(*Args[0]));
		}
	}),
	ECVF_Cheat);

static FAutoConsoleCommandWithWorld GOriginRerollCommand(
	TEXT("Origin.Reroll"),
	TEXT("Picks another random origin for this life."),
	FConsoleCommandWithWorldDelegate::CreateStatic(&FOriginDebugCommands::Reroll),
	ECVF_Cheat);
#endif
