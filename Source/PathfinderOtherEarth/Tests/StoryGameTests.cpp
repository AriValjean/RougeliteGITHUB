// StoryGameTests.cpp
// Talks to every NPC in a map like a player would: walks up, presses Interact, reads every line, and checks that the NPC's
// own menu opens afterwards and that the second visit goes straight to the menu. Needs a running game, so it isn't in the
// editor's test list. Run it with:
//   UnrealEditor-Cmd <project> /Engine/Maps/Entry -game -RenderOffscreen -benchmark -fps=30
//     -ExecCmds="Automation RunTests PathfinderStory;Quit"
// It empties the story progress in the save file of the project it runs in.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Combat/HealthComponent.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "Meta/PathfinderMetaSave.h"
#include "Story/LoreSubsystem.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "RoomFlow/RunSummarySubsystem.h"
#include "RoomFlow/RunSummaryWidget.h"
#include "CommonActivatableWidget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/InteractionManagerComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "Story/DialogueComponent.h"
#include "Story/DialogueSubsystem.h"
#include "Story/DialogueWidget.h"
#include "Tests/AutomationCommon.h"
#include "UI/PathfinderPrimaryLayout.h"
#include "UI/PathfinderUITypes.h"
#include "UnrealClient.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

/** The run lives in the game instance, so one left over from the previous test would carry over. */
static void EndRunningRun()
{
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game && Context.OwningGameInstance)
		{
			Context.OwningGameInstance->GetSubsystem<URoomFlowSubsystem>()->EndRun(false);
		}
	}
}

class FTalkToEveryoneCommand : public IAutomationLatentCommand
{
public:
	FTalkToEveryoneCommand(FAutomationTestBase* InTest, const FString& InMap, FName InSpeaker) : Test(InTest), Map(InMap), OnlySpeaker(InSpeaker) {}

	virtual bool Update() override
	{
		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			World = Context.WorldType == EWorldType::Game && Context.World() ? Context.World() : World;
		}
		ACharacter* Player = World ? UGameplayStatics::GetPlayerCharacter(World, 0) : nullptr;
		if (++Frames > 6000)
		{
			Test->AddError(FString::Printf(TEXT("%s: took too long (step %d)"), *Map, Step));
			return true;
		}
		if (!Player || !World->HasBegunPlay() || World->GetTimeSeconds() < 4.0)
		{
			return false;
		}

		UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(World);
		UInteractionManagerComponent* Interaction = Player->FindComponentByClass<UInteractionManagerComponent>();
		APlayerController* PC = Cast<APlayerController>(Player->GetController());
		if (!Dialogue || !Interaction || !PC)
		{
			Test->AddError(Map + TEXT(": no dialogue subsystem, interaction manager or player controller"));
			return true;
		}

		if (!bStarted)
		{
			bStarted = true;
			World->GetGameInstance()->GetSubsystem<UPathfinderMetaSubsystem>()->EditStoryProgress() = FStoryProgress();
			for (TActorIterator<AActor> It(World); It; ++It)
			{
				if (const UDialogueComponent* Found = It->FindComponentByClass<UDialogueComponent>(); Found && (OnlySpeaker.IsNone() || Found->Speaker == OnlySpeaker))
				{
					NPCs.Add(*It);
				}
			}
			Test->TestTrue(Map + TEXT(": has NPCs that talk"), NPCs.Num() > 0);
		}
		if (NPCs.IsEmpty())
		{
			return true;
		}

		AActor* NPC = NPCs[0].Get();
		const UDialogueComponent* Talker = NPC->FindComponentByClass<UDialogueComponent>();
		const FString Name = Map + TEXT(" ") + Talker->Speaker.ToString();
		const float Clock = Frames / 30.f; // not the world's clock: some menus pause the game
		const float Waited = Clock - StepTime;
		auto Next = [&]() { ++Step; StepTime = Clock; return false; };

