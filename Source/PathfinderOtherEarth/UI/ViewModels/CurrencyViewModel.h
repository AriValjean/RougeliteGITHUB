// CurrencyViewModel.h
// Viewmodel for the HUD's gold and Memoria counters. Both totals live in UPathfinderMetaSubsystem
// (DT_CurrenciesCPP rows "Gold" and "Memoria"); the viewmodel subsystem feeds this from its On Currency Changed.
// Widgets find it in the Global Viewmodel Collection under "Currency".
//
// Drop into: Source/PathfinderOtherEarth/UI/ViewModels/CurrencyViewModel.h

#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "CurrencyViewModel.generated.h"

UCLASS(BlueprintType)
class PATHFINDEROTHEREARTH_API UCurrencyViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	void SetGold(int32 InGold);
	void SetMemoria(int32 InMemoria);

	int32 GetGold() const { return Gold; }
	int32 GetMemoria() const { return Memoria; }

	/** "1,250" (Format Whole Number). */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "Currency")
	FText GetGoldText() const;

	UFUNCTION(BlueprintPure, FieldNotify, Category = "Currency")
	FText GetMemoriaText() const;

private:
	UPROPERTY(BlueprintReadOnly, FieldNotify, Getter, Category = "Currency", meta = (AllowPrivateAccess = "true"))
	int32 Gold = 0;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Getter, Category = "Currency", meta = (AllowPrivateAccess = "true"))
	int32 Memoria = 0;
};
