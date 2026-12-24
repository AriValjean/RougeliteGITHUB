// GuidanceSettings.cpp

#include "Guidance/GuidanceSettings.h"

#include "Engine/Texture2D.h"

UPathfinderGuidanceSettings::UPathfinderGuidanceSettings()
{
	auto Asset = [](const FString& Path) { return FSoftObjectPath(Path); };
	auto Picture = [&Asset](const TCHAR* Name) { return Asset(FString::Printf(TEXT("/Game/UI/HUD/HUD_Guidance/%s.%s"), Name, Name)); };

	GuidanceTable = Asset(TEXT("/Game/Systems/RoomFlowSystem/DT_GuidanceCPP.DT_GuidanceCPP"));

	SymbolIcons.Add(EGuideSymbol::Combat, TSoftObjectPtr<UTexture2D>(Picture(TEXT("T_Guide_Combat"))));
	SymbolIcons.Add(EGuideSymbol::Shop, TSoftObjectPtr<UTexture2D>(Picture(TEXT("T_Guide_Shop"))));
	SymbolIcons.Add(EGuideSymbol::Elite, TSoftObjectPtr<UTexture2D>(Picture(TEXT("T_Guide_Elite"))));
	SymbolIcons.Add(EGuideSymbol::Boss, TSoftObjectPtr<UTexture2D>(Picture(TEXT("T_Guide_Boss"))));
	SymbolIcons.Add(EGuideSymbol::Encounter, TSoftObjectPtr<UTexture2D>(Picture(TEXT("T_Guide_Encounter"))));
	SymbolIcons.Add(EGuideSymbol::NextStage, TSoftObjectPtr<UTexture2D>(Picture(TEXT("T_Guide_NextStage"))));
	SymbolIcons.Add(EGuideSymbol::Camp, TSoftObjectPtr<UTexture2D>(Picture(TEXT("T_Guide_Camp"))));
	SymbolIcons.Add(EGuideSymbol::Cave, TSoftObjectPtr<UTexture2D>(Picture(TEXT("T_Guide_Cave"))));
	ChestIcon = Picture(TEXT("T_Guide_Chest"));
	HitArrow = Picture(TEXT("T_Guide_HitArrow"));

	ExitColor = FLinearColor(FColor::FromHex(TEXT("0AFFEB")));  // UI style guide: Neon Ice
	ChestColor = FLinearColor(FColor::FromHex(TEXT("FFC83D")));
	EnemyColor = FLinearColor(FColor::FromHex(TEXT("FF3B30")));
}

FGuidanceRow UPathfinderGuidanceSettings::GetNumbers()
{
	const UDataTable* Table = Get()->GuidanceTable.LoadSynchronous();
	const FGuidanceRow* Row = Table ? Table->FindRow<FGuidanceRow>(TEXT("Default"), TEXT("Guidance"), false) : nullptr;
	return Row ? *Row : FGuidanceRow();
}

UTexture2D* UPathfinderGuidanceSettings::LoadSymbol(EGuideSymbol Symbol)
{
	const TSoftObjectPtr<UTexture2D>* Icon = Get()->SymbolIcons.Find(Symbol);
	return Icon ? Icon->LoadSynchronous() : nullptr;
}