		switch (Step)
		{
		case 0: // walk up
			Test->TestTrue(Name + TEXT(": has something new"), Talker->HasSomethingNew());
			Player->SetActorLocation(NPC->GetActorLocation() + NPC->GetActorForwardVector() * 170.f + FVector(0.f, 0.f, 20.f), false, nullptr, ETeleportType::TeleportPhysics);
			PC->SetControlRotation((NPC->GetActorLocation() - Player->GetActorLocation()).Rotation() + FRotator(-8.f, 0.f, 0.f));
			return Next();
		case 1:
			if (Waited < 1.2f) { return false; }
			if (Interaction->GetFocusedInteractable() != NPC)
			{
				Test->AddError(Name + TEXT(": can't be interacted with, focus is ") + GetNameSafe(Interaction->GetFocusedInteractable()));
				NPCs.RemoveAt(0);
				Step = 0;
				return false;
			}
			Shot(Name + TEXT("_1_marker"));
			return Next();
		case 2:
			if (Waited < 0.3f) { return false; }
			CountHud(PC);
			HudBefore = HudWidgets;
			Interaction->BeginInteract();
			Interaction->EndInteract();
			Test->TestTrue(Name + TEXT(": talks"), Dialogue->IsTalking());
			Lines = 0;
			return Next();
		case 3: // read every line, pressing E like a player
		{
			UPathfinderDialogueWidget* Screen = FindScreen(World);
			if (!Dialogue->IsTalking())
			{
				Test->TestTrue(Name + TEXT(": more than one line"), Lines > 1);
				for (const TWeakObjectPtr<UUserWidget>& Hud : HudBefore)
				{
					Test->TestTrue(Name + TEXT(": HUD is back"), Hud.IsValid() && Hud->IsVisible());
				}
				return Next();
			}
			if (!Screen || Waited < 0.5f) { return false; }
			if (Lines == 0 && !bChecked)
			{
				bChecked = true;
				Test->TestEqual(Name + TEXT(": HUD is hidden"), CountHud(PC), 0);
				Test->TestTrue(Name + TEXT(": the screen has the keyboard"), Screen->HasUserFocus(PC) || Screen->HasFocusedDescendants());
				Shot(Name + TEXT("_2_typing"));
				return false;
			}
			if (Screen->IsTyping()) { return false; }
			if (LastShotLine != Lines)
			{
				LastShotLine = Lines;
				Shot(FString::Printf(TEXT("%s_3_line%d"), *Name, Lines + 1));
				LineDone = Clock;
				return false;
			}
			if (Clock - LineDone < 0.2f) { return false; }
			++Lines;
			LastShotLine = -1;
			PressE();
			return false;
		}
		case 4: // the NPC's own menu
			if (Waited < 1.f) { return false; }
			Shot(Name + TEXT("_4_menu"));
			return Next();
		case 5:
		case 7:
		{
			if (Waited < 0.3f) { return false; }
			UUserWidget* Menu = FindMenu(World);
			Menu = Menu ? Menu : FindOldMenu(World);
			Test->AddInfo(FString::Printf(TEXT("%s: %s menu is %s, cursor %d"), *Name, Step == 5 ? TEXT("first") : TEXT("second"), *GetNameSafe(Menu), PC->ShouldShowMouseCursor() ? 1 : 0));
			Test->TestTrue(Name + TEXT(": menu opens"), Menu && !Menu->IsA<UPathfinderDialogueWidget>());
			Test->TestTrue(Name + TEXT(": menu shows the cursor"), PC->ShouldShowMouseCursor());
			Test->TestFalse(Name + TEXT(": nothing new any more"), Talker->HasSomethingNew());
			if (UCommonActivatableWidget* Activatable = Cast<UCommonActivatableWidget>(Menu)) { Activatable->DeactivateWidget(); }
			else if (Menu) { Menu->RemoveFromParent(); }
			return Next();
		}
		case 6: // second visit: straight to the menu
			if (Waited < 1.5f) { return false; }
			Test->TestTrue(Name + TEXT(": menu closed"), !FindMenu(World) && !FindOldMenu(World));
			Interaction->BeginInteract();
			Interaction->EndInteract();
			Test->TestFalse(Name + TEXT(": doesn't repeat itself"), Dialogue->IsTalking());
			Next();
			StepTime += 0.7f;
			return false;
		default:
			if (Waited < 1.5f) { return false; }
			Test->AddInfo(FString::Printf(TEXT("TALKED %s: %d lines"), *Name, Lines));
			NPCs.RemoveAt(0);
			Step = 0;
			bChecked = false;
			return NPCs.IsEmpty();
		}
	}

