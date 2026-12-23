// RunSummarySubsystem.cpp

#include "RoomFlow/RunSummarySubsystem.h"

#include "Accessory/AccessoryManagerComponent.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Combat/HealthComponent.h"
#include "Enemies/EnemyInfoComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Inventory/InventoryManagerComponent.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "RoomFlow/RoomFlowSettings.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "RoomFlow/RunSummaryWidget.h"
#include "Skills/SkillComponent.h"
#include "Skills/SubclassTypes.h"
#include "UI/PathfinderPrimaryLayout.h"
#include "UI/PathfinderUISubsystem.h"
#include "UI/PathfinderUITypes.h"

DEFINE_LOG_CATEGORY_STATIC(LogRunSummary, Log, All);

namespace
{
	const FName GoldId(TEXT("Gold"));
	const FName MemoriaId(TEXT("Memoria"));

	void SortByRarity(TArray<FRunSummaryItem>& Items)
	{
		Items.StableSort([](const FRunSummaryItem& A, const FRunSummaryItem& B) { return A.Rarity > B.Rarity; });
	}
}

URunSummarySubsystem* URunSummarySubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<URunSummarySubsystem>() : nullptr;
}

void URunSummarySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (UPathfinderMetaSubsystem* Meta = Collection.InitializeDependency<UPathfinderMetaSubsystem>())
	{
		Meta->OnCurrencyEarned.AddUniqueDynamic(this, &URunSummarySubsystem::HandleCurrencyEarned);
	}
}

void URunSummarySubsystem::Deinitialize()
{
	bTracking = false;
	ListenToPawn(nullptr);
	Super::Deinitialize();
}

UWorld* URunSummarySubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetWorld() : nullptr;
}

// ---------------------------------------------------------------- Counting

void URunSummarySubsystem::BeginRun()
{
	Summary = FRunSummary();
	MaterialCounts.Reset();
	bTracking = true;
	bFrozen = false;
}

const APawn* URunSummarySubsystem::GetPlayerPawn() const
{
	const UGameInstance* GI = GetGameInstance();
	const APlayerController* Player = GI ? GI->GetFirstLocalPlayerController() : nullptr;
	return Player ? Player->GetPawn() : nullptr;
}

void URunSummarySubsystem::Tick(float DeltaTime)
{
	// Real time, so hitstop and slow motion don't stretch the clock. One long frame (a hitch) counts as a quarter second at most.
	const UWorld* World = GetTickableGameObjectWorld();
	Summary.Seconds += World ? FMath::Min(World->DeltaRealTimeSeconds, 0.25f) : 0.f;

	// Every room is a new level with a new pawn.
	if (const APawn* Pawn = GetPlayerPawn(); Pawn && Pawn != ListenedPawn.Get())
	{
		ListenToPawn(Pawn);
	}
}

void URunSummarySubsystem::ListenToPawn(const APawn* Pawn)
{
	if (UHealthComponent* Old = ListenedHealth.Get())
	{
		Old->OnDealtDamage.RemoveDynamic(this, &URunSummarySubsystem::HandleDealtDamage);
		Old->OnDamaged.RemoveDynamic(this, &URunSummarySubsystem::HandleDamaged);
	}
	if (UInventoryManagerComponent* Old = ListenedInventory.Get())
	{
		Old->OnItemAdded.RemoveDynamic(this, &URunSummarySubsystem::HandleMaterial);
	}

	ListenedPawn = Pawn;
	ListenedHealth = UHealthComponent::FindHealthComponent(Pawn);
	ListenedInventory = UInventoryManagerComponent::FindInventoryManager(Pawn);

	if (UHealthComponent* Health = ListenedHealth.Get())
	{
		Health->OnDealtDamage.AddUniqueDynamic(this, &URunSummarySubsystem::HandleDealtDamage);
		Health->OnDamaged.AddUniqueDynamic(this, &URunSummarySubsystem::HandleDamaged);
	}
	if (UInventoryManagerComponent* Inventory = ListenedInventory.Get())
	{
		Inventory->OnItemAdded.AddUniqueDynamic(this, &URunSummarySubsystem::HandleMaterial);
	}
}

