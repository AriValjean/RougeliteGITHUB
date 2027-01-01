// HealthComponent.cpp
// Drop into: Source/PathfinderOtherEarth/Combat/HealthComponent.cpp

#include "HealthComponent.h"
#include "Combat/StatusEffectComponent.h"

#include "GameFramework/Actor.h"
#include "Accessory/AccessoryManagerComponent.h"
#include "Stats/StatsManagerComponent.h"
#include "Skills/SkillComponent.h"
#include "Skills/ClassPassive.h"
#include "Skills/Skill_Secondary.h"
#include "Combat/DamageDebug.h"
#include "EnemyAI/EnemyShieldComponent.h"
#include "Meta/PathfinderMetaSubsystem.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "Enemies/EnemyInfoComponent.h"
#include "GameFramework/Pawn.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogHealth, Log, All);

namespace
{
	/** True while the owner's skill component has State.Invincible (e.g. dash i-frames). */
	bool IsSkillInvincible(const AActor* Owner)
	{
		const USkillComponent* Skills = Owner ? Owner->FindComponentByClass<USkillComponent>() : nullptr;
		return Skills && Skills->IsInvincible();
	}

	/** True while the owner's skill component has State.Undying (Last Rites): health can't go below 1. */
	bool IsSkillUndying(const AActor* Owner)
	{
		const USkillComponent* Skills = Owner ? Owner->FindComponentByClass<USkillComponent>() : nullptr;
		return Skills && Skills->HasStateTag(TAG_State_Undying);
	}

	/** The attacker's accessories. None for enemies, and for damage someone does to themselves. */
	UAccessoryManagerComponent* FindAttackerAccessories(const AActor* Attacker, const AActor* Victim)
	{
		return Attacker && Attacker != Victim ? Attacker->FindComponentByClass<UAccessoryManagerComponent>() : nullptr;
	}
}

UHealthComponent::UHealthComponent()
{
	// Event-driven: nothing to do every frame.
	PrimaryComponentTick.bCanEverTick = false;
}

UHealthComponent* UHealthComponent::FindHealthComponent(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UHealthComponent>() : nullptr;
}

// ----------------------------------------------------------------------
// Lifetime
// ----------------------------------------------------------------------

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	// FindComponentByClass also finds Blueprint children (BPC_StatsManager, BPC_EnemyStatsManager).
	StatsComponent = GetOwner() ? GetOwner()->FindComponentByClass<UStatsManagerComponent>() : nullptr;

	if (!StatsComponent)
	{
		UE_LOG(LogHealth, Warning, TEXT("%s: owner %s has no StatsManagerComponent, Max Health and Defense stay 0."),
			*GetNameSafe(this), *GetNameSafe(GetOwner()));
		return;
	}

	// Whichever order the components start in, health ends up correct:
	// - stats already loaded: this first recalc picks them up (0 -> 200 max also fills current to 200)
	// - stats load later: InitializeStats fires On Stats Changed, which lands in HandleStatsChanged.
	StatsComponent->OnStatsChanged.AddDynamic(this, &UHealthComponent::HandleStatsChanged);
	RecalculateDefensiveStats();
}

void UHealthComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (StatsComponent)
	{
		StatsComponent->OnStatsChanged.RemoveDynamic(this, &UHealthComponent::HandleStatsChanged);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DefianceInvulnerabilityTimer);
		World->GetTimerManager().ClearTimer(BarrierDecayTimer);
	}

	Super::EndPlay(EndPlayReason);
}

void UHealthComponent::HandleStatsChanged()
{
	RecalculateDefensiveStats();
}

// ----------------------------------------------------------------------
// Stats
// ----------------------------------------------------------------------

void UHealthComponent::RecalculateDefensiveStats()
{
	if (!StatsComponent)
	{
		return;
	}

	float NewMaxHealth = 0.f;
	StatsComponent->GetStatTotal(ECharacterStatType::MaxHealth, NewMaxHealth);
	StatsComponent->GetStatTotal(ECharacterStatType::Defense, Defense);

	// Components start in no guaranteed order. Until the stats component has loaded its row
	// (base Max Health > 0), any total is incomplete (e.g. only accessory bonuses), so ignore it.
	const bool bStatsLoaded = StatsComponent->GetStatBreakdown(ECharacterStatType::MaxHealth).Base > 0.f;
	if (!bStatsLoaded)
	{
		return;
	}

	// First real load = setting health up, not "gaining" max health.
	// Use a restore that arrived early (run-state load), otherwise start full.
	if (!bHealthInitialized)
	{
		bHealthInitialized = true;
		MaxHealth = NewMaxHealth;
		CurrentHealth = PendingRestoredHealth >= 0.f
			? FMath::Clamp(PendingRestoredHealth, FMath::Min(1.f, MaxHealth), MaxHealth)
			: MaxHealth;
		PendingRestoredHealth = -1.f;

		BroadcastHealthChanged();
		return;
	}

	// After that: carry the change in max health into current health, so +Max Health items also heal.
	// This writes MaxHealth (never a base value), so repeated calls don't compound.
	const float Delta = NewMaxHealth - MaxHealth;
	MaxHealth = NewMaxHealth;

	if (!bIsDead)
	{
		// Losing max health never kills: keep at least 1 health while alive.
		const float MinWhileAlive = FMath::Min(1.f, MaxHealth);
		CurrentHealth = FMath::Clamp(CurrentHealth + Delta, MinWhileAlive, MaxHealth);
	}

	BroadcastHealthChanged();
}

