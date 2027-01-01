// SkillComponent.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/SkillComponent.cpp

#include "Skills/SkillComponent.h"
#include "Skills/ClassPassive.h"
#include "Combat/InputBufferComponent.h"
#include "Items/WeaponBase.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "CollisionQueryParams.h" // Skill Base needs it
#include "Skills/SkillBase.h"
#include "Items/WeaponManagerComponent.h"
#include "Items/WeaponProjectile.h"
#include "Stats/StatsManagerComponent.h"
#include "Accessory/AccessoryManagerComponent.h"
#include "Combat/HealthComponent.h"
#include "Core/PathfinderRunSubsystem.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Dashing, "State.Dashing", "Character is in the middle of a dash.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Invincible, "State.Invincible", "Character ignores incoming damage.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Skill_CanCrit, "Skill.CanCrit", "Abilities can crit (granted by an accessory). Without it, abilities never crit.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Stealthed, "State.Stealthed", "Enemies can't target this character.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_AmbushCrit, "State.AmbushCrit", "The next weapon hit is a guaranteed crit (just left stealth).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_DivineShield, "State.DivineShield", "Divine Shield: ignores all damage (blocked hits are recorded).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Undying, "State.Undying", "Last Rites: health can't drop below 1.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Channeling, "State.Channeling", "A skill is channeling: weapon attacks (M1 / M2) are blocked, dashing is still allowed.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_SkillInvulnerable, "State.SkillInvulnerable", "A skill makes the player invulnerable (Enlightenment stance).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_KnockedDown, "State.KnockedDown", "On the ground after a knockdown: no attacks, dash or skills.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Protected, "State.Protected", "Can't be hurt: from a knockdown until just after standing up.");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_State_Cinematic, "State.Cinematic", "A boss moment is playing: no attacks, dash or skills, and no damage.");

namespace
{
	template <typename TEnum>
	FName EnumToRowName(TEnum Value)
	{
		// Internal enum name, e.g. ECharacterClass::Rogue -> "Rogue", ESubclass::DarkKnight -> "DarkKnight".
		return FName(*StaticEnum<TEnum>()->GetNameStringByValue(static_cast<int64>(Value)));
	}

	/** Stats Manager source name for the subclass bonus (one name, so it's replaced, never stacked). */
	const FName SubclassStatSource(TEXT("Subclass"));

	/** Stats Manager source name for stealth bonuses (removed when stealth ends). */
	const FName StealthStatSource(TEXT("Stealth"));
}

USkillComponent::USkillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USkillComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* Owner = GetOwner())
	{
		WeaponManager = Owner->FindComponentByClass<UWeaponManagerComponent>();
		StatsManager = Owner->FindComponentByClass<UStatsManagerComponent>();
		AccessoryManager = Owner->FindComponentByClass<UAccessoryManagerComponent>();
		OwnerHealth = Owner->FindComponentByClass<UHealthComponent>();
	}
	if (OwnerHealth.IsValid())
	{
		OwnerHealth->OnDeath.AddDynamic(this, &USkillComponent::HandleOwnerDeath);
	}
	if (WeaponManager.IsValid())
	{
		WeaponManager->OnClassChanged.AddDynamic(this, &USkillComponent::HandleClassChanged);
	}
	if (AccessoryManager.IsValid())
	{
		AccessoryManager->OnAccessoryChanged.AddDynamic(this, &USkillComponent::HandleAccessoryChanged);
	}

	// Wait one frame so the weapon/accessory managers have restored their saved state first.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &USkillComponent::InitializeAfterLoad));
	}
}

void USkillComponent::InitializeAfterLoad()
{
	RestoreSubclassFromRunState();
	RecalculateAccessorySkillModifiers();
	RebuildKit();
}

void USkillComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TapWindowTimer);
		World->GetTimerManager().ClearTimer(StealthTimer);
		World->GetTimerManager().ClearTimer(AmbushTimer);
	}
	RemoveAllSkills();
	if (WeaponManager.IsValid())
	{
		WeaponManager->OnClassChanged.RemoveDynamic(this, &USkillComponent::HandleClassChanged);
	}
	if (AccessoryManager.IsValid())
	{
		AccessoryManager->OnAccessoryChanged.RemoveDynamic(this, &USkillComponent::HandleAccessoryChanged);
	}
	if (OwnerHealth.IsValid())
	{
		OwnerHealth->OnDeath.RemoveDynamic(this, &USkillComponent::HandleOwnerDeath);
	}
	Super::EndPlay(EndPlayReason);
}

// ----------------------------------------------------------------------------
// Using skills
// ----------------------------------------------------------------------------

