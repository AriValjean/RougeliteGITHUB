// RewardGameTests.cpp
// Uses chests, health shards and Miser's Tooth like a player would, in a real Forest room. Needs a running game, so it isn't
// in the editor's test list. Run it with:
//   UnrealEditor-Cmd <project> /Engine/Maps/Entry -game -RenderOffscreen -benchmark -fps=30
//     -ExecCmds="Automation RunTests PathfinderRewards;Quit"
// It writes to the save file of the project it runs in (Memoria from clearing the room).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Accessory/AccessoryEffect_MisersTooth.h"
#include "Accessory/AccessoryManagerComponent.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Combat/HealthComponent.h"
#include "Currency/CurrencyManagerComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/InteractionManagerComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Loot/ChestChoiceWidget.h"
#include "Loot/HealthShard.h"
#include "Loot/PathfinderChest.h"
#include "Loot/RewardSpot.h"
#include "Loot/RoomRewardSettings.h"
#include "Loot/RoomRewardsComponent.h"
#include "RoomFlow/RoomDirector.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "Stats/StatsManagerComponent.h"
#include "UObject/StrongObjectPtr.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"

class FRewardsCommand : public IAutomationLatentCommand
{
public:
	explicit FRewardsCommand(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			World = Context.WorldType == EWorldType::Game && Context.World() ? Context.World() : World;
		}
		ACharacter* Player = World ? UGameplayStatics::GetPlayerCharacter(World, 0) : nullptr;
		if (FPlatformTime::Seconds() - StartTime > 180.0)
		{
			Test->AddError(FString::Printf(TEXT("took too long (step %d)"), Step));
			return true;
		}
		if (!Player || !World->HasBegunPlay() || (Step == 0 && World->GetTimeSeconds() < 3.0))
		{
			return false;
		}

		ARoomDirector* Director = nullptr;
		for (TActorIterator<ARoomDirector> It(World); It; ++It) { Director = *It; }
		UInteractionManagerComponent* Interaction = Player->FindComponentByClass<UInteractionManagerComponent>();
		UAccessoryManagerComponent* Accessories = Player->FindComponentByClass<UAccessoryManagerComponent>();
		UCurrencyManagerComponent* Wallet = UCurrencyManagerComponent::FindCurrencyManager(Player);
		UHealthComponent* Health = UHealthComponent::FindHealthComponent(Player);
		UStatsManagerComponent* Stats = Player->FindComponentByClass<UStatsManagerComponent>();
		APlayerController* PC = Cast<APlayerController>(Player->GetController());
		if (!Director || !Interaction || !Accessories || !Wallet || !Health || !Stats || !PC)
		{
			Test->AddError(TEXT("missing room director or player component"));
			return true;
		}

		const float Clock = static_cast<float>(FPlatformTime::Seconds() - StartTime); // real time: screens fade in real time, and pause the game
		const float Waited = Clock - StepTime;
		auto Next = [&]() { ++Step; StepTime = Clock; return false; };
		auto Held = [&]() { int32 Total = 0; for (const TPair<FName, int32>& Pair : Accessories->GetAccessoryCounts()) { Total += Pair.Value; } return Total; };
		auto Press = [&]() { Interaction->BeginInteract(); Interaction->EndInteract(); };
		auto StandAt = [&](const AActor* Target)
		{
			Player->SetActorLocation(Target->GetActorLocation() + Target->GetActorForwardVector() * 130.f + FVector(0.f, 0.f, 100.f), false, nullptr, ETeleportType::TeleportPhysics);
			PC->SetControlRotation((Target->GetActorLocation() - Player->GetActorLocation()).Rotation());
		};