void UHealthComponent::RestoreCurrentHealth(float NewCurrentHealth)
{
	if (bIsDead)
	{
		return;
	}

	// Stats not loaded yet: hold the value and apply it when they are (see RecalculateDefensiveStats).
	if (!bHealthInitialized)
	{
		PendingRestoredHealth = NewCurrentHealth;
		return;
	}

	CurrentHealth = FMath::Clamp(NewCurrentHealth, FMath::Min(1.f, MaxHealth), MaxHealth);
	BroadcastHealthChanged();
}

float UHealthComponent::SpendHealth(float Amount)
{
	if (bIsDead || Amount <= 0.f || !bHealthInitialized)
	{
		return CurrentHealth;
	}
	// A cost never kills: stop at 1 HP (or keep what's left if already below 1).
	const float Floor = FMath::Min(1.f, CurrentHealth);
	CurrentHealth = FMath::Max(CurrentHealth - Amount, Floor);

	if (PathfinderDamageDebug::IsEnabled())
	{
		PathfinderDamageDebug::Print(FString::Printf(TEXT("[Cost] %s paid %.1f health (now %.1f)"),
			*GetNameSafe(GetOwner()), Amount, CurrentHealth), FColor::Red);
	}

	BroadcastHealthChanged();
	return CurrentHealth;
}

void UHealthComponent::SetInvincible(bool bNewInvincible)
{
	bIsInvincible = bNewInvincible;
}

// ----------------------------------------------------------------------
// Damage & healing
// ----------------------------------------------------------------------

