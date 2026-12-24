// DialogueSubsystem.cpp

#include "Story/DialogueSubsystem.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Classes/ClassNameLibrary.h"
#include "Classes/OriginSubsystem.h"
#include "Core/PathfinderRunSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Items/WeaponManagerComponent.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "Story/DialogueWidget.h"
#include "Story/StorySettings.h"
#include "TimerManager.h"
#include "UI/PathfinderPrimaryLayout.h"
#include "UI/PathfinderUISubsystem.h"
#include "UI/PathfinderUITypes.h"

#define LOCTEXT_NAMESPACE "PathfinderDialogue"

DEFINE_LOG_CATEGORY_STATIC(LogDialogue, Log, All);

void UDialogueSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UPathfinderMetaSubsystem>();
	Super::Initialize(Collection);

	const UPathfinderStorySettings* Settings = UPathfinderStorySettings::Get();
	ConversationTable = Settings->ConversationTable.LoadSynchronous();
	SpeakerTable = Settings->SpeakerTable.LoadSynchronous();
	if (!ConversationTable || !SpeakerTable)
	{
		UE_LOG(LogDialogue, Warning, TEXT("Set Conversation Table and Speaker Table in Project Settings > Game > Story."));
	}
	Stream.GenerateNewSeed();
}

UDialogueSubsystem* UDialogueSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UDialogueSubsystem>() : nullptr;
}

UPathfinderMetaSubsystem* UDialogueSubsystem::GetMeta() const
{
	return GetGameInstance()->GetSubsystem<UPathfinderMetaSubsystem>();
}

// ---------------------------------------------------------------- Picking

TArray<FDialogueCandidate> UDialogueSubsystem::GetCandidates() const
{
	// Built when needed (not cached), so changes to the table while playing in the editor just work.
	TArray<FDialogueCandidate> Candidates;
	if (ConversationTable && ConversationTable->GetRowStruct() && ConversationTable->GetRowStruct()->IsChildOf(FDialogueConversationRow::StaticStruct()))
	{
		for (const TPair<FName, uint8*>& Row : ConversationTable->GetRowMap())
		{
			Candidates.Add({ Row.Key, reinterpret_cast<const FDialogueConversationRow*>(Row.Value) });
		}
	}
	return Candidates;
}

FConversationContext UDialogueSubsystem::MakeContext(FName NPC) const
{
	FConversationContext Context;
	const TWeakObjectPtr<UWorld>* Talked = TalkedIn.Find(NPC);
	Context.bTalkedThisVisit = Talked && Talked->IsValid() && Talked->Get() == GetGameInstance()->GetWorld();
	if (const UPathfinderMetaSubsystem* Meta = GetMeta())
	{
		Context.Story = Meta->GetStoryProgress();
		Context.EnemyDefeats = Meta->GetAllDefeats();
	}

	const UGameInstance* GI = GetGameInstance();
	if (const URoomFlowSubsystem* RoomFlow = GI->GetSubsystem<URoomFlowSubsystem>())
	{
		Context.bInRun = RoomFlow->IsRunActive();
		Context.StageId = RoomFlow->GetCurrentStageId();
	}

	const APlayerController* Player = GI->GetFirstLocalPlayerController();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (const UWeaponManagerComponent* Weapons = Pawn ? Pawn->FindComponentByClass<UWeaponManagerComponent>() : nullptr)
	{
		Context.Class = Weapons->GetCurrentClass();
	}
	else if (const UPathfinderRunSubsystem* Run = GI->GetSubsystem<UPathfinderRunSubsystem>())
	{
		Context.Class = Run->WeaponSave.CurrentClass;
	}
	return Context;
}

FName UDialogueSubsystem::FindConversation(FName NPC, bool bAllowSmallTalk)
{
	const TArray<FDialogueCandidate> Candidates = GetCandidates();
	const FConversationContext Context = MakeContext(NPC);
	FName Picked = DialogueRules::PickNew(Candidates, Context, NPC);
	if (Picked.IsNone() && bAllowSmallTalk)
	{
		Picked = DialogueRules::PickSmallTalk(Candidates, Context, NPC, LastSmallTalk.FindRef(NPC), Stream);
		LastSmallTalk.Add(NPC, Picked);
	}
	return Picked;
}

bool UDialogueSubsystem::HasNewConversation(FName NPC) const
{
	return !NPC.IsNone() && !DialogueRules::PickNew(GetCandidates(), MakeContext(NPC), NPC).IsNone();
}

// ---------------------------------------------------------------- Playing

bool UDialogueSubsystem::IsTalking() const
{
	return !ActiveConversation.IsNone() && Screen.IsValid() && Screen->GetWorld() == GetGameInstance()->GetWorld();
}

