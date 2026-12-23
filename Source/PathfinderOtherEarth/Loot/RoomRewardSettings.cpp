// RoomRewardSettings.cpp

#include "Loot/RoomRewardSettings.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "RoomFlow/RoomFlowSubsystem.h"

UPathfinderRoomRewardSettings::UPathfinderRoomRewardSettings()
{
	auto Asset = [](const TCHAR* Path) { return FSoftObjectPath(Path); };
	ChestTable = Asset(TEXT("/Game/Systems/Structures_And_Data_Tables_Instances/DataTables/Loot/DT_ChestsCPP.DT_ChestsCPP"));
	RoomRewardTable = Asset(TEXT("/Game/Systems/Structures_And_Data_Tables_Instances/DataTables/Loot/DT_RoomRewardsCPP.DT_RoomRewardsCPP"));
	RarityTable = Asset(TEXT("/Game/Systems/Structures_And_Data_Tables_Instances/DataTables/Accessory/DT_RarityWeightCPP.DT_RarityWeightCPP"));
	AccessoryPopupClass = Asset(TEXT("/Game/UI/Accesorries/W_AccessoryAcquired.W_AccessoryAcquired_C"));
	PlaceholderBase = Asset(TEXT("/Game/AI_Generated/Props/Chests/SM_Chest_Basic_Base.SM_Chest_Basic_Base"));
	PlaceholderLid = Asset(TEXT("/Game/AI_Generated/Props/Chests/SM_Chest_Basic_Lid.SM_Chest_Basic_Lid"));
	// The sound BP_BasicChest already uses.
	ChestOpenSound = Asset(TEXT("/Game/FAB_PACKS/Free_Sounds_Pack/wav/Coin_Bag_3-1.Coin_Bag_3-1"));
}

FName UPathfinderRoomRewardSettings::GetChestRowName(EChestType Type)
{
	return FName(*StaticEnum<EChestType>()->GetNameStringByValue(static_cast<int64>(Type)));
}

const FChestRow* UPathfinderRoomRewardSettings::FindChest(EChestType Type) const
{
	const UDataTable* Table = ChestTable.LoadSynchronous();
	return Table ? Table->FindRow<FChestRow>(GetChestRowName(Type), TEXT("Chest"), false) : nullptr;
}

FRoomRewardRow UPathfinderRoomRewardSettings::GetRoomRewards(const UObject* WorldContext)
{
	const UDataTable* Table = Get()->RoomRewardTable.LoadSynchronous();
	const FRoomRewardRow* Row = nullptr;
	if (Table)
	{
		const UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		const URoomFlowSubsystem* RoomFlow = GI ? GI->GetSubsystem<URoomFlowSubsystem>() : nullptr;
		if (RoomFlow && RoomFlow->IsRunActive())
		{
			Row = Table->FindRow<FRoomRewardRow>(RoomFlow->GetCurrentStageId(), TEXT("Room rewards"), false);
		}
		if (!Row)
		{
			Row = Table->FindRow<FRoomRewardRow>(TEXT("Default"), TEXT("Room rewards"), false);
		}
	}
	return Row ? *Row : FRoomRewardRow();
}
