// StoryTests.cpp
// Checks which conversation NPCs pick, and that the real tables hold no mistakes.
// In the editor: Tools → Test Automation → Pathfinder → Story.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/DataTable.h"
#include "Story/DialogueRules.h"
#include "Story/StorySettings.h"

namespace
{
	constexpr EAutomationTestFlags StoryTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const FName Smith(TEXT("Smith"));

	FDialogueCondition When(EDialogueCondition Type, FName Id = NAME_None, int32 Value = 1, bool bNot = false)
	{
		FDialogueCondition Condition;
		Condition.Type = Type;
		Condition.Id = Id;
		Condition.Value = Value;
		Condition.bNot = bNot;
		return Condition;
	}

	FDialogueConversationRow Talk(EDialogueRepeat Repeat, int32 Priority, TArray<FDialogueCondition> Conditions = {}, FName NPC = Smith)
	{
		FDialogueConversationRow Row;
		Row.NPC = NPC;
		Row.Repeat = Repeat;
		Row.Priority = Priority;
		Row.Conditions = MoveTemp(Conditions);
		Row.Lines.AddDefaulted();
		return Row;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryConditionTest, "Pathfinder.Story.Conditions", StoryTestFlags)
bool FStoryConditionTest::RunTest(const FString& Parameters)
{
	using enum EDialogueCondition;
	FConversationContext New; // first time at camp
	FConversationContext Died;
	Died.Story.Runs = { 4, 3, 0, ERunResult::Died, 2, TEXT("Slime"), TEXT("a Slime") };
	Died.Class = ECharacterClass::Wizard;
	Died.EnemyDefeats.Add(TEXT("Boss_Gororan"), 2);
	Died.Story.FoundLore = { { TEXT("Old"), 1 }, { TEXT("Fresh"), 4 } };
	Died.Story.HeardConversations.Add(TEXT("Hello"), 1);
	Died.Story.TimesTalked.Add(Smith, 3);
	Died.Story.CurrentOrigin = TEXT("Lyran");
	FConversationContext InForest = Died;
	InForest.bInRun = true;
	InForest.StageId = TEXT("Forest");

	auto Check = [this](const TCHAR* What, const FDialogueCondition& Condition, const FConversationContext& Context, bool bExpected)
	{
		TestEqual(What, DialogueRules::IsMet(Condition, Context, Smith), bExpected);
		FDialogueCondition Flipped = Condition;
		Flipped.bNot = true;
		TestEqual(FString(What) + TEXT(" (flipped)"), DialogueRules::IsMet(Flipped, Context, Smith), !bExpected);
	};
	Check(TEXT("at camp"), When(AtCamp), Died, true);
	Check(TEXT("at camp during a run"), When(AtCamp), InForest, false);
	Check(TEXT("in a run"), When(InRun), InForest, true);
	Check(TEXT("4 runs"), When(RunsStarted, NAME_None, 4), Died, true);
	Check(TEXT("5 runs"), When(RunsStarted, NAME_None, 5), Died, false);
	Check(TEXT("no runs yet"), When(RunsStarted), New, false);
	Check(TEXT("3 deaths"), When(Deaths, NAME_None, 3), Died, true);
	Check(TEXT("a win"), When(Wins), Died, false);
	Check(TEXT("died"), When(LastRunDied), Died, true);
	Check(TEXT("won"), When(LastRunWon), Died, false);
	Check(TEXT("abandoned"), When(LastRunAbandoned), New, false);
	Check(TEXT("reached stage 2"), When(LastRunStage, NAME_None, 2), Died, true);
	Check(TEXT("reached stage 3"), When(LastRunStage, NAME_None, 3), Died, false);
	Check(TEXT("killed by a slime"), When(LastRunKilledBy, TEXT("Slime")), Died, true);
	Check(TEXT("killed by a tank"), When(LastRunKilledBy, TEXT("Tank")), Died, false);
	Check(TEXT("killed by any enemy"), When(LastRunKilledBy), Died, true);
	Check(TEXT("never killed"), When(LastRunKilledBy), New, false);
	Check(TEXT("beat the boss twice"), When(EnemyDefeated, TEXT("Boss_Gororan"), 2), Died, true);
	Check(TEXT("beat the boss three times"), When(EnemyDefeated, TEXT("Boss_Gororan"), 3), Died, false);
	Check(TEXT("is a wizard"), When(ClassIs, TEXT("Wizard")), Died, true);
	Check(TEXT("is a rogue"), When(ClassIs, TEXT("Rogue")), Died, false);
	Check(TEXT("is Lyran"), When(OriginIs, TEXT("Lyran")), Died, true);
	Check(TEXT("is Orion"), When(OriginIs, TEXT("Orion")), Died, false);
	Check(TEXT("in Forest"), When(StageIs, TEXT("Forest")), InForest, true);
	Check(TEXT("in Astoria"), When(StageIs, TEXT("Astoria")), InForest, false);
	Check(TEXT("talked 3 times"), When(TimesTalked, NAME_None, 3), Died, true);
	Check(TEXT("talked 4 times"), When(TimesTalked, NAME_None, 4), Died, false);
	Check(TEXT("heard hello"), When(ConversationHeard, TEXT("Hello")), Died, true);
	Check(TEXT("found old lore"), When(LoreFound, TEXT("Old")), Died, true);
	Check(TEXT("old lore isn't from the latest run"), When(LoreFoundLatestRun, TEXT("Old")), Died, false);
	Check(TEXT("fresh lore is"), When(LoreFoundLatestRun, TEXT("Fresh")), Died, true);
	Check(TEXT("any lore in the latest run"), When(LoreFoundLatestRun), Died, true);
	Check(TEXT("2 lore items"), When(LoreFoundTotal, NAME_None, 2), Died, true);
	Check(TEXT("3 lore items"), When(LoreFoundTotal, NAME_None, 3), Died, false);

	// Lore is only news the first time back at camp: after the next run it no longer is.
	FConversationContext NextRun = Died;
	++NextRun.Story.Runs.RunsStarted;
	Check(TEXT("fresh lore after another run"), When(LoreFoundLatestRun, TEXT("Fresh")), NextRun, false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryPickTest, "Pathfinder.Story.Picking", StoryTestFlags)
bool FStoryPickTest::RunTest(const FString& Parameters)
{
	const FDialogueConversationRow Hello = Talk(EDialogueRepeat::Once, 10);
	const FDialogueConversationRow First = Talk(EDialogueRepeat::Once, 5);
	const FDialogueConversationRow Second = Talk(EDialogueRepeat::Once, 5);
	const FDialogueConversationRow DiedTalk = Talk(EDialogueRepeat::OncePerRun, 20, { When(EDialogueCondition::LastRunDied) });
	const FDialogueConversationRow Weather = Talk(EDialogueRepeat::SmallTalk, 99);
	const FDialogueConversationRow Food = Talk(EDialogueRepeat::SmallTalk, 0);
	const FDialogueConversationRow Other = Talk(EDialogueRepeat::Once, 100, {}, TEXT("Baker"));
	FDialogueConversationRow Empty = Talk(EDialogueRepeat::Once, 100);
	Empty.Lines.Reset();
	const TArray<FDialogueCandidate> All = { { TEXT("Hello"), &Hello }, { TEXT("First"), &First }, { TEXT("Second"), &Second }, { TEXT("Died"), &DiedTalk },
		{ TEXT("Weather"), &Weather }, { TEXT("Food"), &Food }, { TEXT("Other"), &Other }, { TEXT("Empty"), &Empty } };

	FConversationContext Context;
	auto Next = [&]() { return DialogueRules::PickNew(All, Context, Smith); };
	auto Hear = [&](FName Id) { Context.Story.HeardConversations.Add(Id, Context.Story.Runs.RunsStarted); };

	TestEqual(TEXT("highest priority first"), Next(), FName(TEXT("Hello")));
	Hear(TEXT("Hello"));
	TestEqual(TEXT("same priority: the one higher in the table"), Next(), FName(TEXT("First")));
	Hear(TEXT("First"));
	Hear(TEXT("Second"));
	TestEqual(TEXT("nothing new left, small talk doesn't count"), Next(), FName(NAME_None));

	Context.Story.Runs.RunsStarted = 1;
	Context.Story.Runs.LastResult = ERunResult::Died;
	const FDialogueConversationRow Page = Talk(EDialogueRepeat::Once, 30, { When(EDialogueCondition::LoreFoundLatestRun, TEXT("Page")) });
	TArray<FDialogueCandidate> WithLore = All;
	WithLore.Add({ TEXT("Page"), &Page });
	Context.bTalkedThisVisit = true;
	TestEqual(TEXT("one new conversation per visit"), DialogueRules::PickNew(WithLore, Context, Smith), FName(NAME_None));
	Context.Story.FoundLore.Add(TEXT("Page"), 1);
	TestEqual(TEXT("lore from this run doesn't wait"), DialogueRules::PickNew(WithLore, Context, Smith), FName(TEXT("Page")));
	Context.bTalkedThisVisit = false;
	TestEqual(TEXT("reacts to dying"), Next(), FName(TEXT("Died")));
	Hear(TEXT("Died"));
	TestEqual(TEXT("once per run: not again now"), Next(), FName(NAME_None));
	Context.Story.Runs.RunsStarted = 2;
	TestEqual(TEXT("once per run: again after the next run"), Next(), FName(TEXT("Died")));

	FRandomStream Stream(7);
	FName Previous;
	for (int32 Index = 0; Index < 20; ++Index)
	{
		const FName Picked = DialogueRules::PickSmallTalk(All, Context, Smith, Previous, Stream);
		TestTrue(TEXT("small talk only, never twice in a row"), Picked != Previous && (Picked == TEXT("Weather") || Picked == TEXT("Food")));
		Previous = Picked;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryTablesTest, "Pathfinder.Story.Tables", StoryTestFlags)
bool FStoryTablesTest::RunTest(const FString& Parameters)
{
	const UPathfinderStorySettings* Settings = UPathfinderStorySettings::Get();
	const UDataTable* Conversations = Settings->ConversationTable.LoadSynchronous();
	const UDataTable* Speakers = Settings->SpeakerTable.LoadSynchronous();
	const UDataTable* Lore = Settings->LoreTable.LoadSynchronous();
	if (!TestNotNull(TEXT("conversation table"), Conversations) || !TestNotNull(TEXT("speaker table"), Speakers) || !TestNotNull(TEXT("lore table"), Lore))
	{
		return false;
	}

	TestTrue(TEXT("the player is a speaker"), Speakers->GetRowMap().Contains(TEXT("Player")));
	Conversations->ForeachRow<FDialogueConversationRow>(TEXT("StoryTables"), [&](const FName& Id, const FDialogueConversationRow& Row)
	{
		const FString Name = Id.ToString();
		TestTrue(Name + TEXT(": NPC is a row in DT_DialogueSpeakersCPP"), Speakers->GetRowMap().Contains(Row.NPC));
		TestTrue(Name + TEXT(": has lines"), Row.Lines.Num() > 0);
		for (const FDialogueLine& Line : Row.Lines)
		{
			TestFalse(Name + TEXT(": no empty lines"), Line.Text.IsEmptyOrWhitespace());
			TArray<FString> Tokens;
			FText::GetFormatPatternParameters(FTextFormat(Line.Text), Tokens);
			for (const FString& Token : Tokens)
			{
				TestTrue(Name + TEXT(": known token {") + Token + TEXT("}"), Token == TEXT("Class") || Token == TEXT("Runs") || Token == TEXT("Deaths") || Token == TEXT("Wins") || Token == TEXT("Killer"));
			}
		}
		for (const FDialogueCondition& Condition : Row.Conditions)
		{
			switch (Condition.Type)
			{
			case EDialogueCondition::ConversationHeard:
				TestTrue(Name + TEXT(": the conversation it waits for exists"), Conversations->GetRowMap().Contains(Condition.Id));
				break;
			case EDialogueCondition::LoreFound:
				TestTrue(Name + TEXT(": its lore item exists"), Lore->GetRowMap().Contains(Condition.Id));
				break;
			case EDialogueCondition::LoreFoundLatestRun:
				TestTrue(Name + TEXT(": its lore item exists"), Condition.Id.IsNone() || Lore->GetRowMap().Contains(Condition.Id));
				break;
			case EDialogueCondition::ClassIs:
				TestTrue(Name + TEXT(": its class exists"), StaticEnum<ECharacterClass>()->GetValueByNameString(Condition.Id.ToString()) != INDEX_NONE);
				break;
			case EDialogueCondition::EnemyDefeated:
			case EDialogueCondition::StageIs:
				TestFalse(Name + TEXT(": the condition needs an Id"), Condition.Id.IsNone());
				break;
			default:
				break;
			}
		}
	});
	return true;
}

#endif
