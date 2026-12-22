// LoreSubsystem.cpp

#include "Story/LoreSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "Story/StorySettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogLore, Log, All);

void ULoreSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UPathfinderMetaSubsystem>();
	Super::Initialize(Collection);
	LoreTable = UPathfinderStorySettings::Get()->LoreTable.LoadSynchronous();
}

UPathfinderMetaSubsystem* ULoreSubsystem::GetMeta() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr;
}

bool ULoreSubsystem::GrantLoreItem(FName LoreId)
{
	FLoreItemRow Row;
	if (!GetLoreItemData(LoreId, Row))
	{
		UE_LOG(LogLore, Warning, TEXT("Grant Lore Item: '%s' is not a row in DT_LoreItemsCPP."), *LoreId.ToString());
		return false;
	}

	UPathfinderMetaSubsystem* Meta = GetMeta();
	if (!Meta || Meta->GetStoryProgress().FoundLore.Contains(LoreId))
	{
		return false;
	}

	FStoryProgress& Story = Meta->EditStoryProgress();
	Story.FoundLore.Add(LoreId, Story.Runs.RunsStarted);
	UE_LOG(LogLore, Log, TEXT("Found lore item '%s' (%d in total)."), *LoreId.ToString(), Story.FoundLore.Num());
	OnLoreItemFound.Broadcast(LoreId);
	return true;
}

bool ULoreSubsystem::HasLoreItem(FName LoreId) const
{
	const UPathfinderMetaSubsystem* Meta = GetMeta();
	return Meta && Meta->GetStoryProgress().FoundLore.Contains(LoreId);
}

int32 ULoreSubsystem::GetFoundCount() const
{
	const UPathfinderMetaSubsystem* Meta = GetMeta();
	return Meta ? Meta->GetStoryProgress().FoundLore.Num() : 0;
}

TArray<FName> ULoreSubsystem::GetAllLoreIds() const
{
	TArray<FName> Ids = LoreTable ? LoreTable->GetRowNames() : TArray<FName>();
	Ids.StableSort([this](const FName& A, const FName& B)
	{
		const FLoreItemRow* RowA = LoreTable->FindRow<FLoreItemRow>(A, TEXT("LoreSort"), false);
		const FLoreItemRow* RowB = LoreTable->FindRow<FLoreItemRow>(B, TEXT("LoreSort"), false);
		return (RowA ? RowA->SortOrder : 0) < (RowB ? RowB->SortOrder : 0);
	});
	return Ids;
}

bool ULoreSubsystem::GetLoreItemData(FName LoreId, FLoreItemRow& OutData) const
{
	const FLoreItemRow* Row = LoreTable && !LoreId.IsNone() ? LoreTable->FindRow<FLoreItemRow>(LoreId, TEXT("GetLoreItemData"), false) : nullptr;
	if (Row)
	{
		OutData = *Row;
	}
	return Row != nullptr;
}

static FAutoConsoleCommandWithWorldAndArgs GLoreGiveCommand(
	TEXT("Lore.Give"),
	TEXT("Lore.Give <row name> - the player finds this lore item."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		if (ULoreSubsystem* Lore = GI ? GI->GetSubsystem<ULoreSubsystem>() : nullptr; Lore && Args.Num() > 0)
		{
			const bool bNew = Lore->GrantLoreItem(FName(*Args[0]));
			UE_LOG(LogLore, Log, TEXT("Lore.Give %s: %s"), *Args[0], bNew ? TEXT("found") : TEXT("already found, or no such row"));
		}
	}),
	ECVF_Cheat);

static FAutoConsoleCommandWithWorld GLoreResetCommand(
	TEXT("Lore.Reset"),
	TEXT("Forgets every lore item found."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		if (UPathfinderMetaSubsystem* Meta = GI ? GI->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr)
		{
			Meta->EditStoryProgress().FoundLore.Reset();
			UE_LOG(LogLore, Display, TEXT("Lore.Reset: no lore item is found now."));
		}
	}),
	ECVF_Cheat);
