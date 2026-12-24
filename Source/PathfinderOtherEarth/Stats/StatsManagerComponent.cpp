// StatsManagerComponent.cpp
// Drop into: Source/PathfinderOtherEarth/Stats/StatsManagerComponent.cpp

#include "StatsManagerComponent.h"
#include "Classes/OriginSubsystem.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UStatsManagerComponent::UStatsManagerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UStatsManagerComponent::BeginPlay()
{
	Super::BeginPlay();

	// Listen for Enchantress purchases/refunds so movement speed, health, etc. update straight away.
	if (bApplyMetaBonuses)
	{
		if (UPathfinderMetaSubsystem* Meta = GetMetaSubsystem())
		{
			Meta->OnUpgradeChanged.AddUniqueDynamic(this, &UStatsManagerComponent::HandleMetaUpgradeChanged);
		}

		// The player just woke up at camp or entered a room: make sure this life has its origin, then follow changes.
		if (UOriginSubsystem* Origins = GetOriginSubsystem())
		{
			Origins->BeginLife();
			Origins->OnOriginChanged.AddUniqueDynamic(this, &UStatsManagerComponent::HandleOriginChanged);
		}
	}
}

void UStatsManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The subsystems outlive this component, so stop listening.
	if (UPathfinderMetaSubsystem* Meta = GetMetaSubsystem())
	{
		Meta->OnUpgradeChanged.RemoveDynamic(this, &UStatsManagerComponent::HandleMetaUpgradeChanged);
	}

	if (UOriginSubsystem* Origins = GetOriginSubsystem())
	{
		Origins->OnOriginChanged.RemoveDynamic(this, &UStatsManagerComponent::HandleOriginChanged);
	}

	Super::EndPlay(EndPlayReason);
}

UOriginSubsystem* UStatsManagerComponent::GetOriginSubsystem() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UOriginSubsystem>() : nullptr;
}

void UStatsManagerComponent::HandleOriginChanged(FName OriginId)
{
	OnStatsChanged.Broadcast();
}

UPathfinderMetaSubsystem* UStatsManagerComponent::GetMetaSubsystem() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr;
}

void UStatsManagerComponent::HandleMetaUpgradeChanged(FName UpgradeId, int32 NewRank)
{
	OnStatsChanged.Broadcast();
}

void UStatsManagerComponent::InitializeStats()
{
	BaseStats.Empty();

	const FCharacterStatsRow* Row = ClassStatsRow.GetRow<FCharacterStatsRow>(TEXT("UStatsManagerComponent::InitializeStats"));
	if (!Row)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: ClassStatsRow '%s' not found in '%s' -- stats will be 0."),
			*GetNameSafe(GetOwner()),
			*ClassStatsRow.RowName.ToString(),
			ClassStatsRow.DataTable ? *ClassStatsRow.DataTable->GetName() : TEXT("None"));
		OnStatsChanged.Broadcast();
		return;
	}

	BaseStats.Add(ECharacterStatType::MaxHealth,         Row->BaseMaxHealth);
	BaseStats.Add(ECharacterStatType::Defense,           Row->BaseDefense);
	BaseStats.Add(ECharacterStatType::MovementSpeed,     Row->BaseMovementSpeed);
	BaseStats.Add(ECharacterStatType::AttackDamage,      Row->BaseAttackDamage);
	BaseStats.Add(ECharacterStatType::AttackSpeed,       Row->BaseAttackSpeed);
	BaseStats.Add(ECharacterStatType::CriticalRate,      Row->BaseCritRate);
	BaseStats.Add(ECharacterStatType::CriticalDamage,    Row->BaseCritDamage);
	BaseStats.Add(ECharacterStatType::CooldownReduction, Row->BaseCooldownReduction);

	SprintMultiplier = Row->SprintMultiplier;

	OnStatsChanged.Broadcast();
}

float UStatsManagerComponent::GetBaseStat(ECharacterStatType StatType) const
{
	const float* Found = BaseStats.Find(StatType);
	return Found ? *Found : 0.f;
}

void UStatsManagerComponent::AddModifier(ECharacterStatType StatType, EModifierMode Mode, float Amount)
{
	TMap<ECharacterStatType, float>& Target = (Mode == EModifierMode::Flat) ? FlatBonuses : PercentBonuses;
	Target.FindOrAdd(StatType) += Amount;

	OnStatsChanged.Broadcast();
}

// ----------------------------------------------------------------------
// Source modifiers (removable buffs)
// ----------------------------------------------------------------------