bool USkillComponent::TryActivateSkill(ESkillSlot Slot)
{
	if (AreActionsBlocked())
	{
		return false;
	}

	// Using a different skill (e.g. dash) while aiming cancels the aim.
	if (bIsTargetingSkill && Slot != TargetingSlot)
	{
		CancelTargeting();
	}

	FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	UWorld* World = GetWorld();
	if (!Equipped || !Equipped->Skill || !World)
	{
		return false;
	}

	// Second press of a recast skill (e.g. Death's Embrace teleport): no charge spent, no cooldown.
	if (Equipped->Skill->TryRecast())
	{
		if (Slot != ESkillSlot::Dash)
		{
			BreakStealth(/*bGrantAmbush*/ true);
		}
		return true;
	}

	if (!HasUsableCharge(*Equipped) || Equipped->Skill->IsActive() || !Equipped->Skill->CanActivate())
	{
		return false;
	}

	// Only commit the cancellation once charge and activation checks have succeeded.
	if (Slot == ESkillSlot::Dash)
	{
		CancelOffensiveCast();
	}
	else if (HasStateTag(TAG_State_Dashing))
	{
		if (USkillBase* Dash = GetSkill(ESkillSlot::Dash)) Dash->EndSkill();
	}
	if (auto* Weapon = AWeaponBase::FindWeaponOn(GetOwner()))
		Weapon->CancelCombatAttack();

	// Keep a local pointer: the skill may change the kit while running.
	USkillBase* Skill = Equipped->Skill;

	// Using a Basic, Secondary or Ultimate gives away your position (the dash never does: Veil Step starts stealth).
	if (Slot != ESkillSlot::Dash)
	{
		BreakStealth(/*bGrantAmbush*/ true);
	}

	// Health cost (Dark Knight): paid on cast, never kills (stops at 1 HP).
	if (Equipped->Definition.HealthCost > 0.f && OwnerHealth.IsValid())
	{
		OwnerHealth->SpendHealth(OwnerHealth->GetCurrentHealth() * FMath::Clamp(Equipped->Definition.HealthCost, 0.f, 1.f));
	}

	// Spend a charge.
	Equipped->Charges = FMath::Max(0, Equipped->Charges - 1);
	BroadcastCharges(Slot, *Equipped);

	// Normal skills start refilling on cast; lasting ones (summons) when they end.
	if (!Skill->StartsCooldownOnEnd())
	{
		StartRecharge(Slot);
	}

	if (Passive && Slot == ESkillSlot::Dash) Passive->DashStarted();
	Skill->MarkActive();
	Skill->PlaySkillFX(ECombatFXEvent::Activation, GetOwner()->GetActorLocation());
	OnSkillActivated.Broadcast(Slot);

	Skill->ActivateSkill();
	return true;
}

float USkillComponent::ComputeCooldown(ESkillSlot Slot, const FEquippedSkill& Equipped) const
{
	// 1) accessory / extra skill modifiers, 2) Cooldown Reduction stat (never on Dash).
	float Cooldown = GetModifiedSkillValue(Slot, ESkillStat::Cooldown, Equipped.Definition.Cooldown);
	if (Slot != ESkillSlot::Dash)
	{
		Cooldown *= 1.f - FMath::Clamp(GetCooldownReductionPercent(), 0.f, 0.9f);
	}
	return FMath::Max(0.f, Cooldown);
}

// ----------------------------------------------------------------------------
// Charges (refill one at a time, each taking the full cooldown)
// ----------------------------------------------------------------------------

void USkillComponent::StartRecharge(ESkillSlot Slot)
{
	FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	UWorld* World = GetWorld();
	if (!Equipped || !World)
	{
		return;
	}
	// Full, or a charge is already refilling (it continues; the next one starts when it lands).
	if (Equipped->Charges >= Equipped->MaxCharges || Equipped->RechargeEndTime > 0.0)
	{
		return;
	}

	const float Cooldown = ComputeCooldown(Slot, *Equipped);
	Equipped->LastCooldownDuration = Cooldown;
	if (Cooldown <= 0.f)
	{
		Equipped->Charges = Equipped->MaxCharges;
		BroadcastCharges(Slot, *Equipped);
		return;
	}

	Equipped->RechargeEndTime = World->GetTimeSeconds() + Cooldown;
	World->GetTimerManager().SetTimer(Equipped->RechargeTimer,
		FTimerDelegate::CreateUObject(this, &USkillComponent::HandleRechargeFinished, Slot), Cooldown, false);
	OnCooldownStarted.Broadcast(Slot, Cooldown);
}

void USkillComponent::HandleRechargeFinished(ESkillSlot Slot)
{
	FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	if (!Equipped)
	{
		return;
	}
	Equipped->RechargeEndTime = 0.0;
	Equipped->Charges = FMath::Min(Equipped->Charges + 1, Equipped->MaxCharges);
	BroadcastCharges(Slot, *Equipped);

	// Still missing a charge (e.g. both dashes used): refill the next one.
	StartRecharge(Slot);
}

int32 USkillComponent::ComputeMaxCharges(ESkillSlot Slot) const
{
	return FMath::Max(1, FMath::RoundToInt(GetModifiedSkillValue(Slot, ESkillStat::Charges, 1.f)));
}

bool USkillComponent::HasUsableCharge(const FEquippedSkill& Equipped) const
{
	const UWorld* World = GetWorld();
	return Equipped.Charges > 0 && World && World->GetTimeSeconds() >= Equipped.RecastReadyTime;
}

void USkillComponent::RefreshMaxCharges()
{
	UWorld* World = GetWorld();
	for (TPair<ESkillSlot, FEquippedSkill>& Pair : EquippedSkills)
	{
		FEquippedSkill& Equipped = Pair.Value;
		const int32 NewMax = ComputeMaxCharges(Pair.Key);
		if (NewMax == Equipped.MaxCharges)
		{
			continue;
		}

		// Picking up an extra charge gives it right away; losing one removes it.
		Equipped.Charges = FMath::Clamp(Equipped.Charges + (NewMax - Equipped.MaxCharges), 0, NewMax);
		Equipped.MaxCharges = NewMax;

		// Became full while refilling: stop the refill.
		if (Equipped.Charges >= Equipped.MaxCharges && Equipped.RechargeEndTime > 0.0 && World)
		{
			World->GetTimerManager().ClearTimer(Equipped.RechargeTimer);
			Equipped.RechargeEndTime = 0.0;
		}
		BroadcastCharges(Pair.Key, Equipped);
	}
}

void USkillComponent::BroadcastCharges(ESkillSlot Slot, const FEquippedSkill& Equipped)
{
	OnChargesChanged.Broadcast(Slot, Equipped.Charges, Equipped.MaxCharges);
}

void USkillComponent::NotifySkillEnded(USkillBase* Skill)
{
	const UWorld* World = GetWorld();
	if (!Skill || !World)
	{
		return;
	}
	for (TPair<ESkillSlot, FEquippedSkill>& Pair : EquippedSkills)
	{
		if (Pair.Value.Skill == Skill)
		{
			if (Passive && Pair.Key == ESkillSlot::Dash) Passive->DashEnded();
			// Short gap before the next charge (e.g. the second dash) can be used.
			Pair.Value.RecastReadyTime = World->GetTimeSeconds() + Pair.Value.Definition.ChargeRecastDelay;

			// Lasting skills (summons) start refilling now.
			if (Skill->StartsCooldownOnEnd())
			{
				StartRecharge(Pair.Key);
				if (Passive) Passive->RechargeStarted(Skill);
			}
			return;
		}
	}
}

