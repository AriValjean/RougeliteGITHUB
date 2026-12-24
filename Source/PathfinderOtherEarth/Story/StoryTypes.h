// StoryTypes.h
// Data types for NPC conversations and lore items, plus everything the game remembers about them (saved for good).
//
//   DT_DialogueCPP          row struct DialogueConversationRow : one conversation. Row name = conversation ID.
//   DT_DialogueSpeakersCPP  row struct DialogueSpeakerRow      : one person. Row name = speaker ID. "Player" is the player.
//   DT_LoreItemsCPP         row struct LoreItemRow             : one lore item. Row name = lore ID.
//
// Row names are saved, so don't rename a row once players may have it in their save.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "StoryTypes.generated.h"

class USoundBase;
class UTexture2D;

// ---------------------------------------------------------------- What the game remembers

/** How a run ended. New values go at the END (saves store the number). */
UENUM(BlueprintType)
enum class ERunResult : uint8
{
	None      UMETA(DisplayName = "No Run Yet"),
	Died      UMETA(DisplayName = "Died"),
	Won       UMETA(DisplayName = "Won"),
	Abandoned UMETA(DisplayName = "Abandoned")
};

/** Totals over all runs, and what happened in the latest one. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FRunHistory
{
	GENERATED_BODY()

	/** Also the number of the current (or latest) run: the first run is 1. */
	UPROPERTY(BlueprintReadOnly, Category = "Run History")
	int32 RunsStarted = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Run History")
	int32 Deaths = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Run History")
	int32 Wins = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Run History")
	ERunResult LastResult = ERunResult::None;

	/** Stage the latest finished run ended in (Forest = 1). */
	UPROPERTY(BlueprintReadOnly, Category = "Run History")
	int32 LastStageNumber = 0;

	/** Enemy ID that killed the player in the latest finished run. None if the player didn't die to an enemy. */
	UPROPERTY(BlueprintReadOnly, Category = "Run History")
	FName LastKillerId;

	/** That enemy the way a sentence would name it: "a Slime", but "Gororan" for elites and bosses. */
	UPROPERTY(BlueprintReadOnly, Category = "Run History")
	FString LastKillerName;

	/** Stage of the run going on now, 0 = no run. Still set after loading = the game was closed during a run. */
	UPROPERTY()
	int32 StageInProgress = 0;
};

/** Everything about the story that is kept in the save file. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FStoryProgress
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Story")
	FRunHistory Runs;

	/** Conversation ID -> number of the run it was last heard in. */
	UPROPERTY(BlueprintReadOnly, Category = "Story")
	TMap<FName, int32> HeardConversations;

	/** Speaker ID -> conversations heard from them. */
	UPROPERTY(BlueprintReadOnly, Category = "Story")
	TMap<FName, int32> TimesTalked;

	/** Lore ID -> number of the run it was found in. */
	UPROPERTY(BlueprintReadOnly, Category = "Story")
	TMap<FName, int32> FoundLore;

	/** Starseed origin of the current life: a row in DT_OriginsCPP. Only the Origin Subsystem changes it. */
	UPROPERTY(BlueprintReadOnly, Category = "Story")
	FName CurrentOrigin;

	/** The life Current Origin was picked for. 0 = never picked. */
	UPROPERTY()
	int32 OriginLife = 0;
};

// ---------------------------------------------------------------- Conversations

/** Who says a line. The player's portrait is always on the left, everyone else's on the right. */
UENUM(BlueprintType)
enum class EDialogueSpeaker : uint8
{
	NPC    UMETA(DisplayName = "NPC"),
	Player UMETA(DisplayName = "Player")
};

/** How often a conversation may play. New values go at the END. */
UENUM(BlueprintType)
enum class EDialogueRepeat : uint8
{
	Once       UMETA(DisplayName = "Once Ever"),
	OncePerRun UMETA(DisplayName = "Once Per Run"),
	SmallTalk  UMETA(DisplayName = "Small Talk") // repeats; only NPCs with Small Talk When Nothing New use it
};

