// AccessoryManagerComponent.cpp
// Location: Source/PathfinderOtherEarth/Accessory/AccessoryManagerComponent.cpp

#include "Accessory/AccessoryManagerComponent.h"
#include "Accessory/AccessoryEffect.h"
#include "Stats/StatsManagerComponent.h"
#include "Items/WeaponManagerComponent.h"
#include "Skills/SkillComponent.h"
#include "Loot/PathfinderLootStatics.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"

DEFINE_LOG_CATEGORY_STATIC(LogAccessory, Log, All);

UAccessoryManagerComponent::UAccessoryManagerComponent()
{
	// Event-driven only; no Tick needed.
	PrimaryComponentTick.bCanEverTick = false;
}

bool UAccessoryManagerComponent::AddAccessory(FName AccessoryID)
{
	if (!AddCopy(AccessoryID))
	{
		return false;
	}
	OnAccessoryObtained.Broadcast(AccessoryID);
	return true;
}

bool UAccessoryManagerComponent::RestoreAccessory(FName AccessoryID)
{
	return AddCopy(AccessoryID);
}

bool UAccessoryManagerComponent::AddCopy(FName AccessoryID)
{
	const FAccessoryData* Data = FindAccessoryRow(AccessoryID);
	if (!Data)
	{
		return false;
	}

	const int32* ExistingCount = AccessoryCounts.Find(AccessoryID);
	const bool bFirstPickup = (ExistingCount == nullptr);
	const int32 CurrentCount = bFirstPickup ? 0 : *ExistingCount;

	// Respect MaxStacks (0 = unlimited).
	if (Data->MaxStacks > 0 && CurrentCount >= Data->MaxStacks)
	{
		UE_LOG(LogAccessory, Verbose, TEXT("%s is at max stacks (%d)."), *AccessoryID.ToString(), Data->MaxStacks);
		return false;
	}

	// Compute the new count once; everything below reads this same value.
	const int32 NewCount = CurrentCount + 1;
	AccessoryCounts.Add(AccessoryID, NewCount);

	if (bFirstPickup)
	{
		if (UAccessoryEffect* Effect = CreateEffect(*Data, AccessoryID))
		{
			AccessoryEffects.Add(AccessoryID, Effect);
			Effect->NotifyAcquired();
		}
	}
	else if (const TObjectPtr<UAccessoryEffect>* FoundEffect = AccessoryEffects.Find(AccessoryID))
	{
		if (*FoundEffect)
		{
			(*FoundEffect)->NotifyStackChanged(NewCount);
		}
	}

	// The Skill Component listens to this and rebuilds skill modifiers + granted tags (Skill.CanCrit).
	OnAccessoryChanged.Broadcast(AccessoryID, NewCount);
	ApplyStatModifiers(*Data, bFirstPickup);

	return true;
}

int32 UAccessoryManagerComponent::GetStackCount(FName AccessoryID) const
{
	const int32* Count = AccessoryCounts.Find(AccessoryID);
	return Count ? *Count : 0;
}

bool UAccessoryManagerComponent::HasAccessory(FName AccessoryID) const
{
	return AccessoryCounts.Contains(AccessoryID);
}

bool UAccessoryManagerComponent::GetAccessoryData(FName AccessoryID, FAccessoryData& OutData) const
{
	if (const FAccessoryData* Data = FindAccessoryRow(AccessoryID))
	{
		OutData = *Data;
		return true;
	}
	return false;
}

TArray<FName> UAccessoryManagerComponent::GetAllAccessoryIDs() const
{
	return AccessoryTable ? AccessoryTable->GetRowNames() : TArray<FName>();
}

const FAccessoryData* UAccessoryManagerComponent::FindAccessoryRow(FName AccessoryID) const
{
	if (!AccessoryTable)
	{
		UE_LOG(LogAccessory, Warning, TEXT("%s has no AccessoryTable set."), *GetName());
		return nullptr;
	}

	// FindRow logs its own warning if the row is missing.
	return AccessoryTable->FindRow<FAccessoryData>(AccessoryID, TEXT("AccessoryManagerComponent"));
}