void URunSummarySubsystem::HandleDealtDamage(AActor* Target, const FDamageInfo& DamageInfo, float FinalDamage)
{
	if (IsTickable())
	{
		Summary.DamageDealt += FinalDamage;
		Summary.BiggestHit = FMath::Max(Summary.BiggestHit, FinalDamage);
	}
}

void URunSummarySubsystem::HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage)
{
	if (IsTickable())
	{
		Summary.DamageTaken += FinalDamage;
	}
}

void URunSummarySubsystem::HandleMaterial(TSubclassOf<UItemDefinition> ItemDefinition, int32 Count)
{
	if (IsTickable() && ItemDefinition)
	{
		MaterialCounts.FindOrAdd(ItemDefinition) += Count;
	}
}

void URunSummarySubsystem::HandleCurrencyEarned(FName CurrencyId, int32 Amount)
{
	if (IsTickable())
	{
		Summary.GoldEarned += CurrencyId == GoldId ? Amount : 0;
		Summary.MemoriaEarned += CurrencyId == MemoriaId ? Amount : 0;
	}
}

void URunSummarySubsystem::RecordEnemyKilled(EEnemyTier Tier)
{
	if (IsTickable())
	{
		int32& Kills = Tier == EEnemyTier::Boss ? Summary.BossesKilled : Tier == EEnemyTier::Elite ? Summary.ElitesKilled : Summary.EnemiesKilled;
		++Kills;
	}
}

void URunSummarySubsystem::FreezeRun()
{
	if (!IsTickable())
	{
		return;
	}
	bFrozen = true;

	const UGameInstance* GI = GetGameInstance();
	if (const URoomFlowSubsystem* RoomFlow = GI ? GI->GetSubsystem<URoomFlowSubsystem>() : nullptr)
	{
		FStageRow Stage;
		const FName StageId = RoomFlow->GetCurrentStageId();
		Summary.StageNumber = RoomFlow->GetStageNumber();
		Summary.StageName = RoomFlow->GetStageData(StageId, Stage) && !Stage.DisplayName.IsEmpty() ? Stage.DisplayName : FText::FromName(StageId);
		Summary.RoomsCleared = RoomFlow->RoomsCompletedThisRun;
	}

	const APawn* Pawn = GetPlayerPawn();
	if (const USkillComponent* Skills = Pawn ? Pawn->FindComponentByClass<USkillComponent>() : nullptr)
	{
		Summary.ClassName = StaticEnum<ECharacterClass>()->GetDisplayNameTextByValue(static_cast<int64>(Skills->GetCurrentClass()));
		if (const ESubclass Subclass = Skills->GetCurrentSubclass(); Subclass != ESubclass::None)
		{
			FSubclassDefinition Data;
			Summary.SubclassName = Skills->GetSubclassData(Subclass, Data) && !Data.DisplayName.IsEmpty()
				? Data.DisplayName : StaticEnum<ESubclass>()->GetDisplayNameTextByValue(static_cast<int64>(Subclass));
		}
	}

	// Accessories can't be lost during a run, so what the player holds now is what they collected.
	Summary.Accessories.Reset();
	if (const UAccessoryManagerComponent* Accessories = Pawn ? Pawn->FindComponentByClass<UAccessoryManagerComponent>() : nullptr)
	{
		for (const TPair<FName, int32>& Held : Accessories->GetAccessoryCounts())
		{
			FAccessoryData Data;
			if (Held.Value > 0 && Accessories->GetAccessoryData(Held.Key, Data))
			{
				FRunSummaryItem& Item = Summary.Accessories.AddDefaulted_GetRef();
				Item.Name = Data.DisplayName;
				Item.Icon = Data.Icon;
				Item.Rarity = Data.Rarity;
				Item.Count = Held.Value;
			}
		}
	}

	Summary.Materials.Reset();
	for (const TPair<TSubclassOf<UItemDefinition>, int32>& Found : MaterialCounts)
	{
		if (const UItemDefinition* Definition = Found.Key ? Found.Key->GetDefaultObject<UItemDefinition>() : nullptr)
		{
			FRunSummaryItem& Item = Summary.Materials.AddDefaulted_GetRef();
			Item.Name = Definition->ItemName;
			Item.Icon = Definition->ItemIcon;
			Item.Rarity = Definition->Rarity;
			Item.Count = Found.Value;
		}
	}
	SortByRarity(Summary.Accessories);
	SortByRarity(Summary.Materials);

	ListenToPawn(nullptr);
}

