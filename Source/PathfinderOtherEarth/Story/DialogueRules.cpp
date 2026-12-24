// DialogueRules.cpp

#include "Story/DialogueRules.h"

bool DialogueRules::IsMet(const FDialogueCondition& Condition, const FConversationContext& Context, FName NPC)
{
	const FRunHistory& Runs = Context.Story.Runs;
	const int32 AtLeast = FMath::Max(1, Condition.Value);
	bool bMet = false;

	switch (Condition.Type)
	{
	case EDialogueCondition::AtCamp:            bMet = !Context.bInRun; break;
	case EDialogueCondition::InRun:             bMet = Context.bInRun; break;
	case EDialogueCondition::RunsStarted:       bMet = Runs.RunsStarted >= AtLeast; break;
	case EDialogueCondition::Deaths:            bMet = Runs.Deaths >= AtLeast; break;
	case EDialogueCondition::Wins:              bMet = Runs.Wins >= AtLeast; break;
	case EDialogueCondition::LastRunDied:       bMet = Runs.LastResult == ERunResult::Died; break;
	case EDialogueCondition::LastRunWon:        bMet = Runs.LastResult == ERunResult::Won; break;
	case EDialogueCondition::LastRunAbandoned:  bMet = Runs.LastResult == ERunResult::Abandoned; break;
	case EDialogueCondition::LastRunStage:      bMet = Runs.LastStageNumber >= AtLeast; break;
	case EDialogueCondition::LastRunKilledBy:   
		bMet = Runs.LastResult == ERunResult::Died && !Runs.LastKillerId.IsNone() && (Condition.Id.IsNone() || Runs.LastKillerId == Condition.Id);
		break;
	case EDialogueCondition::EnemyDefeated:     bMet = Context.EnemyDefeats.FindRef(Condition.Id) >= AtLeast; break;
	case EDialogueCondition::ClassIs:
		bMet = StaticEnum<ECharacterClass>()->GetNameStringByValue(static_cast<int64>(Context.Class)).Equals(Condition.Id.ToString(), ESearchCase::IgnoreCase);
		break;
	case EDialogueCondition::StageIs:           bMet = Context.bInRun && !Condition.Id.IsNone() && Context.StageId == Condition.Id; break;
	case EDialogueCondition::TimesTalked:       bMet = Context.Story.TimesTalked.FindRef(NPC) >= AtLeast; break;
	case EDialogueCondition::ConversationHeard: bMet = Context.Story.HeardConversations.Contains(Condition.Id); break;
	case EDialogueCondition::LoreFound:         bMet = Context.Story.FoundLore.Contains(Condition.Id); break;
	case EDialogueCondition::LoreFoundLatestRun:
		for (const TPair<FName, int32>& Lore : Context.Story.FoundLore)
		{
			bMet |= Lore.Value == Runs.RunsStarted && (Condition.Id.IsNone() || Lore.Key == Condition.Id);
		}
		break;
	case EDialogueCondition::LoreFoundTotal:    bMet = Context.Story.FoundLore.Num() >= AtLeast; break;
	case EDialogueCondition::OriginIs:          bMet = !Condition.Id.IsNone() && Context.Story.CurrentOrigin == Condition.Id; break;
	}

	return bMet != Condition.bNot;
}

bool DialogueRules::CanPlay(const FDialogueCandidate& Candidate, const FConversationContext& Context, FName NPC)
{
	if (!Candidate.Row || Candidate.Row->NPC != NPC || Candidate.Row->Lines.IsEmpty())
	{
		return false;
	}

	if (const int32* HeardInRun = Context.Story.HeardConversations.Find(Candidate.Id))
	{
		if (Candidate.Row->Repeat == EDialogueRepeat::Once)
		{
			return false;
		}
		if (Candidate.Row->Repeat == EDialogueRepeat::OncePerRun && *HeardInRun == Context.Story.Runs.RunsStarted)
		{
			return false;
		}
	}

	for (const FDialogueCondition& Condition : Candidate.Row->Conditions)
	{
		if (!IsMet(Condition, Context, NPC))
		{
			return false;
		}
	}
	return true;
}

FName DialogueRules::PickNew(const TArray<FDialogueCandidate>& Candidates, const FConversationContext& Context, FName NPC)
{
	auto IsLoreNews = [](const FDialogueConversationRow& Row)
	{
		return Row.Conditions.ContainsByPredicate([](const FDialogueCondition& Condition)
		{
			return Condition.Type == EDialogueCondition::LoreFoundLatestRun && !Condition.bNot;
		});
	};

	const FDialogueCandidate* Best = nullptr;
	for (const FDialogueCandidate& Candidate : Candidates)
	{
		if (Candidate.Row && Candidate.Row->Repeat != EDialogueRepeat::SmallTalk && CanPlay(Candidate, Context, NPC)
			&& (!Context.bTalkedThisVisit || IsLoreNews(*Candidate.Row))
			&& (!Best || Candidate.Row->Priority > Best->Row->Priority))
		{
			Best = &Candidate;
		}
	}
	return Best ? Best->Id : NAME_None;
}

FName DialogueRules::PickSmallTalk(const TArray<FDialogueCandidate>& Candidates, const FConversationContext& Context, FName NPC,
	FName Previous, FRandomStream& Stream)
{
	TArray<FName> Options;
	for (const FDialogueCandidate& Candidate : Candidates)
	{
		if (Candidate.Row && Candidate.Row->Repeat == EDialogueRepeat::SmallTalk && CanPlay(Candidate, Context, NPC))
		{
			Options.Add(Candidate.Id);
		}
	}
	if (Options.Num() > 1)
	{
		Options.Remove(Previous);
	}
	return Options.IsEmpty() ? NAME_None : Options[Stream.RandRange(0, Options.Num() - 1)];
}
