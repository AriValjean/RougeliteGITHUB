// LookTests.cpp
// Which look a room gets. In the editor: Tools → Test Automation → Pathfinder.
//   Pathfinder.Look.Rules    day, night, cave and a room's own look
//   Pathfinder.Look.Tables   the looks set in the real DT_StagesCPP

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/DataTable.h"
#include "Look/LookPreset.h"
#include "RoomFlow/RoomFlowSettings.h"
#include "RoomFlow/RoomFlowTypes.h"

namespace
{
	constexpr EAutomationTestFlags LookTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	TSoftObjectPtr<ULookPreset> FakeLook(const TCHAR* Name)
	{
		return TSoftObjectPtr<ULookPreset>(FSoftObjectPath(FString::Printf(TEXT("/Game/Test/%s.%s"), Name, Name)));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLookRulesTest, "Pathfinder.Look.Rules", LookTestFlags)
bool FLookRulesTest::RunTest(const FString& Parameters)
{
	FStageRow Stage;
	Stage.DayLook = FakeLook(TEXT("Day"));
	Stage.NightLook = FakeLook(TEXT("Night"));
	Stage.CaveLook = FakeLook(TEXT("Cave"));
	Stage.NightFromRoom = 4;

	FRoomRow Room;
	auto Look = [&](int32 RoomsCleared) { return Stage.PickLook(Room, RoomsCleared).ToSoftObjectPath().GetAssetName(); };

	Room.RoomType = ERoomType::Start;
	TestEqual(TEXT("Start room"), Look(0), FString(TEXT("Day")));
	Room.RoomType = ERoomType::Combat;
	TestEqual(TEXT("Third room"), Look(2), FString(TEXT("Day")));
	TestEqual(TEXT("Fourth room"), Look(3), FString(TEXT("Night")));
	TestEqual(TEXT("Late room"), Look(9), FString(TEXT("Night")));

	Room.RoomType = ERoomType::Boss;
	TestEqual(TEXT("Boss, played straight from its map"), Look(0), FString(TEXT("Night")));

	Room.RoomType = ERoomType::Combat;
	Room.Area = ERoomArea::Cave;
	TestEqual(TEXT("Cave by day"), Look(1), FString(TEXT("Cave")));
	TestEqual(TEXT("Cave by night"), Look(6), FString(TEXT("Cave")));
	Stage.CaveLook.Reset();
	TestEqual(TEXT("Cave without its own look"), Look(6), FString(TEXT("Night")));

	Room.Area = ERoomArea::Surface;
	Room.Look = FakeLook(TEXT("Own"));
	TestEqual(TEXT("The room's own look wins"), Look(6), FString(TEXT("Own")));
	Room.Look.Reset();

	Stage.NightFromRoom = 0;
	Room.RoomType = ERoomType::Boss;
	TestEqual(TEXT("0 = this stage never gets dark"), Look(9), FString(TEXT("Day")));
	Stage.NightFromRoom = 4;
	Stage.NightLook.Reset();
	TestEqual(TEXT("No night look: stays day"), Look(9), FString(TEXT("Day")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLookTablesTest, "Pathfinder.Look.Tables", LookTestFlags)
bool FLookTablesTest::RunTest(const FString& Parameters)
{
	const UDataTable* Stages = GetDefault<UPathfinderRoomFlowSettings>()->StagesTable.LoadSynchronous();
	if (!TestNotNull(TEXT("DT_StagesCPP"), Stages))
	{
		return false;
	}
	Stages->ForeachRow<FStageRow>(TEXT("LookTables"), [&](const FName& Id, const FStageRow& Stage)
	{
		for (const TSoftObjectPtr<ULookPreset>& Look : { Stage.DayLook, Stage.NightLook, Stage.CaveLook })
		{
			if (!Look.IsNull() && !Look.LoadSynchronous())
			{
				AddError(FString::Printf(TEXT("%s: look '%s' doesn't exist"), *Id.ToString(), *Look.ToString()));
			}
		}
		if (Stage.DayLook.IsNull() && !Stage.NightLook.IsNull())
		{
			AddError(FString::Printf(TEXT("%s has a Night Look but no Day Look"), *Id.ToString()));
		}
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