void UStatsManagerComponent::SetSourceModifier(FName Source, ECharacterStatType StatType, EModifierMode Mode, float Amount)
{
	if (Source.IsNone())
	{
		return;
	}

	TArray<FSourceModifier>& Mods = SourceModifiers.FindOrAdd(Source);
	for (FSourceModifier& Mod : Mods)
	{
		if (Mod.Stat == StatType && Mod.Mode == Mode)
		{
			Mod.Amount = Amount; // replace, never stack with itself
			OnStatsChanged.Broadcast();
			return;
		}
	}

	FSourceModifier NewMod;
	NewMod.Stat = StatType;
	NewMod.Mode = Mode;
	NewMod.Amount = Amount;
	Mods.Add(NewMod);
	OnStatsChanged.Broadcast();
}

void UStatsManagerComponent::RemoveSourceModifiers(FName Source)
{
	if (SourceModifiers.Remove(Source) > 0)
	{
		OnStatsChanged.Broadcast();
	}
}

bool UStatsManagerComponent::HasSourceModifiers(FName Source) const
{
	return SourceModifiers.Contains(Source);
}

float UStatsManagerComponent::GetRunBonus(ECharacterStatType Stat, EModifierMode Mode) const
{
	const TMap<ECharacterStatType, float>& Map = (Mode == EModifierMode::Flat) ? FlatBonuses : PercentBonuses;
	const float* Found = Map.Find(Stat);
	float Total = Found ? *Found : 0.f;

	for (const TPair<FName, TArray<FSourceModifier>>& Pair : SourceModifiers)
	{
		for (const FSourceModifier& Mod : Pair.Value)
		{
			if (Mod.Stat == Stat && Mod.Mode == Mode)
			{
				Total += Mod.Amount;
			}
		}
	}
	return Total;
}

// ----------------------------------------------------------------------
// Totals
// ----------------------------------------------------------------------

float UStatsManagerComponent::GetMetaBonus(ECharacterStatType Stat, EModifierMode Mode) const
{
	if (!bApplyMetaBonuses)
	{
		return 0.f;
	}

	const UPathfinderMetaSubsystem* Meta = GetMetaSubsystem();
	const UOriginSubsystem* Origins = GetOriginSubsystem();
	return (Meta ? Meta->GetStatBonus(Stat, Mode) : 0.f) + (Origins ? Origins->GetStatBonus(Stat, Mode) : 0.f);
}

float UStatsManagerComponent::GetTotalWithoutMeta(ECharacterStatType Stat) const
{
	const float Base = GetBaseStat(Stat);
	return (Base + GetRunBonus(Stat, EModifierMode::Flat)) * (1.f + GetRunBonus(Stat, EModifierMode::Percent));
}

float UStatsManagerComponent::GetTotal(ECharacterStatType Stat) const
{
	const float Base = GetBaseStat(Stat);
	const float TotalFlat = GetRunBonus(Stat, EModifierMode::Flat) + GetMetaBonus(Stat, EModifierMode::Flat);
	const float TotalPercent = GetRunBonus(Stat, EModifierMode::Percent) + GetMetaBonus(Stat, EModifierMode::Percent);

	return (Base + TotalFlat) * (1.f + TotalPercent);
}

void UStatsManagerComponent::GetStatTotal(ECharacterStatType Stat, float& Total) const
{
	Total = GetTotal(Stat);
}

FStatBreakdown UStatsManagerComponent::GetStatBreakdown(ECharacterStatType StatType) const
{
	FStatBreakdown Breakdown;
	Breakdown.Base = GetBaseStat(StatType);
	Breakdown.Total = GetTotal(StatType);

	// Accessory = what this run's modifiers (and active buffs) add; Meta = what the Enchantress and the origin perk add on top.
	// Base + Accessory + Meta always equals Total.
	const float WithoutMeta = GetTotalWithoutMeta(StatType);
	Breakdown.AccessoryBonus = WithoutMeta - Breakdown.Base;
	Breakdown.MetaBonus = Breakdown.Total - WithoutMeta;

	Breakdown.bIsPercentDisplay = IsPercentStat(StatType);
	return Breakdown;
}

void UStatsManagerComponent::ResetRunBonuses()
{
	FlatBonuses.Empty();
	PercentBonuses.Empty();
	SourceModifiers.Empty();
	OnStatsChanged.Broadcast();
}

bool UStatsManagerComponent::IsPercentStat(ECharacterStatType StatType)
{
	return StatType == ECharacterStatType::CriticalRate
		|| StatType == ECharacterStatType::CriticalDamage
		|| StatType == ECharacterStatType::CooldownReduction;
}