// ---------------------------------------------------------------- The screen

bool URunSummarySubsystem::ShowScreen(const FRunSummary& InSummary, TFunction<void()> OnContinue)
{
	if (IsScreenOpen())
	{
		return false;
	}

	const UGameInstance* GI = GetGameInstance();
	APlayerController* Player = GI ? GI->GetFirstLocalPlayerController() : nullptr;
	const ULocalPlayer* LocalPlayer = Player ? Player->GetLocalPlayer() : nullptr;
	UPathfinderUISubsystem* UI = LocalPlayer ? LocalPlayer->GetSubsystem<UPathfinderUISubsystem>() : nullptr;
	const UPathfinderPrimaryLayout* Layout = UI ? UI->InitializeLayout(Player) : nullptr;
	if (!Layout)
	{
		UE_LOG(LogRunSummary, Warning, TEXT("The run-end screen could not be opened: no UI layout."));
		return false;
	}

	TSubclassOf<UPathfinderRunSummaryWidget> ScreenClass = GetDefault<UPathfinderRoomFlowSettings>()->RunSummaryWidgetClass.LoadSynchronous();
	if (!ScreenClass)
	{
		ScreenClass = UPathfinderRunSummaryWidget::StaticClass();
	}
	UPathfinderRunSummaryWidget* Widget = Cast<UPathfinderRunSummaryWidget>(UI->PushWidgetToLayer(PathfinderUITags::Layer_Menu, ScreenClass));
	if (!Widget)
	{
		UE_LOG(LogRunSummary, Warning, TEXT("The run-end screen could not be opened."));
		return false;
	}

	Screen = Widget;
	ContinueAction = MoveTemp(OnContinue);
	HideOtherScreens(Layout);
	Widget->ShowSummary(InSummary, FSimpleDelegate::CreateUObject(this, &URunSummarySubsystem::HandleContinue));

	UE_LOG(LogRunSummary, Log, TEXT("%s after %.0f s: stage %d, %d rooms, %d enemies, %d elites, %d bosses, %.0f dealt, %.0f biggest hit, %.0f taken, %d gold, %d Memoria, %d accessories, %d materials."),
		*StaticEnum<ERunResult>()->GetNameStringByValue(static_cast<int64>(InSummary.Result)), InSummary.Seconds, InSummary.StageNumber, InSummary.RoomsCleared,
		InSummary.EnemiesKilled, InSummary.ElitesKilled, InSummary.BossesKilled, InSummary.DamageDealt, InSummary.BiggestHit, InSummary.DamageTaken,
		InSummary.GoldEarned, InSummary.MemoriaEarned, InSummary.Accessories.Num(), InSummary.Materials.Num());
	return true;
}

void URunSummarySubsystem::HandleContinue()
{
	const TFunction<void()> Action = MoveTemp(ContinueAction);
	ContinueAction = nullptr;
	if (Action)
	{
		// The screen stays up until camp loads, so the room doesn't flash by.
		Screen.Reset();
		HiddenScreens.Reset();
		Action();
		return;
	}

	// Run.ShowSummary: back to the game.
	if (UPathfinderRunSummaryWidget* Widget = Screen.Get())
	{
		Widget->DeactivateWidget();
	}
	Screen.Reset();
	for (const TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>& Hidden : HiddenScreens)
	{
		if (UUserWidget* Widget = Hidden.Key.Get())
		{
			Widget->SetVisibility(Hidden.Value);
		}
	}
	HiddenScreens.Reset();
}