static EBufferedAction SkillAction(ESkillSlot Slot)
{
	switch (Slot)
	{
	case ESkillSlot::Basic: return EBufferedAction::BasicSkill;
	case ESkillSlot::Secondary: return EBufferedAction::SecondarySkill;
	case ESkillSlot::Ultimate: return EBufferedAction::UltimateSkill;
	default: return EBufferedAction::Dash;
	}
}

void USkillComponent::BeginSkillInput(ESkillSlot Slot)
{
	// The player Blueprint already dispatches Dash through RequestAction.
	if (Slot != ESkillSlot::Dash)
	{
		if (auto* Buffer = UInputBufferComponent::FindInputBuffer(GetOwner()))
		{
			Buffer->RequestAction(SkillAction(Slot));
			return;
		}
	}
	StartBufferedSkill(Slot);
}

bool USkillComponent::StartBufferedSkill(ESkillSlot Slot)
{
	FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	UWorld* World = GetWorld();
	if (!Equipped || !Equipped->Skill || !World || AreActionsBlocked())
	{
		return false;
	}

	// Normal skills activate on press.
	if (!Equipped->Definition.bHoldToAim)
	{
		return TryActivateSkill(Slot);
	}

	// Hold To Aim: only start aiming if it could actually be cast.
	if (!HasUsableCharge(*Equipped) || Equipped->Skill->IsActive() || !Equipped->Skill->CanActivate())
	{
		return false;
	}
	if (bIsTargetingSkill)
	{
		CancelTargeting();
	}

	bIsTargetingSkill = true;
	TargetingSlot = Slot;

	// Tap-or-hold skills wait out the tap window before showing the indicator, so taps never flash it.
	const float TapThreshold = Equipped->Skill->GetTapThreshold();
	if (TapThreshold > 0.f)
	{
		World->GetTimerManager().SetTimer(TapWindowTimer, this, &USkillComponent::StartHeldTargeting, TapThreshold, false);
	}
	else
	{
		Equipped->Skill->BeginTargeting();
	}
	return true;
}

void USkillComponent::StartHeldTargeting()
{
	if (!bIsTargetingSkill)
	{
		return;
	}
	if (USkillBase* Skill = GetSkill(TargetingSlot))
	{
		Skill->BeginTargeting();
	}
}

void USkillComponent::ReleaseSkillInput(ESkillSlot Slot)
{
	if (auto* Buffer = UInputBufferComponent::FindInputBuffer(GetOwner()))
		Buffer->RememberRelease(SkillAction(Slot));
	if (!bIsTargetingSkill || Slot != TargetingSlot)
	{
		// Not aiming: tell a running held skill (e.g. the Warrior's charge) that its key came up.
		if (USkillBase* Running = GetSkill(Slot); Running && Running->IsActive())
		{
			Running->NotifyInputReleased();
		}
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TapWindowTimer);
	}
	bIsTargetingSkill = false;

	USkillBase* Skill = GetSkill(Slot);
	if (!Skill)
	{
		return;
	}

	// Released inside the tap window: quick cast (the skill gets no aimed location).
	if (!Skill->IsTargeting())
	{
		TryActivateSkill(Slot);
		return;
	}

	Skill->EndTargeting(/*bKeepAimedLocation*/ true);
	if (!TryActivateSkill(Slot))
	{
		// Couldn't cast after all: throw the aimed spot away.
		FVector Unused;
		Skill->ConsumeAimedLocation(Unused);
	}
}

void USkillComponent::NotifyAttackInput()
{
	// The Blueprint calls this before requesting an attack. Wait for the buffer to accept it.
	if (!UInputBufferComponent::FindInputBuffer(GetOwner())) FinishAttackCancelledSkills();
}

void USkillComponent::FinishAttackCancelledSkills()
{
	for (TPair<ESkillSlot, FEquippedSkill>& Pair : EquippedSkills)
	{
		USkillBase* Skill = Pair.Value.Skill;
		if (Skill && Skill->IsActive() && Skill->EndsOnAttackInput())
		{
			Skill->EndSkill();
		}
	}
}

void USkillComponent::CancelTargeting()
{
	if (!bIsTargetingSkill)
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TapWindowTimer);
	}
	bIsTargetingSkill = false;
	if (USkillBase* Skill = GetSkill(TargetingSlot))
	{
		Skill->EndTargeting(/*bKeepAimedLocation*/ false);
	}
}

void USkillComponent::HandleOwnerDeath(AActor* Killer)
{
	if (Passive) { Passive->Reset(); Passive = nullptr; }
	CancelTargeting();
	BreakStealth(/*bGrantAmbush*/ false);
	ClearAmbushCrit();

	// Ends lasting skills too (e.g. the Arcane Familiar disappears).
	EndAllSkills();
}

float USkillComponent::GetCooldownReductionPercent() const
{
	return StatsManager.IsValid() ? StatsManager->GetTotal(ECharacterStatType::CooldownReduction) : 0.f;
}

// ----------------------------------------------------------------------------
// Class / subclass
// ----------------------------------------------------------------------------

void USkillComponent::SetSubclass(ESubclass NewSubclass)
{
	if (CurrentSubclass == NewSubclass)
	{
		return;
	}
	CurrentSubclass = NewSubclass;
	ApplySubclassStats();
	ApplySubclassWeapon(); // weapon first, so the rebuilt kit sees the new weapon
	OnSubclassChanged.Broadcast(CurrentSubclass);
	RebuildKit();
}

