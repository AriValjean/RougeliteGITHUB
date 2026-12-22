// DialogueRules.h
// Decides which conversation an NPC has. Plain C++ with no world or assets, so it can be tested on its own
// (Tests/StoryTests.cpp).

#pragma once

#include "CoreMinimal.h"
#include "Items/PathfinderTypes.h"
#include "Story/StoryTypes.h"

/** Everything a condition can look at. */
struct FConversationContext
{
	FStoryProgress Story;
	TMap<FName, int32> EnemyDefeats;
	bool bInRun = false;
	FName StageId;
	ECharacterClass Class = ECharacterClass::None;

	/** The NPC already had a new conversation since this level opened. They keep the next one for another visit, so their
	 *  menu is never far away. Only news about lore items from this run doesn't wait: next time it would be too late. */
	bool bTalkedThisVisit = false;
};

struct FDialogueCandidate
{
	FName Id;
	const FDialogueConversationRow* Row = nullptr;
};

namespace DialogueRules
{
	PATHFINDEROTHEREARTH_API bool IsMet(const FDialogueCondition& Condition, const FConversationContext& Context, FName NPC);

	/** True if this conversation may play now: all conditions are met and it isn't used up. */
	PATHFINDEROTHEREARTH_API bool CanPlay(const FDialogueCandidate& Candidate, const FConversationContext& Context, FName NPC);

	/** The best new conversation, or None. Candidates in table order. */
	PATHFINDEROTHEREARTH_API FName PickNew(const TArray<FDialogueCandidate>& Candidates, const FConversationContext& Context, FName NPC);

	/** Random small talk that isn't the one heard last (unless it's the only one), or None. */
	PATHFINDEROTHEREARTH_API FName PickSmallTalk(const TArray<FDialogueCandidate>& Candidates, const FConversationContext& Context,
		FName NPC, FName Previous, FRandomStream& Stream);
}
