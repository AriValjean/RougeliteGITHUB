#include "Skills/ClassPassive.h"
#include "Skills/SkillComponent.h"
#include "Skills/SkillBase.h"
#include "Skills/Skill_MarkedDagger.h"
#include "Combat/HealthComponent.h"
#include "Stats/StatsManagerComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

UPassive_Opportunist::UPassive_Opportunist()
{
	Title = NSLOCTEXT("ClassPassive", "Opportunist", "Opportunist");
	Description = NSLOCTEXT("ClassPassive", "OpportunistText", "After dashing, damage an enemy to expose it to follow-up damage.");
	Amount = 0.150f;
	Duration = 3.f;
	Window = 1.50f;
}

UPassive_SilentExecution::UPassive_SilentExecution()
{
	Title = NSLOCTEXT("ClassPassive", "SilentExecution", "Silent Execution");
	Description = NSLOCTEXT("ClassPassive", "SilentExecutionText", "Killing a marked enemy grants stealth.");
	Amount = 0.000f;
	Duration = 2.f;
}

UPassive_SecondWind::UPassive_SecondWind()
{
	Title = NSLOCTEXT("ClassPassive", "SecondWind", "Second Wind");
	Description = NSLOCTEXT("ClassPassive", "SecondWindText", "Each enemy crossed by your dash shortens both Basic cooldowns.");
	Amount = 0.500f;
}

UPassive_KitingInstinct::UPassive_KitingInstinct()
{
	Title = NSLOCTEXT("ClassPassive", "KitingInstinct", "Kiting Instinct");
	Description = NSLOCTEXT("ClassPassive", "KitingInstinctText", "Dash away from an enemy and damage it to empower follow-up hits.");
	Amount = 0.200f;
	Duration = 3.f;
	Window = 1.50f;
}

UPassive_CircularMovement::UPassive_CircularMovement()
{
	Title = NSLOCTEXT("ClassPassive", "CircularMovement", "Circular Movement");
	Description = NSLOCTEXT("ClassPassive", "CircularMovementText", "Hit two different enemies with one weapon attack to gain attack speed.");
	Amount = 0.150f;
	Duration = 3.f;
}

UPassive_FanRhythm::UPassive_FanRhythm()
{
	Title = NSLOCTEXT("ClassPassive", "FanRhythm", "Fan Rhythm");
	Description = NSLOCTEXT("ClassPassive", "FanRhythmText", "Opening the fan grants attack speed. Closing it grants movement speed.");
	Amount = 0.150f;
	Duration = 2.f;
}

UPassive_SpellExposure::UPassive_SpellExposure()
{
	Title = NSLOCTEXT("ClassPassive", "SpellExposure", "Spell Exposure");
	Description = NSLOCTEXT("ClassPassive", "SpellExposureText", "Skill kills reduce the remaining cooldown of the killing skill.");
	Amount = 0.150f;
}

UPassive_BattleCasting::UPassive_BattleCasting()
{
	Title = NSLOCTEXT("ClassPassive", "BattleCasting", "Battle Casting");
	Description = NSLOCTEXT("ClassPassive", "BattleCastingText", "Weapon hits shorten both Basic cooldowns, with an internal cooldown.");
	Amount = 0.500f;
	Window = 1.00f;
}

UPassive_FlowState::UPassive_FlowState()
{
	Title = NSLOCTEXT("ClassPassive", "FlowState", "Flow State");
	Description = NSLOCTEXT("ClassPassive", "FlowStateText", "Hits build attack speed and movement speed. Taking health damage clears the stacks.");
	Amount = 0.020f;
	MaxStacks = 5;
}

UPassive_BattleResolve::UPassive_BattleResolve()
{
	Title = NSLOCTEXT("ClassPassive", "BattleResolve", "Battle Resolve");
	Description = NSLOCTEXT("ClassPassive", "BattleResolveText", "Gain attack damage each second near enemies, up to five stacks.");
	Amount = 0.030f;
	MaxStacks = 5;
	Radius = 500.f;
}