bool USkillComponent::CanChooseSubclass() const
{
	const UPathfinderRunSubsystem* RunState = GetRunState();
	return RunState
		&& IsRunActive()
		&& !RunState->bSubclassChoiceMade
		&& CurrentSubclass == ESubclass::None
		&& GetSubclassOptions().Num() > 0;
}

TArray<ESubclass> USkillComponent::GetSubclassOptions() const
{
	TArray<ESubclass> Options;
	if (!SubclassTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("SkillComponent: Subclass Table is not set on %s."), *GetNameSafe(this));
		return Options;
	}

	const ECharacterClass Class = GetCurrentClass();
	SubclassTable->ForeachRow<FSubclassDefinition>(TEXT("SkillComponent::GetSubclassOptions"),
		[&Options, Class](const FName& RowName, const FSubclassDefinition& Row)
		{
			if (Row.ParentClass != Class)
			{
				return;
			}
			const ESubclass Subclass = SubclassFromRowName(RowName);
			if (Subclass == ESubclass::None)
			{
				UE_LOG(LogTemp, Warning, TEXT("SkillComponent: DT_SubclassesCPP row '%s' doesn't match an ESubclass name (e.g. Daredevil, BattleMage)."), *RowName.ToString());
				return;
			}
			Options.Add(Subclass);
		});
	return Options;
}

bool USkillComponent::GetSubclassData(ESubclass Subclass, FSubclassDefinition& OutData) const
{
	if (!SubclassTable || Subclass == ESubclass::None)
	{
		return false;
	}
	const FSubclassDefinition* Row = SubclassTable->FindRow<FSubclassDefinition>(EnumToRowName(Subclass), TEXT("SkillComponent::GetSubclassData"), /*bWarnIfRowMissing*/ false);
	if (!Row)
	{
		return false;
	}
	OutData = *Row;
	return true;
}

bool USkillComponent::ChooseSubclass(ESubclass NewSubclass)
{
	if (!CanChooseSubclass())
	{
		UE_LOG(LogTemp, Warning, TEXT("ChooseSubclass: a subclass can't be chosen right now (already chosen/declined this run, or no run active)."));
		return false;
	}

	FSubclassDefinition Data;
	if (!GetSubclassData(NewSubclass, Data) || Data.ParentClass != GetCurrentClass())
	{
		UE_LOG(LogTemp, Warning, TEXT("ChooseSubclass: '%s' has no DT_SubclassesCPP row or isn't a subclass of the current class."), *EnumToRowName(NewSubclass).ToString());
		return false;
	}

	if (UPathfinderRunSubsystem* RunState = GetRunState())
	{
		RunState->Subclass = NewSubclass;
		RunState->bSubclassChoiceMade = true;
	}

	SetSubclass(NewSubclass);
	OnSubclassChoiceMade.Broadcast(NewSubclass);
	return true;
}

void USkillComponent::DeclineSubclass()
{
	UPathfinderRunSubsystem* RunState = GetRunState();
	if (!RunState || RunState->bSubclassChoiceMade)
	{
		return;
	}
	RunState->Subclass = ESubclass::None;
	RunState->bSubclassChoiceMade = true;
	OnSubclassChoiceMade.Broadcast(ESubclass::None);
}

void USkillComponent::ResetSubclassChoice()
{
	if (UPathfinderRunSubsystem* RunState = GetRunState())
	{
		RunState->ResetSubclass();
	}
	SetSubclass(ESubclass::None);
}

void USkillComponent::RestoreSubclassFromRunState()
{
	UPathfinderRunSubsystem* RunState = GetRunState();
	if (!RunState)
	{
		return;
	}

	if (!IsRunActive())
	{
		// At camp (death or run end): the subclass only lasts one run.
		RunState->ResetSubclass();
		CurrentSubclass = ESubclass::None;
	}
	else
	{
		// Mid-run level load: bring the picked subclass back (ignored if it doesn't fit the current class).
		FSubclassDefinition Data;
		const bool bValid = RunState->Subclass != ESubclass::None
			&& GetSubclassData(RunState->Subclass, Data)
			&& Data.ParentClass == GetCurrentClass();
		CurrentSubclass = bValid ? RunState->Subclass : ESubclass::None;
	}

	ApplySubclassStats();
	ApplySubclassWeapon();
	if (CurrentSubclass != ESubclass::None)
	{
		OnSubclassChanged.Broadcast(CurrentSubclass);
	}
}

void USkillComponent::ApplySubclassStats()
{
	if (!StatsManager.IsValid())
	{
		return;
	}
	StatsManager->RemoveSourceModifiers(SubclassStatSource);

}

FText USkillComponent::PassiveCardText(ESubclass Subclass) const
{
	const FClassKit* Kit = FindKitRow(EnumToRowName(Subclass));
	const auto* Data = Kit && Kit->PassiveClass ? Kit->PassiveClass.GetDefaultObject() : nullptr;
	return Data ? FText::Format(NSLOCTEXT("ClassPassive","Card","{0}\n{1}"), Data->Title, Data->Description) : FText::GetEmpty();
}

void USkillComponent::ApplySubclassWeapon()
{
	if (!WeaponManager.IsValid())
	{
		return;
	}

	FName WeaponRow = NAME_None;
	FSubclassDefinition Data;
	if (CurrentSubclass != ESubclass::None && GetSubclassData(CurrentSubclass, Data))
	{
		WeaponRow = Data.WeaponRow; // empty = this subclass keeps the class weapon
	}
	WeaponManager->SetSubclassWeapon(WeaponRow);
}

UPathfinderRunSubsystem* USkillComponent::GetRunState() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UPathfinderRunSubsystem>() : nullptr;
}

bool USkillComponent::IsRunActive() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const URoomFlowSubsystem* RoomFlow = GameInstance ? GameInstance->GetSubsystem<URoomFlowSubsystem>() : nullptr;
	return RoomFlow && RoomFlow->IsRunActive();
}

