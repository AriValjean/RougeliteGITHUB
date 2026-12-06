// StatusEffectSettings.cpp
// Drop into: Source/PathfinderOtherEarth/Combat/StatusEffectSettings.cpp

#include "Combat/StatusEffectSettings.h"
#include "Engine/DataTable.h"

DEFINE_LOG_CATEGORY_STATIC(LogStatusEffectSettings, Log, All);

UStatusEffectSettings::UStatusEffectSettings()
{
	CategoryName = TEXT("Game");
	SectionName = TEXT("StatusEffects");
}

const FStatusEffectDefinition* UStatusEffectSettings::FindDefinition(EStatusEffect Effect)
{
	const UStatusEffectSettings* Settings = GetDefault<UStatusEffectSettings>();
	const UDataTable* Table = Settings ? Settings->StatusEffectTable.LoadSynchronous() : nullptr;
	if (!Table)
	{
		static bool bWarnedNoTable = false;
		if (!bWarnedNoTable)
		{
			bWarnedNoTable = true;
			UE_LOG(LogStatusEffectSettings, Warning,
				TEXT("No Status Effect Table set in Project Settings > Game > Status Effects. Slows, Armor Break and Weaken will do nothing."));
		}
		return nullptr;
	}

	// Row Name = the enum name (Slow, ArmorBreak, ...).
	const FName RowName(*StaticEnum<EStatusEffect>()->GetNameStringByValue(static_cast<int64>(Effect)));
	const FStatusEffectDefinition* Row = Table->FindRow<FStatusEffectDefinition>(RowName, TEXT("StatusEffectSettings"), false);
	if (!Row)
	{
		static TSet<uint8> WarnedRows;
		if (!WarnedRows.Contains(static_cast<uint8>(Effect)))
		{
			WarnedRows.Add(static_cast<uint8>(Effect));
			UE_LOG(LogStatusEffectSettings, Warning, TEXT("%s has no row named '%s'. That effect uses strength 0."),
				*GetNameSafe(Table), *RowName.ToString());
		}
	}
	return Row;
}

float UStatusEffectSettings::GetStandardMagnitude(EStatusEffect Effect)
{
	const FStatusEffectDefinition* Row = FindDefinition(Effect);
	return Row ? Row->Magnitude : 0.f;
}
