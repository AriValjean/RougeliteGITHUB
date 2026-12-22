// DialogueSubsystem.h
// Runs NPC conversations: picks the one that fits (DialogueRules), shows it (PathfinderDialogueWidget) and remembers it.
// NPCs don't call this directly: add a Dialogue component to them.
//
// Testing (console):
//   Dialogue.List [NPC]                              what each NPC would say now, and which conversations are possible
//   Dialogue.Play <conversation>                     plays one, whatever its conditions
//   Dialogue.Reset                                   forgets every conversation heard
//   Dialogue.SetLastRun <Died|Won|Abandoned> [enemy ID] [stage]   pretends a run just ended like that
//   Lore.Give <lore item>, Lore.Reset

#pragma once

#include "CoreMinimal.h"
#include "Story/DialogueRules.h"
#include "Components/SlateWrapperTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DialogueSubsystem.generated.h"

class APlayerController;
class UDataTable;
class UPathfinderDialogueWidget;
class UPathfinderMetaSubsystem;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDialogueEvent, FName, ConversationId, FName, NPC);

UCLASS()
class PATHFINDEROTHEREARTH_API UDialogueSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	static UDialogueSubsystem* Get(const UObject* WorldContext);

	/** What this NPC would say now: something new, else small talk if allowed, else None. */
	UFUNCTION(BlueprintCallable, Category = "Dialogue")
	FName FindConversation(FName NPC, bool bAllowSmallTalk);

	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool HasNewConversation(FName NPC) const;

	UFUNCTION(BlueprintPure, Category = "Dialogue")
	bool IsTalking() const;

	/** Shows a conversation. OnDone runs after it closed. False (and OnDone never runs) if it can't be shown. */
	bool StartConversation(FName ConversationId, APlayerController* Player, FSimpleDelegate OnDone = FSimpleDelegate());

	/** The dialogue screen calls this when it closes. */
	void HandleScreenClosed();

	/** Fills in {Class}, {Runs}, {Deaths}, {Wins} and {Killer}. */
	FText FormatLine(const FText& Text) const;

	/** Name, title and portrait. Missing rows give the ID as the name. */
	FDialogueSpeakerRow GetSpeaker(FName SpeakerId) const;

	void LogConversations(FName OnlyNPC) const;

	/** Every NPC may start a new conversation again in this level (Dialogue.Reset). */
	void ForgetVisits() { TalkedIn.Reset(); }

	UPROPERTY(BlueprintAssignable, Category = "Dialogue")
	FOnDialogueEvent OnConversationStarted;

	UPROPERTY(BlueprintAssignable, Category = "Dialogue")
	FOnDialogueEvent OnConversationEnded;

private:
	UPathfinderMetaSubsystem* GetMeta() const;
	TArray<FDialogueCandidate> GetCandidates() const;
	FConversationContext MakeContext(FName NPC = NAME_None) const;
	void HideOtherScreens(const UUserWidget* Layout);

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> ConversationTable;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> SpeakerTable;

	TWeakObjectPtr<UPathfinderDialogueWidget> Screen;
	FName ActiveConversation;
	FName ActiveNPC;
	FSimpleDelegate ActiveOnDone;

	/** HUD widgets hidden during the conversation, with the visibility to give back. */
	TArray<TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>> HiddenScreens;

	/** The level each NPC last had a new conversation in (see bTalkedThisVisit). */
	TMap<FName, TWeakObjectPtr<UWorld>> TalkedIn;

	TMap<FName, FName> LastSmallTalk;
	FRandomStream Stream;
};