ESubclass USkillComponent::SubclassFromRowName(FName RowName)
{
	const UEnum* Enum = StaticEnum<ESubclass>();
	const FString Wanted = RowName.ToString();
	// NumEnums() - 1 skips the hidden _MAX entry.
	for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index)
	{
		if (Enum->GetNameStringByIndex(Index) == Wanted)
		{
			return static_cast<ESubclass>(Enum->GetValueByIndex(Index));
		}
	}
	return ESubclass::None;
}

ECharacterClass USkillComponent::GetCurrentClass() const
{
	return WeaponManager.IsValid() ? WeaponManager->GetCurrentClass() : ECharacterClass::Rogue;
}

void USkillComponent::HandleClassChanged(ECharacterClass NewClass)
{
	// A new class starts without a subclass (class changes only happen at camp, where the run state is cleared anyway).
	CurrentSubclass = ESubclass::None;
	ApplySubclassStats();
	OnSubclassChanged.Broadcast(CurrentSubclass);
	RebuildKit();
}

void USkillComponent::RebuildKit()
{
	RemoveAllSkills();

	const FClassKit* BaseKit = FindKitRow(EnumToRowName(GetCurrentClass()));
	const FClassKit* SubKit = (CurrentSubclass != ESubclass::None) ? FindKitRow(EnumToRowName(CurrentSubclass)) : nullptr;

	// Subclass row wins for any slot where it names a USABLE skill (row exists in DT_SkillsCPP and has a
	// Skill Class). Empty or not-built-yet subclass skills fall back to the base class's skill.
	auto Pick = [this, BaseKit, SubKit](FName FClassKit::* Member) -> FName
	{
		if (SubKit && IsUsableSkillRow(SubKit->*Member))
		{
			return SubKit->*Member;
		}
		return BaseKit ? BaseKit->*Member : NAME_None;
	};

	BuildSlot(ESkillSlot::Dash, Pick(&FClassKit::DashSkill));
	BuildSlot(ESkillSlot::Basic, Pick(&FClassKit::BasicSkill));
	BuildSlot(ESkillSlot::Secondary, Pick(&FClassKit::SecondarySkill));
	BuildSlot(ESkillSlot::Ultimate, Pick(&FClassKit::UltimateSkill));

	const FClassKit* PassiveKit = SubKit ? SubKit : BaseKit;
	if (PassiveKit && PassiveKit->PassiveClass)
	{
		Passive = NewObject<UClassPassive>(this, PassiveKit->PassiveClass);
		Passive->Equip(this, SubKit ? EnumToRowName(CurrentSubclass) : EnumToRowName(GetCurrentClass()));
	}
	OnKitChanged.Broadcast();
}

void USkillComponent::BuildSlot(ESkillSlot Slot, FName SkillRow)
{
	if (SkillRow.IsNone() || !SkillTable)
	{
		return;
	}

	const FSkillDefinition* Definition = SkillTable->FindRow<FSkillDefinition>(SkillRow, TEXT("SkillComponent::BuildSlot"));
	if (!Definition)
	{
		UE_LOG(LogTemp, Warning, TEXT("SkillComponent: skill row '%s' not found in %s"), *SkillRow.ToString(), *GetNameSafe(SkillTable));
		return;
	}

	FEquippedSkill NewSkill;
	NewSkill.SkillRow = SkillRow;
	NewSkill.Definition = *Definition;

	UClass* SkillClass = Definition->SkillClass.Get();
	if (!SkillClass || SkillClass->HasAnyClassFlags(CLASS_Abstract))
	{
		// Placeholder row (not built yet): leave the slot empty so the skill bar hides it.
		UE_LOG(LogTemp, Log, TEXT("SkillComponent: skill '%s' has no Skill Class yet, slot left empty."), *SkillRow.ToString());
		return;
	}

	// New skills start full (accessory Charges modifiers are already rebuilt by now).
	NewSkill.MaxCharges = ComputeMaxCharges(Slot);
	NewSkill.Charges = NewSkill.MaxCharges;

	NewSkill.Skill = NewObject<USkillBase>(this, SkillClass);
	NewSkill.Skill->InitSkill(this, SkillRow, Slot, *Definition);
	const FEquippedSkill& Added = EquippedSkills.Add(Slot, NewSkill);
	BroadcastCharges(Slot, Added);
}

bool USkillComponent::IsUsableSkillRow(FName SkillRow) const
{
	if (SkillRow.IsNone() || !SkillTable)
	{
		return false;
	}
	const FSkillDefinition* Definition = SkillTable->FindRow<FSkillDefinition>(SkillRow, TEXT("SkillComponent::IsUsableSkillRow"), false);
	const UClass* SkillClass = Definition ? Definition->SkillClass.Get() : nullptr;
	return SkillClass && !SkillClass->HasAnyClassFlags(CLASS_Abstract);
}

const FClassKit* USkillComponent::FindKitRow(FName RowName) const
{
	if (!ClassKitTable || RowName.IsNone())
	{
		return nullptr;
	}
	return ClassKitTable->FindRow<FClassKit>(RowName, TEXT("SkillComponent::FindKitRow"), /*bWarnIfRowMissing*/ false);
}

void USkillComponent::RemoveAllSkills()
{
	if (auto* Buffer = UInputBufferComponent::FindInputBuffer(GetOwner())) Buffer->ClearBuffer();
	CurrentCast.Reset();
	CastMontage.Reset();
	if (Passive) { Passive->Reset(); Passive = nullptr; }
	CancelTargeting();

	// Ends running skills and lets them clean up lasting effects (e.g. a mark on an enemy).
	UWorld* World = GetWorld();
	for (TPair<ESkillSlot, FEquippedSkill>& Pair : EquippedSkills)
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(Pair.Value.RechargeTimer);
		}
		if (Pair.Value.Skill)
		{
			Pair.Value.Skill->NotifyRemoved();
		}
	}
	EquippedSkills.Empty();

	// Skills remove their own empowerments when they end; this is only a safety net.
	WeaponEmpowerments.Reset();
	EmpowermentOrder.Reset();
}