private:
	static UPathfinderPrimaryLayout* FindLayout(UWorld* World)
	{
		TArray<UUserWidget*> Found;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, UPathfinderPrimaryLayout::StaticClass(), true);
		return Found.Num() ? Cast<UPathfinderPrimaryLayout>(Found[0]) : nullptr;
	}
	static UCommonActivatableWidget* FindMenu(UWorld* World)
	{
		if (const UPathfinderPrimaryLayout* Layout = FindLayout(World))
		{
			for (const FGameplayTag& Tag : { PathfinderUITags::Layer_Menu.GetTag(), PathfinderUITags::Layer_GameMenu.GetTag() })
			{
				const UCommonActivatableWidgetContainerBase* Layer = Layout->GetLayer(Tag);
				if (UCommonActivatableWidget* Widget = Layer ? Layer->GetActiveWidget() : nullptr; Widget && Widget->IsActivated())
				{
					return Widget;
				}
			}
		}
		return nullptr;
	}
	/** A menu that is added to the viewport directly (the crafting screen). */
	UUserWidget* FindOldMenu(UWorld* World) const
	{
		TArray<UUserWidget*> Found;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, UUserWidget::StaticClass(), true);
		for (UUserWidget* Widget : Found)
		{
			if (Widget->IsVisible() && !Widget->IsA<UPathfinderPrimaryLayout>() && !HudBefore.Contains(Widget))
			{
				return Widget;
			}
		}
		return nullptr;
	}
	static UPathfinderDialogueWidget* FindScreen(UWorld* World) { return Cast<UPathfinderDialogueWidget>(FindMenu(World)); }

	int32 CountHud(APlayerController* PC)
	{
		Names.Reset();
		HudWidgets.Reset();
		TArray<UUserWidget*> Found;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(PC, Found, UUserWidget::StaticClass(), true);
		int32 Count = 0;
		for (const UUserWidget* Widget : Found)
		{
			if (Widget->IsVisible() && !Widget->IsA<UPathfinderPrimaryLayout>())
			{
				++Count;
				HudWidgets.Add(const_cast<UUserWidget*>(Widget));
				Names += Widget->GetName() + TEXT(" ");
			}
		}
		return Count;
	}
	static void PressE()
	{
		const FKeyEvent Event(EKeys::E, FModifierKeysState(), 0, false, 'E', 'E');
		FSlateApplication::Get().ProcessKeyDownEvent(Event);
		FSlateApplication::Get().ProcessKeyUpEvent(Event);
	}
	static void Shot(const FString& Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("StoryShots") / Name.Replace(TEXT(" "), TEXT("_")) + TEXT(".png"), true, false);
	}

	FAutomationTestBase* Test;
	FString Map, Names;
	FName OnlySpeaker;
	TSet<TWeakObjectPtr<UUserWidget>> HudWidgets, HudBefore;
	TArray<TWeakObjectPtr<AActor>> NPCs;
	int32 Frames = 0, Step = 0, Lines = 0, LastShotLine = -1;
	float StepTime = 0.f, LineDone = 0.f;
	bool bStarted = false, bChecked = false;
};

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FTalkTest, "PathfinderStory.Talk", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

void FTalkTest::GetTests(TArray<FString>& OutNames, TArray<FString>& OutCommands) const
{
	for (const TCHAR* Map : { TEXT("Camp/Camp@Enchantress"), TEXT("Camp/Camp@ClassTrainer"), TEXT("Camp/Camp@Crafter"), TEXT("Stages/Forest_1/Forest_Shop_Claude"), TEXT("Stages/Forest_1/Forest_CaveShop_Claude"), TEXT("Stages/Astoria_3/Astoria_Start") })
	{
		OutNames.Add(FPaths::GetBaseFilename(Map).Replace(TEXT("@"), TEXT("_")));
		OutCommands.Add(Map);
	}
}