UAccessoryEffect* UAccessoryManagerComponent::CreateEffect(const FAccessoryData& Data, FName AccessoryID)
{
	if (Data.Effect.IsNull())
	{
		return nullptr; // Pure-stat accessory.
	}

	UClass* EffectClass = Data.Effect.LoadSynchronous();
	if (!EffectClass)
	{
		UE_LOG(LogAccessory, Warning, TEXT("Could not load effect class for %s."), *AccessoryID.ToString());
		return nullptr;
	}

	// Outer = this component, so the effect gets world context through GetWorld().
	UAccessoryEffect* Effect = NewObject<UAccessoryEffect>(this, EffectClass);
	Effect->InitializeEffect(this, AccessoryID);
	return Effect;
}

void UAccessoryManagerComponent::ApplyStatModifiers(const FAccessoryData& Data, bool bFirstPickup) const
{
	if (Data.StatModifiers.IsEmpty())
	{
		return;
	}

	AActor* Owner = GetOwner();
	UStatsManagerComponent* Stats = Owner ? Owner->FindComponentByClass<UStatsManagerComponent>() : nullptr;
	if (!Stats)
	{
		UE_LOG(LogAccessory, Warning, TEXT("%s: owner has no StatsManagerComponent."), *GetName());
		return;
	}

	for (const FStatModifier& Mod : Data.StatModifiers)
	{
		const float Amount = bFirstPickup ? Mod.BaseValue : Mod.PerStackValue;
		Stats->AddModifier(Mod.StatType, Mod.Mode, Amount);
	}
}

// ----------------------------------------------------------------------------
// Combat
// ----------------------------------------------------------------------------

float UAccessoryManagerComponent::GetOutgoingDamageMultiplier(const FDamageInfo& Hit, const AActor* Target) const
{
	float Bonus = 0.f;
	float Multiplier = 1.f;
	for (const TPair<FName, TObjectPtr<UAccessoryEffect>>& Pair : AccessoryEffects)
	{
		if (const UAccessoryEffect* Effect = Pair.Value)
		{
			Bonus += Effect->GetDamageBonus(Hit, Target);
			Multiplier *= Effect->GetDamageMultiplier(Hit, Target);
		}
	}
	return FMath::Max(0.f, (1.f + Bonus) * Multiplier);
}

void UAccessoryManagerComponent::NotifyHitLanded(AActor* Target, const FDamageInfo& Hit, float FinalDamage)
{
	for (const TPair<FName, TObjectPtr<UAccessoryEffect>>& Pair : AccessoryEffects)
	{
		if (Pair.Value)
		{
			Pair.Value->NotifyHitLanded(Target, Hit, FinalDamage);
		}
	}
}

void UAccessoryManagerComponent::NotifyKill(AActor* Victim)
{
	for (const TPair<FName, TObjectPtr<UAccessoryEffect>>& Pair : AccessoryEffects)
	{
		if (Pair.Value)
		{
			Pair.Value->NotifyKill(Victim);
		}
	}
}

// ----------------------------------------------------------------------------
// Requirements
// ----------------------------------------------------------------------------

FGameplayTagContainer UAccessoryManagerComponent::GetGrantedTags() const
{
	FGameplayTagContainer Tags;
	if (!AccessoryTable)
	{
		return Tags;
	}
	for (const TPair<FName, int32>& Held : AccessoryCounts)
	{
		if (Held.Value <= 0)
		{
			continue;
		}
		if (const FAccessoryData* Row = AccessoryTable->FindRow<FAccessoryData>(Held.Key, TEXT("GetGrantedTags"), false))
		{
			Tags.AppendTags(Row->GrantedTags);
		}
	}
	return Tags;
}