bool UHealthComponent::TakeDamage(const FDamageInfo& IncomingHit, float& FinalDamage)
{
	FinalDamage = 0.f;

	if (bIsDead || IncomingHit.Amount <= 0.f)
	{
		return false;
	}

	// The attacker's accessories change the hit before it lands ("+40% to healthy enemies"). Damage dealt by an accessory gets none.
	FDamageInfo DamageInfo = IncomingHit;
	UClassPassive* Passive = nullptr;
	USkill_Secondary* Precision = nullptr;
	if (DamageInfo.Instigator && DamageInfo.Instigator != GetOwner() &&
		(DamageInfo.Source == EHitSource::WeaponMelee || DamageInfo.Source == EHitSource::WeaponRanged || DamageInfo.Source == EHitSource::Skill))
	{
		if (auto* Skills = DamageInfo.Instigator->FindComponentByClass<USkillComponent>())
		{
			Passive = Skills->GetPassive();
			if (Passive) DamageInfo.Amount *= Passive->Multiplier(GetOwner());
			Precision = Cast<USkill_Secondary>(Skills->GetSkill(ESkillSlot::Secondary));
			if (Precision)
			{
				DamageInfo.Amount *= Precision->PrecisionMultiplier(GetOwner());
			}
		}
	}
	UAccessoryManagerComponent* Accessories = FindAttackerAccessories(DamageInfo.Instigator, GetOwner());
	const bool bFromAccessory = DamageInfo.Source == EHitSource::Accessory;
	if (Accessories && !bFromAccessory)
	{
		DamageInfo.AccessoryMultiplier = Accessories->GetOutgoingDamageMultiplier(DamageInfo, GetOwner());
		DamageInfo.Amount *= DamageInfo.AccessoryMultiplier;
	}

	// Marks / vulnerability on this target (e.g. Marked Dagger +20%).
	const float TakenMultiplier = GetDamageTakenMultiplier();

	// RoR2-style diminishing returns: 100 Defense = half damage. Negative Defense is treated as 0.
	// Armor Break lowers Defense first (Get Effective Defense).
	const float SafeDefense = FMath::Max(GetEffectiveDefense(), 0.f);
	const float DefenseFactor = 100.f / (SafeDefense + 100.f);
	const float WouldBeDamage = DamageInfo.Amount * TakenMultiplier * DefenseFactor;

	// Invincible (manual / revive window, or skill i-frames: State.Invincible, Divine Shield): no damage,
	// but report what the hit would have done (Divine Shield stores it).
	if (IsInvincible() || IsSkillInvincible(GetOwner()))
	{
		OnDamageBlocked.Broadcast(DamageInfo, WouldBeDamage);
		return false;
	}

	// Tank shield: stops normal shots from the front. Heavy hits break it and go through.
	if (UEnemyShieldComponent* Shield = GetOwner() ? GetOwner()->FindComponentByClass<UEnemyShieldComponent>() : nullptr)
	{
		if (Shield->HandleIncomingHit(DamageInfo))
		{
			OnDamageBlocked.Broadcast(DamageInfo, WouldBeDamage);
			return false;
		}
	}

	if (Precision && WouldBeDamage > 0.f)
	{
		Precision->ConsumePrecision(GetOwner(), WouldBeDamage, DamageInfo.bIsCritical);
	}
	FinalDamage = WouldBeDamage;

	if (PathfinderDamageDebug::IsEnabled())
	{
		PathfinderDamageDebug::Print(FString::Printf(
			TEXT("[Hit] %s <- %s%s: incoming %.1f%s x accessories %.2f x taken %.2f x defense %.2f (Def %.0f) = %.1f"),
			*GetNameSafe(GetOwner()), *GetNameSafe(DamageInfo.Instigator), bFromAccessory ? TEXT(" (ACCESSORY)") : TEXT(""), IncomingHit.Amount,
			DamageInfo.bIsCritical ? TEXT(" (CRIT)") : TEXT(""), DamageInfo.AccessoryMultiplier, TakenMultiplier, DefenseFactor, SafeDefense, FinalDamage),
			FColor::Orange);
	}

	// Barrier soaks the hit first (after Defense); only the rest reaches health.
	const float BeforeHealth = CurrentHealth;
	float HealthDamage = FinalDamage;
	if (Barrier > 0.f)
	{
		const float Absorbed = FMath::Min(Barrier, HealthDamage);
		HealthDamage -= Absorbed;
		SetBarrier(Barrier - Absorbed);
	}

	// Never below 0, so health bars and run-state saves don't see negative health.
	CurrentHealth = FMath::Max(CurrentHealth - HealthDamage, 0.f);

	// Last Rites: can't drop below 1 HP while it lasts.
	if (CurrentHealth <= 0.f && IsSkillUndying(GetOwner()))
	{
		CurrentHealth = FMath::Min(1.f, MaxHealth);
	}

	if (auto* Defender = GetOwner()->FindComponentByClass<USkillComponent>(); Defender && Defender->GetPassive())
		Defender->GetPassive()->Received(BeforeHealth - CurrentHealth, FinalDamage - HealthDamage);
	if (Passive && FinalDamage > 0.f) Passive->Hit(GetOwner(), DamageInfo, FinalDamage);
	if (const APawn* Pawn = Cast<APawn>(GetOwner()); Pawn && Pawn->IsPlayerControlled()
		&& CurrentHealth > 0.f && FinalDamage > 0.f && DamageInfo.DamageResponse == EDamageResponse::Stagger)
	{
		if (auto* Status = UStatusEffectComponent::FindStatusEffects(GetOwner()))
			Status->ApplyStagger(TEXT("IncomingStagger"));
	}
	OnDamaged.Broadcast(DamageInfo, FinalDamage);

	// Tell the attacker it dealt damage (lifesteal).
	if (FinalDamage > 0.f && DamageInfo.Instigator)
	{
		if (UHealthComponent* Attacker = FindHealthComponent(DamageInfo.Instigator); Attacker && Attacker != this)
		{
			Attacker->OnDealtDamage.Broadcast(GetOwner(), DamageInfo, FinalDamage);
		}
	}

	// Lethal hit: try Death Defiance before dying.
	if (CurrentHealth <= 0.f && TryDeathDefiance())
	{
		BroadcastHealthChanged();
		return true;
	}

	BroadcastHealthChanged();

	const bool bKilled = CurrentHealth <= 0.f;
	if (bKilled)
	{
		bIsDead = true;
		if (DamageInfo.Instigator && DamageInfo.Instigator != GetOwner())
		{
			auto* KillerSkills = DamageInfo.Instigator->FindComponentByClass<USkillComponent>();
			if (KillerSkills && KillerSkills->GetPassive()) KillerSkills->GetPassive()->Kill(GetOwner(), &DamageInfo);
		}
		ClearModifiersOnDeath(); // marks, armor break, weaken end on death
		ReportPlayerDeath(DamageInfo.Instigator, false);
		OnDeath.Broadcast(DamageInfo.Instigator);
	}

	// Last, when this hit is completely done: an accessory may answer with damage of its own.
	if (Accessories)
	{
		if (!bFromAccessory)
		{
			Accessories->NotifyHitLanded(GetOwner(), DamageInfo, FinalDamage);
		}
		if (bKilled)
		{
			Accessories->NotifyKill(GetOwner());
		}
	}

	return true;
}

