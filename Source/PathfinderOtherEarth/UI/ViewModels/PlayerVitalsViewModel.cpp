#include "UI/ViewModels/PlayerVitalsViewModel.h"

#include "UI/PathfinderFormatLibrary.h"

#define LOCTEXT_NAMESPACE "PlayerVitalsViewModel"

void UPlayerVitalsViewModel::SetHealth(float InCurrent, float InMax)
{
	const bool bCurrentChanged = UE_MVVM_SET_PROPERTY_VALUE(CurrentHealth, InCurrent);
	const bool bMaxChanged = UE_MVVM_SET_PROPERTY_VALUE(MaxHealth, InMax);

	if (bCurrentChanged || bMaxChanged)
	{
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetHealthPercent);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetHealthText);
	}
	if (bMaxChanged)
	{
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetBarrierPercent);
	}
}

void UPlayerVitalsViewModel::SetBarrier(float InBarrier)
{
	const bool bHadBarrier = HasBarrier();
	if (UE_MVVM_SET_PROPERTY_VALUE(Barrier, InBarrier))
	{
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetBarrierPercent);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetBarrierText);
		if (bHadBarrier != HasBarrier())
		{
			UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(HasBarrier);
		}
	}
}

float UPlayerVitalsViewModel::GetHealthPercent() const
{
	return MaxHealth > 0.f ? FMath::Clamp(CurrentHealth / MaxHealth, 0.f, 1.f) : 0.f;
}

float UPlayerVitalsViewModel::GetBarrierPercent() const
{
	return MaxHealth > 0.f ? FMath::Clamp(Barrier / MaxHealth, 0.f, 1.f) : 0.f;
}

FText UPlayerVitalsViewModel::GetHealthText() const
{
	return UPathfinderFormatLibrary::FormatHealthPair(CurrentHealth, MaxHealth);
}

FText UPlayerVitalsViewModel::GetBarrierText() const
{
	if (!HasBarrier())
	{
		return FText::GetEmpty();
	}
	return FText::Format(LOCTEXT("BarrierFormat", "Barrier {0}"), UPathfinderFormatLibrary::FormatWholeNumber(Barrier));
}

#undef LOCTEXT_NAMESPACE