bool FTalkTest::RunTest(const FString& Parameters)
{
	FString Map = Parameters, Speaker;
	Parameters.Split(TEXT("@"), &Map, &Speaker);
	EndRunningRun();
	AutomationOpenMap(TEXT("/Game/Levels/") + Map, true);
	ADD_LATENT_AUTOMATION_COMMAND(FTalkToEveryoneCommand(this, FPaths::GetBaseFilename(Map), FName(*Speaker)));
	return true;
}

/** Finds a lore item in a run, dies to an enemy, wakes up at camp and checks who has something to say. Then gives up a run. */
class FDieAndReturnCommand : public IAutomationLatentCommand
{
public:
	explicit FDieAndReturnCommand(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			World = Context.WorldType == EWorldType::Game && Context.World() ? Context.World() : World;
		}
		ACharacter* Player = World ? UGameplayStatics::GetPlayerCharacter(World, 0) : nullptr;
		if (++Frames > 3600)
		{
			Test->AddError(FString::Printf(TEXT("took too long (step %d, map %s)"), Step, *GetNameSafe(World)));
			return true;
		}
		if (!Player || !World->HasBegunPlay() || World->GetTimeSeconds() < 3.0)
		{
			return false;
		}

		const UGameInstance* GI = World->GetGameInstance();
		UPathfinderMetaSubsystem* Meta = GI->GetSubsystem<UPathfinderMetaSubsystem>();
		UDialogueSubsystem* Dialogue = GI->GetSubsystem<UDialogueSubsystem>();
		ULoreSubsystem* Lore = GI->GetSubsystem<ULoreSubsystem>();
		const bool bInRun = GI->GetSubsystem<URoomFlowSubsystem>()->IsRunActive();
		const FRunHistory& Runs = Meta->GetRunHistory();
		UHealthComponent* Health = UHealthComponent::FindHealthComponent(Player);

