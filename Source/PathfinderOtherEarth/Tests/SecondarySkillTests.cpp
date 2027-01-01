#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/DataTable.h"
#include "Items/PathfinderTypes.h"
#include "Skills/Skill_Secondary.h"
#include "Skills/Skill_FanStance.h"
#include "Skills/Skill_GuardianLeap.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSecondaryDataTest, "Pathfinder.Secondary.Data",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSecondaryDataTest::RunTest(const FString& Parameters)
{
	const auto* Kits = LoadObject<UDataTable>(nullptr, TEXT("/Game/Systems/Skills_System/DT_ClassKitsCPP.DT_ClassKitsCPP"));
	const auto* Skills = LoadObject<UDataTable>(nullptr, TEXT("/Game/Systems/Skills_System/DT_SkillsCpp.DT_SkillsCpp"));
	if (!TestNotNull(TEXT("Kits"), Kits) || !TestNotNull(TEXT("Skills"), Skills))
	{
		return false;
	}
	for (FName Key : TArray<FName>{ TEXT("Rogue"), TEXT("DareDevil"), TEXT("Assassin"), TEXT("Ranger"),
		TEXT("Deadeye"), TEXT("Crossbowman"), TEXT("Wizard"), TEXT("BattleMage"), TEXT("Monk"),
		TEXT("Warrior"), TEXT("DarkKnight"), TEXT("Paladin") })
	{
		const auto* Kit = Kits->FindRow<FClassKit>(Key, TEXT("Secondary"));
		if (!TestNotNull(Key.ToString(), Kit)) continue;
		const auto* Row = Skills->FindRow<FSkillDefinition>(Kit->SecondarySkill, TEXT("Secondary"));
		if (!TestNotNull(Key.ToString() + TEXT(" E"), Row)) continue;
		const bool bLeap = Key == TEXT("Paladin");
		if (!bLeap)
		{
			TestEqual(Key.ToString(), Kit->SecondarySkill, FName(*(FString(TEXT("Secondary_")) + Key.ToString())));
		}
		TestTrue(Key.ToString() + TEXT(" E class"), Row->SkillClass && Row->SkillClass->HasAnyClassFlags(CLASS_CompiledFromBlueprint) &&
			Row->SkillClass->IsChildOf(bLeap ? USkill_GuardianLeap::StaticClass() : USkill_Secondary::StaticClass()));
		TestTrue(Key.ToString() + TEXT(" tuning"), Row->Cooldown > 0.f && !Row->DisplayName.IsEmpty());
		if (Key == TEXT("Deadeye"))
		{
			const auto* Q = Skills->FindRow<FSkillDefinition>(Kit->BasicSkill, TEXT("Fan stance"));
			TestTrue(TEXT("Equinox companion"), Q && Q->SkillClass &&
				Q->SkillClass->HasAnyClassFlags(CLASS_CompiledFromBlueprint) &&
				Q->SkillClass->IsChildOf(USkill_FanStance::StaticClass()));
		}
	}
	return !HasAnyErrors();
}
#endif