/** One thing that must be true. New values go at the END. */
UENUM(BlueprintType, meta = (ScriptName = "DialogueConditionType"))
enum class EDialogueCondition : uint8
{
	AtCamp              UMETA(DisplayName = "At Camp"),
	InRun               UMETA(DisplayName = "In A Run"),
	RunsStarted         UMETA(DisplayName = "Runs Started (at least Value)"),
	Deaths              UMETA(DisplayName = "Deaths (at least Value)"),
	Wins                UMETA(DisplayName = "Wins (at least Value)"),
	LastRunDied         UMETA(DisplayName = "Last Run: Died"),
	LastRunWon          UMETA(DisplayName = "Last Run: Won"),
	LastRunAbandoned    UMETA(DisplayName = "Last Run: Abandoned"),
	LastRunStage        UMETA(DisplayName = "Last Run: Reached Stage (at least Value)"),
	LastRunKilledBy     UMETA(DisplayName = "Last Run: Killed By (Id = enemy ID, or None = any enemy)"),
	EnemyDefeated       UMETA(DisplayName = "Elite Or Boss Defeated (Id = enemy ID, at least Value)"),
	ClassIs             UMETA(DisplayName = "Class Is (Id = Rogue, Ranger, Wizard, Warrior)"),
	StageIs             UMETA(DisplayName = "Stage Is (Id = row in DT_StagesCPP)"),
	TimesTalked         UMETA(DisplayName = "Times Talked To This NPC (at least Value)"),
	ConversationHeard   UMETA(DisplayName = "Conversation Heard (Id = row in DT_DialogueCPP)"),
	LoreFound           UMETA(DisplayName = "Lore Item Found (Id = row in DT_LoreItemsCPP)"),
	LoreFoundLatestRun  UMETA(DisplayName = "Lore Item Found In Latest Run (Id, or None = any)"),
	LoreFoundTotal      UMETA(DisplayName = "Lore Items Found (at least Value)"),
	OriginIs            UMETA(DisplayName = "Origin Is (Id = row in DT_OriginsCPP)")
};

USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FDialogueCondition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Condition")
	EDialogueCondition Type = EDialogueCondition::AtCamp;

	/** Tick to flip it: "not at camp", "never defeated", "lore item not found". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Condition")
	bool bNot = false;

	/** Only for conditions that mention an Id. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Condition")
	FName Id;

	/** Only for conditions that mention a Value. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Condition", meta = (ClampMin = "1"))
	int32 Value = 1;
};

USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FDialogueLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	EDialogueSpeaker Speaker = EDialogueSpeaker::NPC;

	/** Can use {Class}, {Origin}, {Runs}, {Deaths}, {Wins} and {Killer} (what killed the player in the latest run). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line", meta = (MultiLine = true))
	FText Text;

	/** Optional: another picture for this line only (e.g. angry). Empty = the speaker's normal portrait. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	TSoftObjectPtr<UTexture2D> Portrait;

	/** Optional sound played when the line starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Line")
	TSoftObjectPtr<USoundBase> Voice;
};

/** One conversation. The player only listens: there are never choices. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FDialogueConversationRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Who has this conversation: a row in DT_DialogueSpeakersCPP. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conversation")
	FName NPC;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conversation")
	EDialogueRepeat Repeat = EDialogueRepeat::Once;

	/** If several conversations fit, the highest number plays. Same number = the one higher up in the table. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conversation")
	int32 Priority = 0;

	/** All of these must be true. Empty = always fits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conversation")
	TArray<FDialogueCondition> Conditions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conversation")
	TArray<FDialogueLine> Lines;
};

USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FDialogueSpeakerRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Speaker")
	FText DisplayName;

	/** Optional small line next to the name, e.g. "Keeper of the Camp". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Speaker")
	FText Title;

	/** Empty = a plain card with the first letter of the name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Speaker")
	TSoftObjectPtr<UTexture2D> Portrait;
};

// ---------------------------------------------------------------- Lore items

USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FLoreItemRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lore")
	FText DisplayName;

	/** What the player reads. Short: about five seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lore", meta = (MultiLine = true))
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lore")
	TSoftObjectPtr<UTexture2D> Icon;

	/** Order in the collection menu (low = first). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lore")
	int32 SortOrder = 0;
};