void USkillComponent::EndAllSkills()
{
	for (TPair<ESkillSlot, FEquippedSkill>& Pair : EquippedSkills)
	{
		if (Pair.Value.Skill && Pair.Value.Skill->IsActive())
		{
			Pair.Value.Skill->EndSkill();
		}
	}
}

// ----------------------------------------------------------------------------
// Queries
// ----------------------------------------------------------------------------

bool USkillComponent::HasSkill(ESkillSlot Slot) const
{
	const FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	return Equipped && Equipped->Skill;
}

USkillBase* USkillComponent::GetSkill(ESkillSlot Slot) const
{
	const FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	return Equipped ? Equipped->Skill.Get() : nullptr;
}

bool USkillComponent::GetSkillDefinition(ESkillSlot Slot, FSkillDefinition& OutDefinition) const
{
	if (const FEquippedSkill* Equipped = EquippedSkills.Find(Slot))
	{
		OutDefinition = Equipped->Definition;
		return true;
	}
	return false;
}

float USkillComponent::GetCooldownRemaining(ESkillSlot Slot) const
{
	const FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	const UWorld* World = GetWorld();
	if (!Equipped || !World || Equipped->RechargeEndTime <= 0.0)
	{
		return 0.f;
	}
	return FMath::Max(0.f, static_cast<float>(Equipped->RechargeEndTime - World->GetTimeSeconds()));
}

bool USkillComponent::IsOnCooldown(ESkillSlot Slot) const
{
	const FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	return Equipped && Equipped->Charges <= 0;
}

int32 USkillComponent::GetCharges(ESkillSlot Slot) const
{
	const FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	return Equipped ? Equipped->Charges : 0;
}

int32 USkillComponent::GetMaxCharges(ESkillSlot Slot) const
{
	const FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	return Equipped ? Equipped->MaxCharges : 0;
}

void USkillComponent::ReduceCooldown(ESkillSlot Slot, float Seconds)
{
	FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	UWorld* World = GetWorld();
	if (!Equipped || !World || Seconds <= 0.f || Equipped->RechargeEndTime <= 0.0)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();
	const double NewRemaining = (Equipped->RechargeEndTime - Now) - Seconds;
	World->GetTimerManager().ClearTimer(Equipped->RechargeTimer);

	if (NewRemaining <= 0.0)
	{
		// Charge comes back now (and the next one starts refilling if still not full).
		HandleRechargeFinished(Slot);
		return;
	}

	// The UI sweep reads Get Cooldown Remaining, so it jumps forward on its own.
	Equipped->RechargeEndTime = Now + NewRemaining;
	World->GetTimerManager().SetTimer(Equipped->RechargeTimer,
		FTimerDelegate::CreateUObject(this, &USkillComponent::HandleRechargeFinished, Slot), static_cast<float>(NewRemaining), false);
}

void USkillComponent::ResetCooldown(ESkillSlot Slot)
{
	// Every charge back, nothing refilling: Get Cooldown Remaining returns 0 from now on.
	// (To give back only the charge a failed cast spent, use RefundCharge.)
	FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	if (!Equipped)
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Equipped->RechargeTimer);
	}
	Equipped->RechargeEndTime = 0.0;
	Equipped->RecastReadyTime = 0.0;
	Equipped->Charges = Equipped->MaxCharges;
	BroadcastCharges(Slot, *Equipped);
}

void USkillComponent::RefundCharge(ESkillSlot Slot)
{
	if (Passive && Slot == ESkillSlot::Dash) Passive->DashRefunded();
	// Only the charge this cast spent comes back (ResetCooldown would refill every charge: a free refill exploit).
	FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	if (!Equipped)
	{
		return;
	}
	Equipped->Charges = FMath::Min(Equipped->Charges + 1, Equipped->MaxCharges);

	// Failed casts don't make you wait out the Charge Recast Delay.
	Equipped->RecastReadyTime = 0.0;

	// Full again: nothing left to refill, so stop the timer (Get Cooldown Remaining returns 0).
	// Not full: the refill already in progress keeps going untouched.
	if (Equipped->Charges >= Equipped->MaxCharges && Equipped->RechargeEndTime > 0.0)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(Equipped->RechargeTimer);
		}
		Equipped->RechargeEndTime = 0.0;
	}
	BroadcastCharges(Slot, *Equipped);
}

float USkillComponent::GetCooldownDuration(ESkillSlot Slot) const
{
	const FEquippedSkill* Equipped = EquippedSkills.Find(Slot);
	return Equipped ? Equipped->LastCooldownDuration : 0.f;
}

bool USkillComponent::IsAnySkillActive() const
{
	for (const TPair<ESkillSlot, FEquippedSkill>& Pair : EquippedSkills)
	{
		if (Pair.Value.Skill && Pair.Value.Skill->IsActive())
		{
			return true;
		}
	}
	return false;
}

// ----------------------------------------------------------------------------
// Skill modifiers
// ----------------------------------------------------------------------------

int32 USkillComponent::MakeModKey(ESkillSlot Slot, ESkillStat Stat)
{
	return (static_cast<int32>(Slot) << 8) | static_cast<int32>(Stat);
}

void USkillComponent::AddToBucket(TMap<int32, FSkillModTotals>& Bucket, ESkillSlot Slot, ESkillStat Stat, EModifierMode Mode, float Amount)
{
	FSkillModTotals& Totals = Bucket.FindOrAdd(MakeModKey(Slot, Stat));
	if (Mode == EModifierMode::Flat)
	{
		Totals.Flat += Amount;
	}
	else
	{
		Totals.Percent += Amount;
	}
}

float USkillComponent::GetModifiedSkillValue(ESkillSlot Slot, ESkillStat Stat, float BaseValue) const
{
	const int32 Key = MakeModKey(Slot, Stat);
	float Flat = 0.f;
	float Percent = 0.f;

	if (const FSkillModTotals* FromAccessories = AccessoryModifiers.Find(Key))
	{
		Flat += FromAccessories->Flat;
		Percent += FromAccessories->Percent;
	}
	if (const FSkillModTotals* FromExtra = ExtraModifiers.Find(Key))
	{
		Flat += FromExtra->Flat;
		Percent += FromExtra->Percent;
	}

	return (BaseValue + Flat) * (1.f + Percent);
}

