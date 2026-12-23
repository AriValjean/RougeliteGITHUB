// AccessoryEffect_MisersTooth.cpp
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryEffect_MisersTooth.cpp

#include "Accessory/AccessoryEffect_MisersTooth.h"
#include "Accessory/AccessoryManagerComponent.h"
#include "Currency/CurrencyManagerComponent.h"
#include "GameFramework/Actor.h"
#include "Stats/StatsManagerComponent.h"

float UAccessoryEffect_MisersTooth::ComputeBonus(int32 Gold, float BonusPer100Gold, float MaxBonus)
{
	const float Bonus = FMath::Max(0, Gold) / 100 * BonusPer100Gold; // whole number division on purpose
	return MaxBonus > 0.f ? FMath::Min(Bonus, MaxBonus) : Bonus;
}

void UAccessoryEffect_MisersTooth::NativeOnAcquired()
{
	UCurrencyManagerComponent* Currency = UCurrencyManagerComponent::FindCurrencyManager(GetOwningActor());
	if (!Currency)
	{
		UE_LOG(LogTemp, Warning, TEXT("Miser's Tooth: owner has no currency component."));
		return;
	}
	Wallet = Currency;
	Currency->OnGoldChanged.AddUniqueDynamic(this, &UAccessoryEffect_MisersTooth::HandleGoldChanged);
	HandleGoldChanged(Currency->GetGoldAmount());
}

void UAccessoryEffect_MisersTooth::NativeOnStackChanged(int32 NewStackCount)
{
	if (const UCurrencyManagerComponent* Currency = Wallet.Get())
	{
		HandleGoldChanged(Currency->GetGoldAmount());
	}
}

void UAccessoryEffect_MisersTooth::HandleGoldChanged(int32 NewGold)
{
	const AActor* Owner = GetOwningActor();
	UStatsManagerComponent* Stats = Owner ? Owner->FindComponentByClass<UStatsManagerComponent>() : nullptr;
	FAccessoryData Data;
	if (!Stats || !GetAccessoryManager() || !GetAccessoryManager()->GetAccessoryData(GetAccessoryID(), Data))
	{
		return;
	}

	const float Per100Gold = Data.Magnitude + Data.PerStack * FMath::Max(0, GetStackCount() - 1);
	const float Bonus = ComputeBonus(NewGold, Per100Gold, Data.MaxMagnitude);
	if (!FMath::IsNearlyEqual(Bonus, CurrentBonus)) // most coins don't reach the next step
	{
		CurrentBonus = Bonus;
		Stats->SetSourceModifier(TEXT("MisersTooth"), ECharacterStatType::AttackDamage, EModifierMode::Percent, Bonus);
	}
}
