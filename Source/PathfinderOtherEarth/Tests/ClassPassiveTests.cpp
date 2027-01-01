#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/DataTable.h"
#include "Items/PathfinderTypes.h"
#include "Skills/ClassPassive.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FClassPassivesData, "Pathfinder.Passives.Data",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FClassPassivesData::RunTest(const FString& Parameters)
{
	const auto* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Systems/Skills_System/DT_ClassKitsCPP.DT_ClassKitsCPP"));
	if (!TestNotNull(TEXT("Class kits"), Table)) return false;
	struct FExpected { FName Kit; UClass* Parent; };
	const FExpected Expected[] = {
		{ TEXT("Rogue"), UPassive_Opportunist::StaticClass() },
		{ TEXT("Assassin"), UPassive_SilentExecution::StaticClass() },
		{ TEXT("Daredevil"), UPassive_SecondWind::StaticClass() },
		{ TEXT("Ranger"), UPassive_KitingInstinct::StaticClass() },
		{ TEXT("Crossbowman"), UPassive_CircularMovement::StaticClass() },
		{ TEXT("Deadeye"), UPassive_FanRhythm::StaticClass() },
		{ TEXT("Wizard"), UPassive_SpellExposure::StaticClass() },
		{ TEXT("BattleMage"), UPassive_BattleCasting::StaticClass() },
		{ TEXT("Monk"), UPassive_FlowState::StaticClass() },
		{ TEXT("Warrior"), UPassive_BattleResolve::StaticClass() },
		{ TEXT("Paladin"), UPassive_DivineRevelation::StaticClass() },
		{ TEXT("DarkKnight"), UPassive_BloodCovenant::StaticClass() },
	};
	for (const FExpected& Entry : Expected)
	{
		const auto* Row = Table->FindRow<FClassKit>(Entry.Kit, TEXT("Passive assignment"));
		const UClass* Type = Row ? Row->PassiveClass.Get() : nullptr;
		TestTrue(Entry.Kit.ToString(), Type && Type->GetSuperClass() == Entry.Parent && Type->HasAnyClassFlags(CLASS_CompiledFromBlueprint));
	}
	return !HasAnyErrors();
}
#endif