void USkillComponent::AddSkillModifier(ESkillSlot Slot, ESkillStat Stat, EModifierMode Mode, float Amount)
{
	AddToBucket(ExtraModifiers, Slot, Stat, Mode, Amount);
	OnSkillModifiersChanged.Broadcast();
}

void USkillComponent::ClearExtraSkillModifiers()
{
	ExtraModifiers.Reset();
	OnSkillModifiersChanged.Broadcast();
}

void USkillComponent::HandleAccessoryChanged(FName AccessoryID, int32 NewCount)
{
	RecalculateAccessorySkillModifiers();
}

void USkillComponent::RecalculateAccessorySkillModifiers()
{
	// Rebuilt from scratch every time, so stacks and level loads can never double-count.
	AccessoryModifiers.Reset();
	AccessoryTags.Reset();

	if (AccessoryManager.IsValid())
	{
		// e.g. Ars Letalis -> Skill.CanCrit (abilities can crit).
		AccessoryTags = AccessoryManager->GetGrantedTags();

		for (const TPair<FName, int32>& Held : AccessoryManager->GetAccessoryCounts())
		{
			if (Held.Value <= 0)
			{
				continue;
			}

			FAccessoryData Data;
			if (!AccessoryManager->GetAccessoryData(Held.Key, Data))
			{
				continue;
			}

			for (const FSkillModifier& Modifier : Data.SkillModifiers)
			{
				// First copy = BaseValue, each extra copy = PerStackValue (same rule as stat modifiers).
				const float Amount = Modifier.BaseValue + Modifier.PerStackValue * (Held.Value - 1);
				AddToBucket(AccessoryModifiers, Modifier.Slot, Modifier.Stat, Modifier.Mode, Amount);
			}
		}
	}

	// e.g. the extra dash charge accessory: give the new charge right away.
	RefreshMaxCharges();

	OnSkillModifiersChanged.Broadcast();
}

// ----------------------------------------------------------------------------
// Stealth
// ----------------------------------------------------------------------------

void USkillComponent::NotifyWeaponAttack(bool bMelee)
{
	// Attacking from stealth reveals you, and the hit gets the ambush crit.
	BreakStealth(/*bGrantAmbush*/ true);
	OnWeaponAttack.Broadcast(bMelee);
}

// ----------------------------------------------------------------------------
// Weapon empowerment & weapon hits
// ----------------------------------------------------------------------------

void USkillComponent::SetWeaponEmpowerment(FName Source, const FWeaponEmpowerment& Empowerment)
{
	if (Source.IsNone())
	{
		return;
	}
	WeaponEmpowerments.Add(Source, Empowerment);
	EmpowermentOrder.Remove(Source);
	EmpowermentOrder.Add(Source); // newest last
}

void USkillComponent::RemoveWeaponEmpowerment(FName Source)
{
	WeaponEmpowerments.Remove(Source);
	EmpowermentOrder.Remove(Source);
}

FWeaponEmpowerment USkillComponent::GetWeaponEmpowerment() const
{
	FWeaponEmpowerment Combined;
	Combined.ArmorBreakDuration = 0.f;

	for (const FName& Source : EmpowermentOrder)
	{
		const FWeaponEmpowerment* Entry = WeaponEmpowerments.Find(Source);
		if (!Entry)
		{
			continue;
		}
		Combined.MeleeRangeMultiplier *= FMath::Max(0.1f, Entry->MeleeRangeMultiplier);
		Combined.RangedDamageMultiplier *= FMath::Max(0.f, Entry->RangedDamageMultiplier);
		Combined.FireRateMultiplier *= FMath::Max(0.05f, Entry->FireRateMultiplier);
		if (Entry->RangedProjectileOverride)
		{
			Combined.RangedProjectileOverride = Entry->RangedProjectileOverride; // newest wins
		}
		if (Entry->bArmorBreakOnHit)
		{
			Combined.bArmorBreakOnHit = true;
			Combined.ArmorBreakDuration = FMath::Max(Combined.ArmorBreakDuration, Entry->ArmorBreakDuration);
		}
	}
	return Combined;
}

bool USkillComponent::AreActionsBlocked() const
{
	return StateTags.HasTag(TAG_State_KnockedDown) || StateTags.HasTag(TAG_State_Cinematic);
}

void USkillComponent::TrackCast(USkillBase* Skill, bool bReleased)
{
	CurrentCast = Skill;
	bCastReleased = bReleased;
}

void USkillComponent::MarkCastReleased(USkillBase* Skill)
{
	if (CurrentCast.Get() == Skill) bCastReleased = true;
}

bool USkillComponent::CanLeaveCast() const
{
	return !CurrentCast.IsValid() || !CurrentCast->IsActive() || bCastReleased;
}

void USkillComponent::CancelOffensiveCast()
{
	USkillBase* CastSkill = CurrentCast.Get();
	CurrentCast.Reset();
	if (CastSkill && CastSkill->IsActive()) CastSkill->EndSkill();
	if (UAnimMontage* Montage = CastMontage.Get())
	{
		ACharacter* Hero = Cast<ACharacter>(GetOwner());
		if (Hero && Hero->GetMesh())
			if (auto* Anim = Hero->GetMesh()->GetAnimInstance()) Anim->Montage_Stop(0.06f, Montage);
		CastMontage.Reset();
	}
}