void UHealthComponent::Kill(AActor* Killer)
{
	if (bIsDead)
	{
		return;
	}

	CurrentHealth = 0.f;
	bIsDead = true;
	if (auto* Skills = Killer ? Killer->FindComponentByClass<USkillComponent>() : nullptr; Skills && Skills->GetPassive())
		Skills->GetPassive()->Kill(GetOwner(), nullptr);
	ClearModifiersOnDeath();
	BroadcastHealthChanged();
	ReportPlayerDeath(Killer, !UEnemyInfoComponent::FindEnemyInfo(Killer)); // the pause menu's Abandon Run ends up here
	OnDeath.Broadcast(Killer);

	if (UAccessoryManagerComponent* Accessories = FindAttackerAccessories(Killer, GetOwner()))
	{
		Accessories->NotifyKill(GetOwner());
	}
}

void UHealthComponent::ReportPlayerDeath(const AActor* Killer, bool bGaveUp) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const UGameInstance* GI = Pawn && Pawn->IsPlayerControlled() ? Pawn->GetGameInstance() : nullptr;
	if (URoomFlowSubsystem* RoomFlow = GI ? GI->GetSubsystem<URoomFlowSubsystem>() : nullptr)
	{
		RoomFlow->NotifyPlayerDied(Killer, bGaveUp);
	}
}

bool UHealthComponent::TryDeathDefiance()
{
	if (!bCanUseDeathDefiance)
	{
		return false;
	}

	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UPathfinderMetaSubsystem* Meta = GI ? GI->GetSubsystem<UPathfinderMetaSubsystem>() : nullptr;
	if (!Meta || !Meta->TryConsumeDeathDefiance())
	{
		return false;
	}

	// Revive at the configured fraction of max health (Project Settings > Game > Meta Progression).
	CurrentHealth = FMath::Max(MaxHealth * Meta->GetDeathDefianceHealFraction(), FMath::Min(1.f, MaxHealth));

	// Short invulnerability so the same attack (or a follow-up) can't kill straight away.
	const float InvulnTime = Meta->GetDeathDefianceInvulnerabilityTime();
	if (InvulnTime > 0.f)
	{
		bDefianceInvulnerable = true;
		GetWorld()->GetTimerManager().SetTimer(DefianceInvulnerabilityTimer, this, &UHealthComponent::EndDefianceInvulnerability, InvulnTime, false);
	}

	UE_LOG(LogHealth, Log, TEXT("%s: Death Defiance used, revived at %.0f health (%d charges left)."),
		*GetNameSafe(GetOwner()), CurrentHealth, Meta->GetDeathDefianceRemaining());

	OnDeathDefied.Broadcast(Meta->GetDeathDefianceRemaining());
	return true;
}

void UHealthComponent::EndDefianceInvulnerability()
{
	bDefianceInvulnerable = false;
}

float UHealthComponent::Heal(float Amount)
{
	if (bIsDead || Amount <= 0.f)
	{
		return CurrentHealth;
	}

	// Weaken (healing reduction) lowers every heal.
	const float Multiplier = GetHealingMultiplier();
	const float FinalHeal = Amount * Multiplier;

	if (PathfinderDamageDebug::IsEnabled())
	{
		PathfinderDamageDebug::Print(FString::Printf(TEXT("[Heal] %s: %.1f x healing %.2f = %.1f"),
			*GetNameSafe(GetOwner()), Amount, Multiplier, FinalHeal), FColor::Green);
	}

	if (FinalHeal <= 0.f)
	{
		return CurrentHealth;
	}
	CurrentHealth = FMath::Min(CurrentHealth + FinalHeal, MaxHealth);
	BroadcastHealthChanged();
	return CurrentHealth;
}

// ----------------------------------------------------------------------
// Getters / helpers
// ----------------------------------------------------------------------

float UHealthComponent::GetHealthPercent() const
{
	return MaxHealth > 0.f ? CurrentHealth / MaxHealth : 0.f;
}

