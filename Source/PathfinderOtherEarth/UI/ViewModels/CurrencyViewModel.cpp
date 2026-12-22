#include "UI/ViewModels/CurrencyViewModel.h"

#include "UI/PathfinderFormatLibrary.h"

void UCurrencyViewModel::SetGold(int32 InGold)
{
	if (UE_MVVM_SET_PROPERTY_VALUE(Gold, InGold))
	{
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetGoldText);
	}
}

void UCurrencyViewModel::SetMemoria(int32 InMemoria)
{
	if (UE_MVVM_SET_PROPERTY_VALUE(Memoria, InMemoria))
	{
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetMemoriaText);
	}
}

FText UCurrencyViewModel::GetGoldText() const
{
	return UPathfinderFormatLibrary::FormatWholeNumber(static_cast<float>(Gold));
}

FText UCurrencyViewModel::GetMemoriaText() const
{
	return UPathfinderFormatLibrary::FormatWholeNumber(static_cast<float>(Memoria));
}