bool UDialogueSubsystem::StartConversation(FName ConversationId, APlayerController* Player, FSimpleDelegate OnDone)
{
	const FDialogueConversationRow* Row = ConversationTable ? ConversationTable->FindRow<FDialogueConversationRow>(ConversationId, TEXT("StartConversation"), false) : nullptr;
	if (!Row || Row->Lines.IsEmpty())
	{
		UE_LOG(LogDialogue, Warning, TEXT("Conversation '%s' is missing or has no lines."), *ConversationId.ToString());
		return false;
	}
	if (IsTalking())
	{
		return false;
	}

	const ULocalPlayer* LocalPlayer = Player ? Player->GetLocalPlayer() : nullptr;
	UPathfinderUISubsystem* UI = LocalPlayer ? LocalPlayer->GetSubsystem<UPathfinderUISubsystem>() : nullptr;
	if (!UI)
	{
		return false;
	}

	TSubclassOf<UPathfinderDialogueWidget> ScreenClass = UPathfinderStorySettings::Get()->DialogueWidgetClass.LoadSynchronous();
	if (!ScreenClass)
	{
		ScreenClass = UPathfinderDialogueWidget::StaticClass();
	}

	const UPathfinderPrimaryLayout* Layout = UI->InitializeLayout(Player);
	UPathfinderDialogueWidget* Widget = Layout ? Cast<UPathfinderDialogueWidget>(UI->PushWidgetToLayer(PathfinderUITags::Layer_GameMenu, ScreenClass)) : nullptr;
	if (!Widget)
	{
		UE_LOG(LogDialogue, Warning, TEXT("Conversation '%s': the dialogue screen could not be opened."), *ConversationId.ToString());
		return false;
	}

	Screen = Widget;
	ActiveConversation = ConversationId;
	ActiveNPC = Row->NPC;
	ActiveOnDone = MoveTemp(OnDone);
	HideOtherScreens(Layout);
	Widget->Play(*Row);

	UE_LOG(LogDialogue, Log, TEXT("%s: conversation '%s'."), *ActiveNPC.ToString(), *ConversationId.ToString());
	OnConversationStarted.Broadcast(ActiveConversation, ActiveNPC);
	return true;
}

void UDialogueSubsystem::HideOtherScreens(const UUserWidget* Layout)
{
	// The HUD shares the bottom of the screen with the dialogue box.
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

void UDialogueSubsystem::HandleScreenClosed()
{
	if (ActiveConversation.IsNone())
	{
		return;
	}

	for (const TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>& Hidden : HiddenScreens)
	{
		if (UUserWidget* Widget = Hidden.Key.Get())
		{
			Widget->SetVisibility(Hidden.Value);
		}
	}
	HiddenScreens.Reset();

	const FName Conversation = ActiveConversation;
	const FName NPC = ActiveNPC;
	FSimpleDelegate OnDone = MoveTemp(ActiveOnDone);
	ActiveConversation = NAME_None;
	ActiveNPC = NAME_None;
	ActiveOnDone.Unbind();
	Screen.Reset();

	const FDialogueConversationRow* Row = ConversationTable ? ConversationTable->FindRow<FDialogueConversationRow>(Conversation, TEXT("HandleScreenClosed"), false) : nullptr;
	if (Row && Row->Repeat != EDialogueRepeat::SmallTalk)
	{
		TalkedIn.Add(NPC, GetGameInstance()->GetWorld());
	}

	// Skipping counts as heard, so a skipped conversation doesn't come back every time.
	if (UPathfinderMetaSubsystem* Meta = GetMeta())
	{
		FStoryProgress& Story = Meta->EditStoryProgress();
		Story.HeardConversations.Add(Conversation, Story.Runs.RunsStarted);
		++Story.TimesTalked.FindOrAdd(NPC);
	}

	OnConversationEnded.Broadcast(Conversation, NPC);

	// Next frame: the dialogue screen has fully given up input by then, so the NPC's menu can take it.
	if (UWorld* World = GetGameInstance()->GetWorld(); World && OnDone.IsBound())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateLambda([OnDone]() { OnDone.ExecuteIfBound(); }));
	}
}

FText UDialogueSubsystem::FormatLine(const FText& Text) const
{
	const FConversationContext Context = MakeContext();
	const FRunHistory& Runs = Context.Story.Runs;
	FFormatNamedArguments Args;
	Args.Add(TEXT("Class"), UPathfinderClassNameLibrary::GetClassDisplayName(Context.Class));
	const UOriginSubsystem* Origins = GetGameInstance()->GetSubsystem<UOriginSubsystem>();
	Args.Add(TEXT("Origin"), Origins ? Origins->GetCurrentOriginDisplayName() : FText::GetEmpty());
	Args.Add(TEXT("Runs"), Runs.RunsStarted);
	Args.Add(TEXT("Deaths"), Runs.Deaths);
	Args.Add(TEXT("Wins"), Runs.Wins);
	Args.Add(TEXT("Killer"), Runs.LastKillerName.IsEmpty() ? LOCTEXT("UnknownKiller", "something out there") : FText::FromString(Runs.LastKillerName));
	return FText::Format(Text, Args);
}

FDialogueSpeakerRow UDialogueSubsystem::GetSpeaker(FName SpeakerId) const
{
	if (const FDialogueSpeakerRow* Row = SpeakerTable ? SpeakerTable->FindRow<FDialogueSpeakerRow>(SpeakerId, TEXT("GetSpeaker"), false) : nullptr)
	{
		return *Row;
	}
	UE_LOG(LogDialogue, Warning, TEXT("'%s' is not a row in DT_DialogueSpeakersCPP."), *SpeakerId.ToString());
	FDialogueSpeakerRow Missing;
	Missing.DisplayName = FText::FromName(SpeakerId);
	return Missing;
}