void USkillComponent::InterruptSkills()
{
	CancelOffensiveCast();
	CancelTargeting();
	const bool bChanneling = StateTags.HasTag(TAG_State_Channeling);
	for (TPair<ESkillSlot, FEquippedSkill>& Pair : EquippedSkills)
	{
		USkillBase* Skill = Pair.Value.Skill;
		if (!Skill || !Skill->IsActive())
		{
			continue;
		}
		// Channels hold the Channeling tag and are always the Ultimate; charges are the skills an attack press ends.
		if (Skill->EndsOnAttackInput() || (bChanneling && Pair.Key == ESkillSlot::Ultimate))
		{
			Skill->EndSkill();
		}
	}
}

bool USkillComponent::AreWeaponAttacksBlocked() const
{
	return StateTags.HasTag(TAG_State_Channeling) || AreActionsBlocked();
}

void USkillComponent::NotifyWeaponHit(AActor* Target, float FinalDamage, bool bWasCritical, bool bMelee)
{
	if (!Target)
	{
		return;
	}
	OnWeaponHit.Broadcast(Target, FinalDamage, bWasCritical, bMelee);

	const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
	if (Health && Health->IsDead())
	{
		OnWeaponKill.Broadcast(Target, bMelee);
	}
}

void USkillComponent::EnterStealth(float Duration, const TArray<FStatModifier>& StatBonuses)
{
	UWorld* World = GetWorld();
	if (!World || Duration <= 0.f)
	{
		return;
	}
	const bool bWasStealthed = IsStealthed();

	StateTags.AddTag(TAG_State_Stealthed);
	ApplyStealthStats(StatBonuses);
	World->GetTimerManager().SetTimer(StealthTimer, this, &USkillComponent::HandleStealthExpired, Duration, false);

	if (!bWasStealthed)
	{
		OnStealthChanged.Broadcast(true);
	}
}

void USkillComponent::BreakStealth(bool bGrantAmbush)
{
	if (!IsStealthed())
	{
		return;
	}
	EndStealthInternal();

	UWorld* World = GetWorld();
	if (bGrantAmbush && World && AmbushCritWindow > 0.f)
	{
		StateTags.AddTag(TAG_State_AmbushCrit);
		World->GetTimerManager().SetTimer(AmbushTimer, this, &USkillComponent::ClearAmbushCrit, AmbushCritWindow, false);
	}
}

void USkillComponent::HandleStealthExpired()
{
	// Ran out on its own: no ambush crit.
	EndStealthInternal();
}

void USkillComponent::EndStealthInternal()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StealthTimer);
	}
	const bool bWasStealthed = IsStealthed();
	StateTags.RemoveTag(TAG_State_Stealthed);
	if (StatsManager.IsValid())
	{
		StatsManager->RemoveSourceModifiers(StealthStatSource);
	}
	if (bWasStealthed)
	{
		OnStealthChanged.Broadcast(false);
	}
}

void USkillComponent::ApplyStealthStats(const TArray<FStatModifier>& StatBonuses)
{
	if (!StatsManager.IsValid())
	{
		return;
	}
	StatsManager->RemoveSourceModifiers(StealthStatSource);

	// One value per Stat + Mode (Set Source Modifier replaces), so add up entries that share one.
	TMap<int32, float> Sums;
	for (const FStatModifier& Modifier : StatBonuses)
	{
		const int32 Key = (static_cast<int32>(Modifier.StatType) << 8) | static_cast<int32>(Modifier.Mode);
		Sums.FindOrAdd(Key) += Modifier.BaseValue;
	}
	for (const TPair<int32, float>& Sum : Sums)
	{
		const ECharacterStatType Stat = static_cast<ECharacterStatType>(Sum.Key >> 8);
		const EModifierMode Mode = static_cast<EModifierMode>(Sum.Key & 0xFF);
		StatsManager->SetSourceModifier(StealthStatSource, Stat, Mode, Sum.Value);
	}
}

bool USkillComponent::IsStealthed() const
{
	return StateTags.HasTag(TAG_State_Stealthed);
}

bool USkillComponent::ConsumeAmbushCrit()
{
	// Hit landed while still stealthed (e.g. a hitscan shot resolves before the attack is announced).
	if (IsStealthed())
	{
		BreakStealth(/*bGrantAmbush*/ false);
		return true;
	}
	if (StateTags.HasTag(TAG_State_AmbushCrit))
	{
		ClearAmbushCrit();
		return true;
	}
	return false;
}

void USkillComponent::GrantGuaranteedCrit(float Duration)
{
	UWorld* World = GetWorld();
	if (!World || Duration <= 0.f || World->GetTimerManager().GetTimerRemaining(AmbushTimer) >= Duration)
	{
		return;
	}
	StateTags.AddTag(TAG_State_AmbushCrit);
	World->GetTimerManager().SetTimer(AmbushTimer, this, &USkillComponent::ClearAmbushCrit, Duration, false);
}

void USkillComponent::ClearAmbushCrit()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AmbushTimer);
	}
	StateTags.RemoveTag(TAG_State_AmbushCrit);
}

bool USkillComponent::IsActorTargetable(const AActor* Actor)
{
	if (!Actor)
	{
		return false;
	}
	const USkillComponent* Skills = Actor->FindComponentByClass<USkillComponent>();
	return !(Skills && Skills->IsStealthed());
}

// ----------------------------------------------------------------------------
// State tags
// ----------------------------------------------------------------------------

void USkillComponent::AddStateTag(FGameplayTag Tag)
{
	if (Tag.IsValid())
	{
		StateTags.AddTag(Tag);
	}
}

void USkillComponent::RemoveStateTag(FGameplayTag Tag)
{
	StateTags.RemoveTag(Tag);
}

bool USkillComponent::HasStateTag(FGameplayTag Tag) const
{
	return StateTags.HasTag(Tag) || AccessoryTags.HasTag(Tag);
}

bool USkillComponent::IsInvincible() const
{
	return StateTags.HasTag(TAG_State_Invincible) || StateTags.HasTag(TAG_State_DivineShield)
		|| StateTags.HasTag(TAG_State_SkillInvulnerable) || StateTags.HasTag(TAG_State_Protected) || StateTags.HasTag(TAG_State_Cinematic);
}