		switch (Step)
		{
		case 0: // the room rolls its rewards on hand-placed spots; here the test places them
		{
			Health->SetInvincible(true);
			Test->TestTrue(TEXT("in a combat room"), World->GetGameInstance()->GetSubsystem<URoomFlowSubsystem>()->CurrentRoomType == ERoomType::Combat);
			Test->TestEqual(TEXT("no spots placed yet, so no chests"), Director->GetRoomRewards()->GetChests().Num(), 0);
			const FVector Center = Player->GetActorLocation();
			for (int32 Index = 0; Index < 7; ++Index)
			{
				const FVector Place = Center + FRotator(0.f, Index * 51.f, 0.f).Vector() * 350.f;
				ARewardSpot* Spot = World->SpawnActor<ARewardSpot>(Place, (Center - Place).Rotation());
				Spot->SpotType = Index < 4 ? ERewardSpotType::Chest : ERewardSpotType::HealthShard;
			}
			Health->SpendHealth(Health->GetMaxHealth() * 0.7f);
			Director->GetRoomRewards()->SpawnRewards();
			const TArray<APathfinderChest*>& Chests = Director->GetRoomRewards()->GetChests();
			Test->TestTrue(TEXT("at most two chests"), Chests.Num() <= 2);
			Test->TestTrue(TEXT("not two of the same type"), Chests.Num() < 2 || Chests[0]->ChestType != Chests[1]->ChestType);
			if (Chests.IsEmpty()) // rare, but allowed: test the lock on one of our own
			{
				Chest = SpawnChest(World, Player, EChestType::Basic, true);
			}
			else
			{
				Chest = Chests[0];
			}
			Wallet->SetGold(5000);
			StandAt(Chest.Get());
			return Next();
		}
		case 1: // locked while enemies are left
			if (Waited < 0.7f) { return false; }
			Test->TestTrue(TEXT("locked"), Chest->GetState() == EChestState::Locked);
			Test->TestTrue(TEXT("no prompt while locked"), Interaction->GetFocusedInteractable() != Chest.Get());
			Shot(TEXT("1_locked"));
			return Next();
		case 2: // the room is cleared
			if (Waited < 0.3f) { return false; }
			Director->GetRoomRewards()->UnlockChests();
			Chest->Unlock();
			Test->TestTrue(TEXT("never more than one shard"), CountShards(World) <= 1);
			Test->TestTrue(TEXT("unlocked"), Chest->GetState() == EChestState::Ready);
			Chest->Destroy();
			Chest = SpawnChest(World, Player, EChestType::Basic);
			return Next();
		case 3: // too poor
			if (Waited < 0.7f) { return false; }
			Test->TestTrue(TEXT("prompt on the chest"), Interaction->GetFocusedInteractable() == Chest.Get());
			Test->TestEqual(TEXT("Basic costs 200 in stage 1"), Chest->GetGoldCost(), 200);
			Wallet->SetGold(150);
			HeldBefore = Held();
			Press();
			Test->TestTrue(TEXT("150 gold isn't enough"), Chest->GetState() == EChestState::Ready && Wallet->GetGoldAmount() == 150 && Held() == HeldBefore);
			Shot(TEXT("2_too_poor"));
			return Next();
		case 4: // buys it
			if (Waited < 0.4f) { return false; }
			Wallet->SetGold(500);
			Press();
			Test->TestTrue(TEXT("Basic: paid, opened, one accessory"), Chest->GetState() == EChestState::Opened && Wallet->GetGoldAmount() == 300 && Held() == HeldBefore + 1);
			{
				TArray<UUserWidget*> Popups;
				UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Popups, UPathfinderRoomRewardSettings::Get()->AccessoryPopupClass.LoadSynchronous(), false);
				Test->TestTrue(TEXT("the accessory popup shows"), Popups.Num() > 0 && Popups[0]->IsInViewport());
			}
			return Next();
		case 5:
			if (Waited < 1.f) { return false; }
			Shot(TEXT("3_basic_open"));
			Press();
			Test->TestTrue(TEXT("an open chest gives nothing more"), Wallet->GetGoldAmount() == 300 && Held() == HeldBefore + 1);
			return Next();
		case 6: // Choice chest
			if (Waited < 3.f) { return false; }
			Chest->Destroy();
			Chest = SpawnChest(World, Player, EChestType::Choice);
			Wallet->SetGold(1000);
			return Next();
		case 7:
			if (Waited < 0.7f) { return false; }
			HeldBefore = Held();
			Press();
			Test->TestTrue(TEXT("Choice: paid 300, nothing given yet"), Chest->GetState() == EChestState::Choosing && Wallet->GetGoldAmount() == 700 && Held() == HeldBefore);
			Test->TestEqual(TEXT("three accessories"), Chest->GetChoices().Num(), 3);
			Test->TestEqual(TEXT("all different"), TSet<FName>(Chest->GetChoices()).Num(), 3);
			Offer = Chest->GetChoices();
			return Next();
		case 8:
			if (Waited < 0.8f) { return false; }
			Test->TestNotNull(TEXT("choice screen is open"), FindScreen(World));
			Test->TestTrue(TEXT("game is paused"), UGameplayStatics::IsGamePaused(World));
			Shot(TEXT("4_choice"));
			return Next();
		case 9: // decide later
			if (Waited < 0.3f) { return false; }
			if (UPathfinderChestChoiceWidget* Screen = FindScreen(World)) { Screen->DeactivateWidget(); }
			return Next();
		case 10:
			if (Waited < 0.7f) { return false; }
			Test->TestFalse(TEXT("not paused after closing"), UGameplayStatics::IsGamePaused(World));
			Press();
			Press(); // twice, while it is still fading in
			Test->TestTrue(TEXT("same offer, no second payment"), Chest->GetChoices() == Offer && Wallet->GetGoldAmount() == 700);
			return Next();
		case 11:
			if (Waited < 0.8f) { return false; }
			if (UPathfinderChestChoiceWidget* Screen = FindScreen(World))
			{
				const int32 Had = Accessories->GetStackCount(Offer[1]);
				Screen->Choose(1);
				Test->TestTrue(TEXT("got the second one, and only that"), Accessories->GetStackCount(Offer[1]) == Had + 1 && Held() == HeldBefore + 1);
				Test->TestTrue(TEXT("Choice chest is empty"), Chest->GetState() == EChestState::Opened);
			}
			else { Test->AddError(TEXT("choice screen didn't open again")); }
			return Next();
		case 12:
			if (Waited < 0.7f) { return false; }
			Test->TestFalse(TEXT("not paused after choosing"), UGameplayStatics::IsGamePaused(World));
			Test->TestNull(TEXT("no second screen behind it"), FindScreen(World));
			Shot(TEXT("5_chosen"));
			Chest->Destroy();
			return Next();
		case 13: // Blood chest, enough health: pays part of it
			ChestTable.Reset(UPathfinderRoomRewardSettings::Get()->ChestTable.LoadSynchronous()); // or it is unloaded between two chests
			BloodRow = const_cast<FChestRow*>(UPathfinderRoomRewardSettings::Get()->FindChest(EChestType::Blood)); // in memory only, never saved
			BloodRowBefore = *BloodRow;
			BloodRow->AccessoriesShown = 1; // whatever the table says now, both settings are checked
			BloodRow->LowHealthAccessoriesShown = 1;
			Chest = SpawnChest(World, Player, EChestType::Blood);
			Health->RestoreCurrentHealth(Health->GetMaxHealth());
			return Next();
		case 14:
		{
			if (Waited < 0.7f) { return false; }
			Shot(TEXT("6_blood"));
			HeldBefore = Held();
			const int32 Cost = Chest->GetHealthCost(Player);
			Test->TestFalse(TEXT("no deal at full health"), Chest->IsLowHealthDeal(Player));
			Test->TestTrue(TEXT("costs 25%"), FMath::IsWithinInclusive(Cost - Health->GetMaxHealth() * 0.25f, 0.f, 1.f));
			Press();
			Test->TestTrue(TEXT("Blood: health paid, one accessory"), FMath::IsNearlyEqual(Health->GetCurrentHealth(), Health->GetMaxHealth() - Cost, 0.01f) && Held() == HeldBefore + 1);
			return Next();
		}
		case 15: // Blood chest, too little health: 1 health, Unique or better
			if (Waited < 3.f) { return false; }
			Chest->Destroy();
			Chest = SpawnChest(World, Player, EChestType::Blood);
			Health->RestoreCurrentHealth(Health->GetMaxHealth() * 0.2f);
			return Next();
		case 16:
		{
			if (Waited < 0.7f) { return false; }
			Shot(TEXT("7_blood_deal"));
			Test->TestTrue(TEXT("offers the deal"), Chest->IsLowHealthDeal(Player));
			const TMap<FName, int32> Before = Accessories->GetAccessoryCounts();
			Press();
			Test->TestEqual(TEXT("exactly 1 health"), Health->GetCurrentHealth(), 1.f);
			Test->TestFalse(TEXT("still alive"), Health->IsDead());
			for (const TPair<FName, int32>& Pair : Accessories->GetAccessoryCounts())
			{
				FAccessoryData Data;
				if (Pair.Value > Before.FindRef(Pair.Key) && Accessories->GetAccessoryData(Pair.Key, Data))
				{
					Test->AddInfo(FString::Printf(TEXT("REWARDS: the deal gave %s"), *Pair.Key.ToString()));
					Test->TestTrue(TEXT("Unique or better"), Data.Rarity >= EItemRarity::Unique);
				}
			}
			return Next();
		}
		case 17: // the same deal, but the player chooses. The normal price stays random
			if (Waited < 3.f) { return false; }
			Chest->Destroy();
			BloodRow->LowHealthAccessoriesShown = 3;
			Chest = SpawnChest(World, Player, EChestType::Blood);
			Health->RestoreCurrentHealth(Health->GetMaxHealth() * 0.2f);
			return Next();
		case 18:
			if (Waited < 0.7f) { return false; }
			Shot(TEXT("9_deal_choice"));
			HeldBefore = Held();
			Press();
			Test->TestEqual(TEXT("choosing deal: exactly 1 health"), Health->GetCurrentHealth(), 1.f);
			Test->TestTrue(TEXT("choosing deal: nothing given yet"), Chest->GetState() == EChestState::Choosing && Held() == HeldBefore);
			Test->TestEqual(TEXT("choosing deal: three accessories"), Chest->GetChoices().Num(), 3);
			for (const FName Id : Chest->GetChoices())
			{
				FAccessoryData Data;
				Test->TestTrue(TEXT("choosing deal: all Unique or better"), Accessories->GetAccessoryData(Id, Data) && Data.Rarity >= EItemRarity::Unique);
			}
			return Next();
		case 19:
			if (Waited < 0.8f) { return false; }
			Shot(TEXT("10_deal_screen"));
			if (UPathfinderChestChoiceWidget* Screen = FindScreen(World)) { Screen->Choose(0); }
			else { Test->AddError(TEXT("choosing deal: no choice screen")); }
			Test->TestTrue(TEXT("choosing deal: got one"), Chest->GetState() == EChestState::Opened && Held() == HeldBefore + 1);
			*BloodRow = BloodRowBefore;
			return Next();
		case 20: // health shard, while running
		{
			if (Waited < 0.7f) { return false; }
			Chest->Destroy();
			for (TActorIterator<AHealthShard> It(World); It; ++It) { It->Destroy(); }
			Health->RestoreCurrentHealth(Health->GetMaxHealth());
			Shard = World->SpawnActor<AHealthShard>(Player->GetActorLocation() + Player->GetActorForwardVector() * 100.f - FVector(0.f, 0.f, 90.f), FRotator::ZeroRotator);
			return Next();
		}
		case 21:
			if (Waited < 0.5f) { return false; }
			Test->TestTrue(TEXT("shard is in reach"), Interaction->GetFocusedInteractable() == Shard.Get());
			Press();
			Test->TestTrue(TEXT("stays at full health"), Shard.IsValid() && !Shard->IsActorBeingDestroyed());
			Health->RestoreCurrentHealth(Health->GetMaxHealth() * 0.5f);
			return Next();
		case 22:
			if (Waited < 0.5f) { return false; }
			Test->TestTrue(TEXT("walking into it does nothing"), Shard.IsValid() && FMath::IsNearlyEqual(Health->GetHealthPercent(), 0.5f, 0.02f));
			Shot(TEXT("8_shard"));
			return Next();
		case 23:
		{
			if (Waited < 0.3f) { return false; }
			const FVector Running = Player->GetActorForwardVector() * 500.f;
			Player->GetCharacterMovement()->Velocity = Running;
			Press();
			Test->TestTrue(TEXT("small shard heals 10% at once"), FMath::IsNearlyEqual(Health->GetHealthPercent(), 0.6f, 0.02f));
			Test->TestTrue(TEXT("speed is kept"), Player->GetCharacterMovement()->Velocity.Equals(Running, 1.f) && !Player->GetCurrentMontage());
			Test->TestTrue(TEXT("shard is used up"), !Shard.IsValid() || Shard->IsActorBeingDestroyed());
			return Next();
		}
		case 24: // Miser's Tooth
		{
			Test->TestTrue(TEXT("Miser's Tooth is in the table"), Accessories->AddAccessory(TEXT("Acc_Relic_MisersTooth")));
			Wallet->SetGold(0);
			const float Base = Stats->GetTotal(ECharacterStatType::AttackDamage);
			Wallet->SetGold(550);
			Test->TestTrue(TEXT("550 gold = +10% damage"), FMath::IsNearlyEqual(Stats->GetTotal(ECharacterStatType::AttackDamage), Base * 1.1f, 0.001f));
			Wallet->TrySpendGold(200);
			Test->TestTrue(TEXT("spending 200 = +6%"), FMath::IsNearlyEqual(Stats->GetTotal(ECharacterStatType::AttackDamage), Base * 1.06f, 0.001f));
			Test->AddInfo(TEXT("REWARDS: all steps done"));
			return true;
		}
		default:
			return true;
		}
	}

