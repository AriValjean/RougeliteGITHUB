// ClassTests.cpp
// Checks that every class and subclass has a display name, and that origins follow their rules.
// In the editor: Tools -> Test Automation -> Pathfinder -> Classes.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Classes/ClassSettings.h"
#include "Classes/OriginSubsystem.h"
#include "Engine/DataTable.h"
#include "Skills/SubclassTypes.h"
#include "Story/StoryTypes.h"

namespace
{
	constexpr EAutomationTestFlags ClassTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Every enum entry except None has a row with a Display Name. */
	template <typename TRow, typename TEnum>
	void CheckNames(FAutomationTestBase& Test, const UDataTable* Table)
	{
		const UEnum* Enum = StaticEnum<TEnum>();
		for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index) // - 1 skips the hidden _MAX entry
		{
			const FString Name = Enum->GetNameStringByIndex(Index);
			if (Name != TEXT("None"))
			{
				const TRow* Row = Table->FindRow<TRow>(FName(*Name), TEXT("ClassTests"), false);
				Test.TestTrue(Name + TEXT(": has a Display Name"), Row && !Row->DisplayName.IsEmpty());
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FClassNamesTest, "Pathfinder.Classes.Names", ClassTestFlags)
bool FClassNamesTest::RunTest(const FString& Parameters)
{
	const UPathfinderClassSettings* Settings = GetDefault<UPathfinderClassSettings>();
	const UDataTable* Classes = Settings->ClassTable.LoadSynchronous();
	const UDataTable* Subclasses = Settings->SubclassTable.LoadSynchronous();
	if (!TestNotNull(TEXT("class table"), Classes) || !TestNotNull(TEXT("subclass table"), Subclasses))
	{
		return false;
	}
	CheckNames<FClassDefinition, ECharacterClass>(*this, Classes);
	CheckNames<FSubclassDefinition, ESubclass>(*this, Subclasses);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOriginRulesTest, "Pathfinder.Classes.OriginRules", ClassTestFlags)
bool FOriginRulesTest::RunTest(const FString& Parameters)
{
	// A life lasts until the player dies or wins.
	FStoryProgress Story;
	const int32 First = UOriginSubsystem::GetLifeNumber(Story);
	Story.Runs.RunsStarted = 1;
	Story.Runs.StageInProgress = 1;
	TestEqual(TEXT("starting a run keeps the life"), UOriginSubsystem::GetLifeNumber(Story), First);
	Story.Runs.StageInProgress = 3;
	TestEqual(TEXT("the next stages too"), UOriginSubsystem::GetLifeNumber(Story), First);
	Story.Runs.StageInProgress = 0;
	Story.Runs.LastResult = ERunResult::Abandoned;
	TestEqual(TEXT("giving up keeps the life"), UOriginSubsystem::GetLifeNumber(Story), First);
	Story.Runs.Deaths = 1;
	const int32 AfterDeath = UOriginSubsystem::GetLifeNumber(Story);
	TestNotEqual(TEXT("dying starts a new life"), AfterDeath, First);
	Story.Runs.Wins = 1;
	TestNotEqual(TEXT("winning starts a new life"), UOriginSubsystem::GetLifeNumber(Story), AfterDeath);

	FRandomStream Stream(7);
	const TArray<FName> All = { TEXT("A"), TEXT("B"), TEXT("C") };
	TSet<FName> Seen;
	FName Previous;
	for (int32 Index = 0; Index < 200; ++Index)
	{
		const FName Picked = UOriginSubsystem::PickOrigin(All, Previous, Stream);
		TestTrue(TEXT("never the same twice in a row"), All.Contains(Picked) && Picked != Previous);
		Seen.Add(Picked);
		Previous = Picked;
	}
	TestEqual(TEXT("every origin comes up"), Seen.Num(), All.Num());
	TestEqual(TEXT("only one origin: repeats"), UOriginSubsystem::PickOrigin({ TEXT("A") }, TEXT("A"), Stream), FName(TEXT("A")));
	TestEqual(TEXT("no origins"), UOriginSubsystem::PickOrigin({}, NAME_None, Stream), FName(NAME_None));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOriginTableTest, "Pathfinder.Classes.OriginTable", ClassTestFlags)
bool FOriginTableTest::RunTest(const FString& Parameters)
{
	const UDataTable* Origins = GetDefault<UPathfinderClassSettings>()->OriginTable.LoadSynchronous();
	if (!TestNotNull(TEXT("origin table"), Origins))
	{
		return false;
	}

	int32 CanBeRolled = 0;
	Origins->ForeachRow<FOriginRow>(TEXT("OriginTable"), [&](const FName& Id, const FOriginRow& Row)
	{
		const FString Name = Id.ToString();
		CanBeRolled += Row.bCanBeRolled ? 1 : 0;
		TestFalse(Name + TEXT(": has a Display Name"), Row.DisplayName.IsEmpty());
		TestEqual(Name + TEXT(": has one perk"), Row.StatModifiers.Num(), 1);
		for (const FStatModifier& Modifier : Row.StatModifiers)
		{
			TestTrue(Name + TEXT(": the perk is not a downside"), Modifier.BaseValue > 0.f);
		}
	});
	TestTrue(TEXT("at least two origins, so none has to repeat"), CanBeRolled >= 2);
	return true;
}

#endif