void URunSummarySubsystem::HideOtherScreens(const UUserWidget* Layout)
{
	// The game stays visible behind the screen, the HUD shouldn't.
	HiddenScreens.Reset();
	TArray<UUserWidget*> TopLevel;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetGameInstance(), TopLevel, UUserWidget::StaticClass(), true);
	for (UUserWidget* Widget : TopLevel)
	{
		if (Widget && Widget != Layout && Widget->IsVisible())
		{
			HiddenScreens.Emplace(Widget, Widget->GetVisibility());
			Widget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

// ---------------------------------------------------------------- Sample numbers

FRunSummary URunSummarySubsystem::MakeSample(ERunResult Result, const AActor* Player)
{
	FRunSummary Sample;
	Sample.Result = Result;
	Sample.KillerName = Result == ERunResult::Won ? FText::GetEmpty() : INVTEXT("Thorn Spite");
	Sample.ClassName = INVTEXT("Rogue");
	Sample.SubclassName = INVTEXT("Assassin");
	Sample.Seconds = 2278.f;
	Sample.StageNumber = 3;
	Sample.StageName = INVTEXT("Astoria");
	Sample.RoomsCleared = 14;
	Sample.EnemiesKilled = 186;
	Sample.ElitesKilled = 3;
	Sample.BossesKilled = 2;
	Sample.DamageDealt = 181768.0;
	Sample.BiggestHit = 1249.6f;
	Sample.DamageTaken = 1480.0;
	Sample.GoldEarned = 3120;
	Sample.MemoriaEarned = 64;

	// Real accessories and the materials the player owns, so the icons are real too.
	if (const UAccessoryManagerComponent* Accessories = Player ? Player->FindComponentByClass<UAccessoryManagerComponent>() : nullptr)
	{
		const TArray<FName> Ids = Accessories->GetAllAccessoryIDs();
		for (int32 Index = 0; Index < FMath::Min(Ids.Num(), 14); ++Index)
		{
			FAccessoryData Data;
			Accessories->GetAccessoryData(Ids[Index], Data);
			Sample.Accessories.Add({ Data.DisplayName, Data.Icon, Data.Rarity, 1 + (Index * 5) % 4 });
		}
	}
	if (const UInventoryManagerComponent* Inventory = UInventoryManagerComponent::FindInventoryManager(Player))
	{
		for (const FInventoryEntry& Entry : Inventory->InventoryItems)
		{
			if (const UItemDefinition* Definition = Entry.ItemDefinition ? Entry.ItemDefinition->GetDefaultObject<UItemDefinition>() : nullptr)
			{
				Sample.Materials.Add({ Definition->ItemName, Definition->ItemIcon, Definition->Rarity, Entry.Count });
			}
		}
	}
	SortByRarity(Sample.Accessories);
	SortByRarity(Sample.Materials);
	return Sample;
}

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommandWithWorldAndArgs GPathfinderShowSummaryCommand(
	TEXT("Run.ShowSummary"),
	TEXT("Debug: Run.ShowSummary [Won] opens the run-end screen with sample numbers. Continue closes it."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (URunSummarySubsystem* Summary = URunSummarySubsystem::Get(World))
		{
			const bool bWon = Args.Num() > 0 && Args[0].Equals(TEXT("Won"), ESearchCase::IgnoreCase);
			Summary->ShowScreen(URunSummarySubsystem::MakeSample(bWon ? ERunResult::Won : ERunResult::Died, Summary->GetPlayerPawn()), nullptr);
		}
	}),
	ECVF_Cheat);
#endif