void UHealthComponent::BroadcastHealthChanged()
{
	OnHealthChanged.Broadcast(this, CurrentHealth, MaxHealth);
}

// ----------------------------------------------------------------------
// Damage taken modifiers
// ----------------------------------------------------------------------

void UHealthComponent::SetDamageTakenModifier(FName Source, float Bonus)
{
	if (Source.IsNone() || bIsDead)
	{
		return;
	}
	DamageTakenModifiers.Add(Source, Bonus);
	OnDamageTakenModifiersChanged.Broadcast();
}

void UHealthComponent::RemoveDamageTakenModifier(FName Source)
{
	if (DamageTakenModifiers.Remove(Source) > 0)
	{
		OnDamageTakenModifiersChanged.Broadcast();
	}
}

bool UHealthComponent::HasDamageTakenModifier(FName Source) const
{
	return DamageTakenModifiers.Contains(Source);
}

float UHealthComponent::GetDamageTakenMultiplier() const
{
	float Multiplier = 1.f;
	for (const TPair<FName, float>& Pair : DamageTakenModifiers)
	{
		Multiplier += Pair.Value;
	}
	return FMath::Max(0.f, Multiplier);
}

// ----------------------------------------------------------------------
// Defense reduction (Armor Break) / healing reduction (Weaken)
// ----------------------------------------------------------------------

float UHealthComponent::GetStrongest(const TMap<FName, float>& Map)
{
	float Strongest = 0.f;
	for (const TPair<FName, float>& Pair : Map)
	{
		Strongest = FMath::Max(Strongest, Pair.Value);
	}
	return FMath::Clamp(Strongest, 0.f, 1.f);
}

void UHealthComponent::SetDefenseReduction(FName Source, float Percent)
{
	if (Source.IsNone() || bIsDead)
	{
		return;
	}
	DefenseReductions.Add(Source, FMath::Clamp(Percent, 0.f, 1.f));
}

void UHealthComponent::RemoveDefenseReduction(FName Source)
{
	DefenseReductions.Remove(Source);
}

float UHealthComponent::GetEffectiveDefense() const
{
	return Defense * (1.f - GetStrongest(DefenseReductions));
}

void UHealthComponent::SetHealingReduction(FName Source, float Percent)
{
	if (Source.IsNone() || bIsDead)
	{
		return;
	}
	HealingReductions.Add(Source, FMath::Clamp(Percent, 0.f, 1.f));
}

void UHealthComponent::RemoveHealingReduction(FName Source)
{
	HealingReductions.Remove(Source);
}

float UHealthComponent::GetHealingMultiplier() const
{
	return 1.f - GetStrongest(HealingReductions);
}

void UHealthComponent::ClearModifiersOnDeath()
{
	ClearBarrier();
	DamageTakenModifiers.Reset();
	DefenseReductions.Reset();
	HealingReductions.Reset();
	OnDamageTakenModifiersChanged.Broadcast();
}

// ----------------------------------------------------------------------
// Barrier
// ----------------------------------------------------------------------

float UHealthComponent::GetMaxBarrier() const
{
	return FMath::Max(0.f, MaxHealth * MaxBarrierFraction);
}

float UHealthComponent::GetBarrierPercentOfHealth() const
{
	return MaxHealth > 0.f ? Barrier / MaxHealth : 0.f;
}

float UHealthComponent::AddBarrier(float Amount)
{
	if (bIsDead || Amount <= 0.f)
	{
		return Barrier;
	}
	SetBarrier(FMath::Min(Barrier + Amount, GetMaxBarrier()));

	// Restart the fade: nothing fades until Barrier Decay Delay after the last gain.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(BarrierDecayTimer, this, &UHealthComponent::TickBarrierDecay,
			BarrierDecayInterval, /*bLoop*/ true, FMath::Max(BarrierDecayDelay, 0.01f));
	}
	return Barrier;
}

void UHealthComponent::ClearBarrier()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BarrierDecayTimer);
	}
	SetBarrier(0.f);
}

void UHealthComponent::TickBarrierDecay()
{
	const float Loss = MaxHealth * BarrierDecayPerSecond * BarrierDecayInterval;
	SetBarrier(Barrier - Loss);
	if (Barrier <= 0.f)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(BarrierDecayTimer);
		}
	}
}

void UHealthComponent::SetBarrier(float NewBarrier)
{
	NewBarrier = FMath::Max(0.f, NewBarrier);
	if (FMath::IsNearlyEqual(NewBarrier, Barrier))
	{
		return;
	}
	Barrier = NewBarrier;
	OnBarrierChanged.Broadcast(Barrier, GetMaxBarrier());
}