bool UAccessoryManagerComponent::MeetsRequirementsInternal(FName RowName, const FAccessoryData& Row, const FGameplayTagContainer& PlayerTags) const
{
	// Max Stacks reached: leaves the pool (Ars Letalis is Max Stacks 1).
	if (Row.MaxStacks > 0 && GetStackCount(RowName) >= Row.MaxStacks)
	{
		return false;
	}

	const AActor* Owner = GetOwner();

	// Class-specific accessories.
	if (Row.AllowedClasses.Num() > 0)
	{
		const UWeaponManagerComponent* Weapons = Owner ? Owner->FindComponentByClass<UWeaponManagerComponent>() : nullptr;
		if (!Weapons || !Row.AllowedClasses.Contains(Weapons->GetCurrentClass()))
		{
			return false;
		}
	}

	// Subclass-specific accessories (no subclass yet = can't roll).
	if (Row.AllowedSubclasses.Num() > 0)
	{
		const USkillComponent* Skills = Owner ? Owner->FindComponentByClass<USkillComponent>() : nullptr;
		if (!Skills || !Row.AllowedSubclasses.Contains(Skills->GetCurrentSubclass()))
		{
			return false;
		}
	}

	// Conditional accessories: needs every Required Tag (an empty container always passes).
	return PlayerTags.HasAll(Row.RequiredTags);
}

bool UAccessoryManagerComponent::MeetsRequirements(FName AccessoryID) const
{
	const FAccessoryData* Row = AccessoryTable
		? AccessoryTable->FindRow<FAccessoryData>(AccessoryID, TEXT("MeetsRequirements"), false)
		: nullptr;
	return Row && MeetsRequirementsInternal(AccessoryID, *Row, GetGrantedTags());
}

FName UAccessoryManagerComponent::RollChestAccessory(EItemRarity Rarity, const TArray<FName>& Exclude)
{
	return RollAvailableAccessory(Rarity, /*bShop*/ false, EShopCategory::None, Exclude);
}

FName UAccessoryManagerComponent::RollShopAccessory(EItemRarity Rarity, EShopCategory ShopCategory, const TArray<FName>& Exclude)
{
	return RollAvailableAccessory(Rarity, /*bShop*/ true, ShopCategory, Exclude);
}

FName UAccessoryManagerComponent::RollAvailableAccessory(EItemRarity Rarity, bool bShop, EShopCategory ShopCategory, const TArray<FName>& Exclude) const
{
	if (!AccessoryTable)
	{
		UE_LOG(LogAccessory, Warning, TEXT("%s: Roll %s Accessory has no AccessoryTable."), *GetName(), bShop ? TEXT("Shop") : TEXT("Chest"));
		return NAME_None;
	}

	// Gather the player's tags once, not once per row.
	const FGameplayTagContainer PlayerTags = GetGrantedTags();

	// Same as the old roll: start at the rolled tier, step down toward Common until something is available.
	for (int32 Tier = static_cast<int32>(Rarity); Tier >= static_cast<int32>(EItemRarity::Common); --Tier)
	{
		TArray<FName> Candidates;
		TArray<float> Weights;

		AccessoryTable->ForeachRow<FAccessoryData>(TEXT("RollAvailableAccessory"),
			[&](const FName& RowName, const FAccessoryData& Row)
			{
				const bool bInPool = bShop ? (Row.bInShopPool && Row.ShopCategory == ShopCategory) : Row.bInChestPool;
				if (!bInPool || static_cast<int32>(Row.Rarity) != Tier || Row.DropWeight <= 0.f || Exclude.Contains(RowName))
				{
					return;
				}
				if (!MeetsRequirementsInternal(RowName, Row, PlayerTags))
				{
					return;
				}
				Candidates.Add(RowName);
				Weights.Add(Row.DropWeight);
			});

		const int32 Index = UPathfinderLootStatics::WeightedPick(Weights);
		if (Candidates.IsValidIndex(Index))
		{
			return Candidates[Index];
		}
	}

	UE_LOG(LogAccessory, Warning, TEXT("Roll %s Accessory: nothing available at or below the rolled rarity."), bShop ? TEXT("Shop") : TEXT("Chest"));
	return NAME_None;
}