		switch (Step)
		{
		case 0: // in the Forest
		{
			if (!bInRun) { return false; }
			FStoryProgress& Story = Meta->EditStoryProgress();
			Story.HeardConversations = { { TEXT("Enchantress_Intro"), 0 }, { TEXT("Crafter_Intro"), 0 } };
			Story.FoundLore.Reset();
			Dialogue->ForgetVisits();
			Before = Runs;
			Test->TestTrue(TEXT("the run is being counted"), Runs.RunsStarted > 0 && Runs.StageInProgress == 1);
			Test->TestTrue(TEXT("lore item is new"), Lore->GrantLoreItem(TEXT("Lore_Test")));
			Test->TestFalse(TEXT("only once"), Lore->GrantLoreItem(TEXT("Lore_Test")));
			Test->TestTrue(TEXT("no lore news during the run"), Dialogue->FindConversation(TEXT("Enchantress"), false) != TEXT("Enchantress_Lore_Test"));

			UClass* EnemyClass = LoadClass<AEnemyCharacterBase>(nullptr, TEXT("/Game/Characters/Enemies/Forest/BP_Enemy_Melee.BP_Enemy_Melee_C"));
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Killer = World->SpawnActor<AActor>(EnemyClass, Player->GetActorLocation() + FVector(400.f, 0.f, 50.f), FRotator::ZeroRotator, Params);
			++Step;
			return false;
		}
		case 1:
		{
			FDamageInfo Hit;
			Hit.Amount = 1000000.f;
			Hit.Instigator = Killer.Get();
			float Dealt = 0.f;
			Health->TakeDamage(Hit, Dealt);
			Step += Health->IsDead() ? 1 : 0;
			return false;
		}
		case 2: // the run-end screen, then back at camp
			if (URunSummarySubsystem::Get(World)->IsScreenOpen())
			{
				TArray<UUserWidget*> Found;
				UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, UPathfinderRunSummaryWidget::StaticClass(), false);
				if (Found.Num()) { Cast<UPathfinderRunSummaryWidget>(Found[0])->Continue(); }
				return false;
			}
			if (bInRun || World->GetMapName() != TEXT("Camp")) { return false; }
			Test->TestEqual(TEXT("one more death"), Runs.Deaths, Before.Deaths + 1);
			Test->TestTrue(TEXT("died in stage 1"), Runs.LastResult == ERunResult::Died && Runs.LastStageNumber == 1 && Runs.StageInProgress == 0);
			Test->AddInfo(FString::Printf(TEXT("KILLED BY '%s' (%s)"), *Runs.LastKillerName, *Runs.LastKillerId.ToString()));
			Test->TestTrue(TEXT("knows the killer"), !Runs.LastKillerId.IsNone() && !Runs.LastKillerName.IsEmpty());
			Test->TestEqual(TEXT("reacts to the lore item first"), Dialogue->FindConversation(TEXT("Enchantress"), false), FName(TEXT("Enchantress_Lore_Test")));
			Test->TestEqual(TEXT("reacts to the death"), Dialogue->FindConversation(TEXT("Crafter"), false), FName(TEXT("Crafter_Died")));
			Test->TestTrue(TEXT("lore conversation starts"), Dialogue->StartConversation(TEXT("Enchantress_Lore_Test"), Cast<APlayerController>(Player->GetController())));
			++Step;
			return false;
		case 3:
		{
			TArray<UUserWidget*> Found;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, UPathfinderDialogueWidget::StaticClass(), false);
			if (Found.IsEmpty()) { return false; }
			Cast<UPathfinderDialogueWidget>(Found[0])->Skip();
			Test->TestFalse(TEXT("skipping closes it"), Dialogue->IsTalking());
			Test->TestFalse(TEXT("one new conversation per visit"), Dialogue->HasNewConversation(TEXT("Enchantress")));
			SaveFrame = Frames;
			++Step;
			return false;
		}
		case 4: // the save file has it all
		{
			if (Frames - SaveFrame < 75) { return false; }
			const UPathfinderMetaSave* Save = Cast<UPathfinderMetaSave>(UGameplayStatics::LoadGameFromSlot(Meta->GetSaveSlotName(), 0));
			Test->TestTrue(TEXT("saved"), Save && Save->SaveVersion == 5 && Save->Story.Runs.Deaths == Runs.Deaths && Save->Story.FoundLore.Contains(TEXT("Lore_Test"))
				&& Save->Story.HeardConversations.Contains(TEXT("Enchantress_Lore_Test")));
			Meta->EditStoryProgress().HeardConversations.Remove(TEXT("Enchantress_Lore_Test"));
			UGameplayStatics::OpenLevel(World, TEXT("/Game/Levels/Stages/Forest_1/Forest_ClaudeTest2"));
			++Step;
			return false;
		}
		case 5: // a second run, given up from the pause menu (that kills the player without a killer)
			if (!bInRun) { return false; }
			Test->TestEqual(TEXT("second run counted"), Runs.RunsStarted, Before.RunsStarted + 1);
			Health->Kill(nullptr);
			++Step;
			return false;
		default:
			if (bInRun || World->GetMapName() != TEXT("Camp")) { return false; }
			Test->TestTrue(TEXT("giving up isn't a death"), Runs.LastResult == ERunResult::Abandoned && Runs.Deaths == Before.Deaths + 1);
			Test->TestTrue(TEXT("old lore is no news any more"), Dialogue->FindConversation(TEXT("Enchantress"), false) != TEXT("Enchantress_Lore_Test"));
			Test->TestTrue(TEXT("but it is kept"), Lore->HasLoreItem(TEXT("Lore_Test")));
			Test->AddInfo(TEXT("RETURNED: all steps done"));
			return true;
		}
	}