UPassive_DivineRevelation::UPassive_DivineRevelation()
{
	Title = NSLOCTEXT("ClassPassive", "DivineRevelation", "Divine Revelation");
	Description = NSLOCTEXT("ClassPassive", "DivineRevelationText", "Barrier absorption empowers your next weapon attack.");
	Amount = 0.250f;
}

UPassive_BloodCovenant::UPassive_BloodCovenant()
{
	Title = NSLOCTEXT("ClassPassive", "BloodCovenant", "Blood Covenant");
	Description = NSLOCTEXT("ClassPassive", "BloodCovenantText", "Weapon and skill damage heal you for a share of the damage dealt.");
	Amount = 0.050f;
}

void UClassPassive::Equip(USkillComponent* Component, FName KitName)
{
	Skills = Component;
	Kit = KitName;
	if (Kit == TEXT("Warrior"))
	{
		Component->GetWorld()->GetTimerManager().SetTimer(Timer, this, &UClassPassive::WarriorTick, 1.f, true);
	}
}
void UClassPassive::ClearStats()
{
	if (Skills.IsValid())
	{
		if (auto* Stats = Skills->GetOwner()->FindComponentByClass<UStatsManagerComponent>())
			Stats->RemoveSourceModifiers(TEXT("ClassPassive"));
	}
}
void UClassPassive::Reset()
{
	if (Skills.IsValid() && Skills->GetWorld()) Skills->GetWorld()->GetTimerManager().ClearTimer(Timer);
	ClearStats();
	Skills.Reset();
}
void UClassPassive::SetStat(ECharacterStatType Stat, float Value)
{
	if (auto* Stats = Skills->GetOwner()->FindComponentByClass<UStatsManagerComponent>())
		Stats->SetSourceModifier(TEXT("ClassPassive"), Stat, EModifierMode::Percent, Value);
}
void UClassPassive::TimedStat(ECharacterStatType Stat)
{
	ClearStats();
	if (Duration <= 0.f) return;
	SetStat(Stat, Amount);
	Skills->GetWorld()->GetTimerManager().SetTimer(Timer, this, &UClassPassive::ClearStats, Duration, false);
}
void UClassPassive::WarriorTick()
{
	auto* Owner = Skills->GetOwner();
	TArray<FOverlapResult> Hits;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BattleResolve), false, Owner);
	Owner->GetWorld()->OverlapMultiByObjectType(Hits, Owner->GetActorLocation(), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(FMath::Max(1.f, Radius)), Params);
	bool bNear = false;
	for (const auto& Hit : Hits)
	{
		auto* Pawn = Cast<APawn>(Hit.GetActor());
		auto* Health = UHealthComponent::FindHealthComponent(Pawn);
		if (Pawn && !Pawn->IsPlayerControlled() && Health && !Health->IsDead()) { bNear = true; break; }
	}
	const int32 Next = bNear ? FMath::Min(Stacks + 1, MaxStacks) : 0;
	if (Next != Stacks)
	{
		Stacks = Next;
		SetStat(ECharacterStatType::AttackDamage, Stacks * Amount);
	}
}
void UClassPassive::DashStarted()
{
	DashOrigin = Skills->GetOwner()->GetActorLocation();
	DashUntil = -1.;
	bDashing = true;
}
void UClassPassive::DashEnded()
{
	if (!bDashing) return;
	bDashing = false;
	DashEnd = Skills->GetOwner()->GetActorLocation();
	DashUntil = Skills->GetWorld()->GetTimeSeconds() + Window;
}
void UClassPassive::CutBasics()
{
	Skills->ReduceCooldown(ESkillSlot::Basic, Amount);
	Skills->ReduceCooldown(ESkillSlot::Secondary, Amount);
}
void UClassPassive::DashCrossed()
{
	if (Kit == TEXT("Daredevil")) CutBasics();
}
void UClassPassive::FanChanged(bool bClosed)
{
	if (Kit == TEXT("Deadeye")) TimedStat(bClosed ? ECharacterStatType::MovementSpeed : ECharacterStatType::AttackSpeed);
}
void UClassPassive::Received(float HealthLost, float Absorbed)
{
	if (Kit == TEXT("Paladin") && Absorbed > 0.f) bEmpowered = true;
	if (Kit == TEXT("Monk") && HealthLost > 0.f && Stacks > 0) { Stacks = 0; ClearStats(); }
}
float UClassPassive::StartWeaponAttack()
{
	if (!bEmpowered) return 1.f;
	bEmpowered = false;
	return 1.f + Amount;
}
float UClassPassive::Multiplier(AActor* Target) const
{
	const double* Until = Exposed.Find(Target);
	return Until && *Until > Skills->GetWorld()->GetTimeSeconds() ? 1.f + Amount : 1.f;
}
void UClassPassive::Hit(AActor* Target, const FDamageInfo& Info, float Damage)
{
	const double Now = Skills->GetWorld()->GetTimeSeconds();
	const bool bWeapon = Info.Source == EHitSource::WeaponMelee || Info.Source == EHitSource::WeaponRanged;
	if (!bWeapon && Info.Source != EHitSource::Skill) return;
	if (Kit == TEXT("Rogue") || Kit == TEXT("Ranger"))
	{
		for (auto It = Exposed.CreateIterator(); It; ++It)
			if (!It.Key().IsValid() || It.Value() <= Now) It.RemoveCurrent();
		const FVector At = Target->GetActorLocation();
		if (Now <= DashUntil && (Kit == TEXT("Rogue") || FVector::DistSquared2D(DashEnd, At) > FVector::DistSquared2D(DashOrigin, At)))
			Exposed.Add(Target, Now + Duration);
	}
	else if (Kit == TEXT("Crossbowman") && bWeapon && Info.AttackGroup && !Info.AttackGroup->bTriggered)
	{
		if (!Info.AttackGroup->bHasTarget) { Info.AttackGroup->First = Target; Info.AttackGroup->bHasTarget = true; }
		else if (Info.AttackGroup->First != Target) { Info.AttackGroup->bTriggered = true; TimedStat(ECharacterStatType::AttackSpeed); }
	}
	else if (Kit == TEXT("BattleMage") && bWeapon && Now >= NextProc)
	{
		NextProc = Now + Window;
		CutBasics();
	}
	else if (Kit == TEXT("Monk") && Stacks < MaxStacks)
	{
		++Stacks;
		SetStat(ECharacterStatType::AttackSpeed, Stacks * Amount);
		SetStat(ECharacterStatType::MovementSpeed, Stacks * Amount);
	}
	else if (Kit == TEXT("DarkKnight"))
	{
		if (auto* Health = UHealthComponent::FindHealthComponent(Skills->GetOwner())) Health->Heal(Damage * Amount);
	}
}
void UClassPassive::Kill(AActor* Target, const FDamageInfo* Info)
{
	if (Kit == TEXT("Assassin"))
	{
		auto* Mark = Cast<USkill_MarkedDagger>(Skills->GetSkill(ESkillSlot::Basic));
		if (Mark && Mark->GetMarkedTarget() == Target) Skills->EnterStealth(Duration, {});
	}
	else if (Kit == TEXT("Wizard") && Info && Info->CastingSkill.IsValid())
	{
		auto* Skill = Info->CastingSkill.Get();
		const ESkillSlot Slot = Skill->GetSlot();
		if (Slot == ESkillSlot::Dash || Skills->GetSkill(Slot) != Skill) return;
		const float Remaining = Skills->GetCooldownRemaining(Slot);
		if (Remaining > 0.f)
			Skills->ReduceCooldown(Slot, Amount * Remaining);
		else if (Skill->IsActive() && Skill->StartsCooldownOnEnd())
			PendingCooldownScale.FindOrAdd(Skill, 1.f) *= 1.f - FMath::Clamp(Amount, 0.f, 1.f);
	}
}

void UClassPassive::RechargeStarted(USkillBase* Skill)
{
	float Scale;
	if (PendingCooldownScale.RemoveAndCopyValue(Skill, Scale))
	{
		const ESkillSlot Slot = Skill->GetSlot();
		Skills->ReduceCooldown(Slot, Skills->GetCooldownRemaining(Slot) * (1.f - Scale));
	}
}