private:
	static UPathfinderChestChoiceWidget* FindScreen(UWorld* World)
	{
		TArray<UUserWidget*> Found;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, UPathfinderChestChoiceWidget::StaticClass(), false);
		for (UUserWidget* Widget : Found)
		{
			UPathfinderChestChoiceWidget* Screen = Cast<UPathfinderChestChoiceWidget>(Widget);
			if (Screen && Screen->IsActivated()) { return Screen; }
		}
		return nullptr;
	}

	/** Like the Chest.Spawn command: unlocked, in front of the player. */
	static APathfinderChest* SpawnChest(UWorld* World, ACharacter* Player, EChestType Type, bool bLocked = false)
	{
		const FRotator Facing(0.f, Player->GetActorRotation().Yaw + 180.f, 0.f);
		const FVector Feet = Player->GetActorLocation() - FVector(0.f, 0.f, 90.f);
		const FTransform Place(Facing, Feet - Facing.Vector() * 150.f);
		APathfinderChest* Chest = World->SpawnActorDeferred<APathfinderChest>(APathfinderChest::StaticClass(), Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Chest->ChestType = Type;
		Chest->bStartsLocked = bLocked;
		Chest->FinishSpawning(Place);
		return Chest;
	}

	static int32 CountShards(UWorld* World)
	{
		int32 Count = 0;
		for (TActorIterator<AHealthShard> It(World); It; ++It) { ++Count; }
		return Count;
	}

	static void Shot(const FString& Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Rewards") / Name + TEXT(".png"), true, false);
	}

	FAutomationTestBase* Test;
	int32 Step = 0, HeldBefore = 0;
	const double StartTime = FPlatformTime::Seconds();
	TStrongObjectPtr<UDataTable> ChestTable;
	FChestRow* BloodRow = nullptr;
	FChestRow BloodRowBefore;
	float StepTime = 0.f;
	TArray<FName> Offer;
	TWeakObjectPtr<APathfinderChest> Chest;
	TWeakObjectPtr<AHealthShard> Shard;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRewardsGameTest, "PathfinderRewards.ChestsAndShards", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FRewardsGameTest::RunTest(const FString& Parameters)
{
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game && Context.OwningGameInstance)
		{
			Context.OwningGameInstance->GetSubsystem<URoomFlowSubsystem>()->EndRun(false);
		}
	}
	AutomationOpenMap(TEXT("/Game/Levels/Stages/Forest_1/Forest_ClaudeTest2"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FRewardsCommand(this));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
