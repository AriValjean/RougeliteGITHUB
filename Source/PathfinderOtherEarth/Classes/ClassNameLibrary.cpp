// ClassNameLibrary.cpp

#include "Classes/ClassNameLibrary.h"

#include "Classes/ClassSettings.h"
#include "Engine/DataTable.h"
#include "Skills/SubclassTypes.h"

DEFINE_LOG_CATEGORY_STATIC(LogClassNames, Log, All);

namespace
{
	/** Display Name of the row named like the enum entry. Falls back to the internal name, so a missing row is visible but harmless. */
	template <typename TRow, typename TEnum>
	FText FindDisplayName(const TSoftObjectPtr<UDataTable>& TablePtr, TEnum Value)
	{
		if (Value == TEnum::None)
		{
			return FText::GetEmpty();
		}

		const UEnum* Enum = StaticEnum<TEnum>();
		const FName RowName(*Enum->GetNameStringByValue(static_cast<int64>(Value)));
		const UDataTable* Table = TablePtr.LoadSynchronous();
		const TRow* Row = Table ? Table->FindRow<TRow>(RowName, TEXT("ClassDisplayName"), false) : nullptr;
		if (Row && !Row->DisplayName.IsEmpty())
		{
			return Row->DisplayName;
		}

		UE_LOG(LogClassNames, Warning, TEXT("No Display Name for '%s'. Check Project Settings > Game > Classes and Origins and the table row."), *RowName.ToString());
		return Enum->GetDisplayNameTextByValue(static_cast<int64>(Value));
	}
}

FText UPathfinderClassNameLibrary::GetClassDisplayName(ECharacterClass CharacterClass)
{
	return FindDisplayName<FClassDefinition>(GetDefault<UPathfinderClassSettings>()->ClassTable, CharacterClass);
}

FText UPathfinderClassNameLibrary::GetSubclassDisplayName(ESubclass Subclass)
{
	return FindDisplayName<FSubclassDefinition>(GetDefault<UPathfinderClassSettings>()->SubclassTable, Subclass);
}