private:
	FAutomationTestBase* Test;
	int32 Frames = 0, Step = 0, SaveFrame = 0;
	FRunHistory Before;
	TWeakObjectPtr<AActor> Killer;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDieAndReturnTest, "PathfinderStory.DieAndReturn", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FDieAndReturnTest::RunTest(const FString& Parameters)
{
	EndRunningRun();
	AutomationOpenMap(TEXT("/Game/Levels/Stages/Forest_1/Forest_ClaudeTest2"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FDieAndReturnCommand(this));
	return true;
}

/** The dialogue screen itself: a long line wraps without words jumping, a click continues, Escape skips. */
class FScreenCommand : public IAutomationLatentCommand
{
public:
	explicit FScreenCommand(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			World = Context.WorldType == EWorldType::Game && Context.World() ? Context.World() : World;
		}
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		if (!PC || !PC->GetPawn() || World->GetTimeSeconds() < 3.0)
		{
			return false;
		}
		UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(World);
		if (++Frame == 1)
		{
			Test->TestTrue(TEXT("starts"), Dialogue->StartConversation(TEXT("Enchantress_Intro"), PC));
			TArray<UUserWidget*> Found;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, UPathfinderDialogueWidget::StaticClass(), false);
			Screen = Found.Num() ? Cast<UPathfinderDialogueWidget>(Found[0]) : nullptr;
			FDialogueConversationRow Long;
			Long.NPC = TEXT("Enchantress");
			FDialogueLine Line;
			Line.Text = INVTEXT("This is a much longer line than usual, long enough to need two or three rows in the box, so it shows whether words stay where they are while the text is still being typed.");
			Long.Lines = { Line, Line, Line };
			if (Screen.IsValid()) { Screen->Play(Long); }
		}
		if (!Screen.IsValid())
		{
			Test->AddError(TEXT("no dialogue screen"));
			return true;
		}
		// The text types in real time, but this test may run faster than that: wait for the clock.
		if (Frame == 1)
		{
			Start = FPlatformTime::Seconds();
		}
		static const double ShotTimes[] = { 1.8, 2.1, 5.0 };
		if (Shots < 3)
		{
			Frame = 2;
			if (FPlatformTime::Seconds() - Start < ShotTimes[Shots]) { return false; }
			++Shots;
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("StoryShots/Long_%d.png"), Shots), true, false);
			return false;
		}
		if (Frame == 10)
		{
			Test->TestFalse(TEXT("line is complete"), Screen->IsTyping());
			const FGeometry& Geometry = Screen->GetCachedGeometry();
			const FVector2D Center = Geometry.LocalToAbsolute(Geometry.GetLocalSize() * 0.5);
			TSharedPtr<SWidget> Slate = Screen->GetCachedWidget();
			TSet<FKey> Buttons = { EKeys::LeftMouseButton };
			const FPointerEvent Click(0, 0, Center, Center, Buttons, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
			Slate->OnMouseButtonDown(Geometry, Click);
			Test->TestTrue(TEXT("a click starts the next line"), Screen->IsTyping());
			Slate->OnMouseButtonDoubleClick(Geometry, Click);
			Test->TestFalse(TEXT("a fast second click completes it"), Screen->IsTyping());
			Test->TestTrue(TEXT("still talking"), Dialogue->IsTalking());
		}
		if (Frame == 20)
		{
			const FKeyEvent Escape(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
			FSlateApplication::Get().ProcessKeyDownEvent(Escape);
			FSlateApplication::Get().ProcessKeyUpEvent(Escape);
		}
		if (Frame == 40)
		{
			Test->TestFalse(TEXT("Escape skips the conversation"), Dialogue->IsTalking());
			return true;
		}
		return false;
	}

private:
	FAutomationTestBase* Test;
	TWeakObjectPtr<UPathfinderDialogueWidget> Screen;
	int32 Frame = 0, Shots = 0;
	double Start = 0.0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDialogueScreenTest, "PathfinderStory.Screen", EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FDialogueScreenTest::RunTest(const FString& Parameters)
{
	EndRunningRun();
	AutomationOpenMap(TEXT("/Game/Levels/Camp/Camp"), true);
	ADD_LATENT_AUTOMATION_COMMAND(FScreenCommand(this));
	return true;
}

#endif