void UDialogueSubsystem::LogConversations(FName OnlyNPC) const
{
	const TArray<FDialogueCandidate> Candidates = GetCandidates();
	const FConversationContext Context = MakeContext();
	const FRunHistory& Runs = Context.Story.Runs;
	UE_LOG(LogDialogue, Display, TEXT("Runs %d, deaths %d, wins %d. Latest: %s in stage %d%s. Lore found: %d."), Runs.RunsStarted, Runs.Deaths, Runs.Wins,
		*StaticEnum<ERunResult>()->GetNameStringByValue(static_cast<int64>(Runs.LastResult)), Runs.LastStageNumber,
		Runs.LastKillerId.IsNone() ? TEXT("") : *FString::Printf(TEXT(", killed by %s"), *Runs.LastKillerId.ToString()), Context.Story.FoundLore.Num());

	TSet<FName> NPCs;
	for (const FDialogueCandidate& Candidate : Candidates)
	{
		if (OnlyNPC.IsNone() || Candidate.Row->NPC == OnlyNPC)
		{
			NPCs.Add(Candidate.Row->NPC);
		}
	}
	for (const FName& NPC : NPCs)
	{
		const FName Next = DialogueRules::PickNew(Candidates, MakeContext(NPC), NPC);
		UE_LOG(LogDialogue, Display, TEXT("%s: %s"), *NPC.ToString(), Next.IsNone() ? TEXT("nothing new (this visit)") : *FString::Printf(TEXT("next is '%s'"), *Next.ToString()));
		for (const FDialogueCandidate& Candidate : Candidates)
		{
			if (Candidate.Row->NPC == NPC)
			{
				UE_LOG(LogDialogue, Display, TEXT("    %s %s (priority %d%s)"), DialogueRules::CanPlay(Candidate, Context, NPC) ? TEXT("[can play]") : TEXT("[   no   ]"),
					*Candidate.Id.ToString(), Candidate.Row->Priority, Context.Story.HeardConversations.Contains(Candidate.Id) ? TEXT(", heard") : TEXT(""));
			}
		}
	}
}

// ---------------------------------------------------------------- Console commands

namespace
{
	UPathfinderMetaSubsystem* GetMetaFrom(const UWorld* World)
	{
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr;
	}
}

static FAutoConsoleCommandWithWorldAndArgs GDialogueListCommand(TEXT("Dialogue.List"),
	TEXT("Dialogue.List [NPC] - what each NPC would say now, and which conversations are possible."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (const UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(World))
		{
			Dialogue->LogConversations(Args.Num() > 0 ? FName(*Args[0]) : NAME_None);
		}
	}), ECVF_Cheat);

static FAutoConsoleCommandWithWorldAndArgs GDialoguePlayCommand(TEXT("Dialogue.Play"),
	TEXT("Dialogue.Play <conversation> - plays a row of DT_DialogueCPP, whatever its conditions."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(World); Dialogue && Args.Num() > 0)
		{
			Dialogue->StartConversation(FName(*Args[0]), World->GetFirstPlayerController());
		}
	}), ECVF_Cheat);

static FAutoConsoleCommandWithWorld GDialogueResetCommand(TEXT("Dialogue.Reset"),
	TEXT("Forgets every conversation heard, so all of them can play again."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (UPathfinderMetaSubsystem* Meta = GetMetaFrom(World))
		{
			FStoryProgress& Story = Meta->EditStoryProgress();
			Story.HeardConversations.Reset();
			Story.TimesTalked.Reset();
			UDialogueSubsystem::Get(World)->ForgetVisits();
			UE_LOG(LogDialogue, Display, TEXT("Dialogue.Reset: no conversation has been heard now."));
		}
	}), ECVF_Cheat);

static FAutoConsoleCommandWithWorldAndArgs GDialogueLastRunCommand(TEXT("Dialogue.SetLastRun"),
	TEXT("Dialogue.SetLastRun <Died|Won|Abandoned> [enemy ID] [stage] - pretends a run just ended like that. Use it at camp."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UPathfinderMetaSubsystem* Meta = GetMetaFrom(World);
		const int64 Result = Args.Num() > 0 ? StaticEnum<ERunResult>()->GetValueByNameString(Args[0]) : INDEX_NONE;
		if (!Meta || Meta->IsRunActive() || Result <= 0)
		{
			UE_LOG(LogDialogue, Warning, TEXT("Dialogue.SetLastRun <Died|Won|Abandoned> [enemy ID] [stage]. Only works at camp."));
			return;
		}
		Meta->RecordRunStarted(Args.Num() > 2 ? FCString::Atoi(*Args[2]) : 1);
		Meta->RecordRunEnded(static_cast<ERunResult>(Result), Args.Num() > 1 ? FName(*Args[1]) : NAME_None, Args.Num() > 1 ? Args[1] : FString());
	}), ECVF_Cheat);

#undef LOCTEXT_NAMESPACE
