// SkillBase.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/SkillBase.cpp

#include "Skills/SkillBase.h"
#include "Skills/SkillComponent.h"
#include "Skills/SkillTargetIndicator.h"
#include "TimerManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimMontage.h"
#include "Stats/StatsManagerComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/DamageDebug.h"
#include "Balance/WeaponBalance.h"
#include "Items/WeaponBase.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"

void USkillBase::InitSkill(USkillComponent* InComponent, FName InSkillRow, ESkillSlot InSlot, const FSkillDefinition& InDefinition)
{
	OwningComponent = InComponent;
	SkillRow = InSkillRow;
	Slot = InSlot;
	Definition = InDefinition;
	CombatFXTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Systems/Skills_System/DT_CombatFX.DT_CombatFX"));
}

UWorld* USkillBase::GetWorld() const
{
	// The class default object has no world. Returning nullptr there is what lets the
	// Blueprint editor offer world nodes (Delay, timers) in children without errors.
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		return nullptr;
	}
	return OwningComponent ? OwningComponent->GetWorld() : nullptr;
}

bool USkillBase::CanActivate_Implementation() const
{
	return GetOwningCharacter() != nullptr && !bIsActive;
}

void USkillBase::ActivateSkill_Implementation()
{
	// Base skill does nothing. Children override this.
	EndSkill();
}

void USkillBase::PlaySkillFX(ECombatFXEvent Event, FVector EventPoint) const
{
	ACharacter* Hero = GetOwningCharacter();
	if (!Hero || !CombatFXTable) return;
	const FCombatFXRow* Row = CombatFXTable->FindRow<FCombatFXRow>(SkillRow, TEXT("Skill FX"), false);
	if (!Row) return;
	const FCombatFXCue* Cue = &Row->Activation;
	switch (Event)
	{
	case ECombatFXEvent::Release: Cue = &Row->Release; break;
	case ECombatFXEvent::Impact: Cue = &Row->Impact; break;
	case ECombatFXEvent::End: Cue = &Row->End; break;
	default: break;
	}
	Cue->Play(Hero, EventPoint, Hero->GetActorRotation());
}

void USkillBase::EndSkill()
{
	if (!bIsActive)
	{
		return;
	}
	bIsActive = false;
	if (ACharacter* Hero = GetOwningCharacter()) PlaySkillFX(ECombatFXEvent::End, Hero->GetActorLocation());
	NativeOnSkillEnded();
	OnSkillEnded();

	// Lasting skills (Cooldown Starts On End) start their cooldown now.
	if (OwningComponent)
	{
		OwningComponent->NotifySkillEnded(this);
	}
}

void USkillBase::NotifyInputReleased()
{
	if (!bIsActive)
	{
		return;
	}
	NativeOnInputReleased();
	OnInputReleased();
}

void USkillBase::NotifyRemoved()
{
	EndTargeting(false);
	EndSkill();
	NativeOnRemoved();
}

float USkillBase::PlaySkillMontage(float PlayRate)
{
	ACharacter* Character = GetOwningCharacter();
	UAnimMontage* Montage = Definition.Montage.LoadSynchronous();
	if (!Character || !Montage)
	{
		return 0.f;
	}
	const float Length = Character->PlayAnimMontage(Montage, PlayRate);
	if (Length > 0.f && OwningComponent && Slot != ESkillSlot::Dash)
		OwningComponent->CastMontage = Montage;
	return Length;
}

ACharacter* USkillBase::GetOwningCharacter() const
{
	return OwningComponent ? Cast<ACharacter>(OwningComponent->GetOwner()) : nullptr;
}

float USkillBase::GetModifiedValue(ESkillStat Stat, float BaseValue) const
{
	return OwningComponent ? OwningComponent->GetModifiedSkillValue(Slot, Stat, BaseValue) : BaseValue;
}

// ----------------------------------------------------------------------------
// Damage
// ----------------------------------------------------------------------------

float USkillBase::ComputeSkillDamage(float BaseDamage, float AttackDamageScaling, bool bCanCrit, bool& bIsCritical)
{
	bIsCritical = false;

	float AttackDamage = 1.f;
	float CritRate = 0.f;
	float CritDamage = 1.5f;

	const ACharacter* Character = GetOwningCharacter();
	if (const UStatsManagerComponent* Stats = Character ? Character->FindComponentByClass<UStatsManagerComponent>() : nullptr)
	{
		AttackDamage = Stats->GetTotal(ECharacterStatType::AttackDamage);
		CritRate = Stats->GetTotal(ECharacterStatType::CriticalRate);
		CritDamage = Stats->GetTotal(ECharacterStatType::CriticalDamage);
	}

	// Attack Damage is a multiplier (base 1.0). Scaling 0.25 = only a quarter of any bonus counts.
	const float AttackFactor = FMath::Max(0.f, 1.f + (AttackDamage - 1.f) * AttackDamageScaling);

	// Damage variance (Project Settings > Game > Balance): same roll as weapons, once per hit, before the crit.
	const float VarianceRoll = UWeaponBalanceLibrary::RollDamageVariance();
	const float Scaled = BaseDamage * AttackFactor * VarianceRoll;

	// Same crit rules as AWeaponBase::ComputeHitDamage: chance clamped 0..1, rolled once,
	// multiplier = Critical Damage stat (base 1.5). Skills have no slot crit bonus.
	// Game rule: abilities never crit on their own. They can only crit while the player has the
	// Skill.CanCrit tag (from an accessory) AND the skill is allowed to (Can Crit in its row).
	const bool bCritUnlocked = OwningComponent && OwningComponent->HasStateTag(TAG_Skill_CanCrit);
	const bool bCritAllowed = bCanCrit && bCritUnlocked;

	// Skill-only crit bonuses on top of the player's stats (Lens / Earring accessories, per slot).
	// Crit Chance Flat 0.1 = +10% chance. Crit Damage Flat 0.25 = x1.5 becomes x1.75.
	const float StatCritRate = CritRate;
	const float StatCritDamage = CritDamage;
	CritRate = GetModifiedValue(ESkillStat::CritChance, CritRate);
	CritDamage = GetModifiedValue(ESkillStat::CritDamage, CritDamage);

	float Final = Scaled;
	if (bCritAllowed && FMath::FRand() < FMath::Clamp(CritRate, 0.f, 1.f))
	{
		bIsCritical = true;
		Final = Scaled * CritDamage;

		// Lets accessories react to skill crits (e.g. Momentum Sigil).
		if (OwningComponent)
		{
			OwningComponent->NotifySkillCrit(Slot);
		}
	}

	if (PathfinderDamageDebug::IsEnabled())
	{
		const FString SkillName = Definition.DisplayName.IsEmpty() ? SkillRow.ToString() : Definition.DisplayName.ToString();
		FString CritPart = !bCanCrit ? FString(TEXT(" (this skill can't crit)"))
			: (!bCritUnlocked ? FString(TEXT(" (crit locked: needs Skill.CanCrit)"))
				: FString::Printf(TEXT(" (no crit, chance %.0f%% = stat %.0f%% + skill bonus)"), CritRate * 100.f, StatCritRate * 100.f));
		if (bIsCritical)
		{
			CritPart = FString::Printf(TEXT(", CRIT x%.2f (stat x%.2f) = %.1f"), CritDamage, StatCritDamage, Final);
		}
		PathfinderDamageDebug::Print(FString::Printf(
			TEXT("[Skill] %s: base %.1f x attack %.2f (stat %.2f, scaling %.2f) x roll %.2f = %.1f%s"),
			*SkillName, BaseDamage, AttackFactor, AttackDamage, AttackDamageScaling, VarianceRoll, Scaled, *CritPart));
	}

	return FMath::Max(0.f, Final);
}

bool USkillBase::ApplySkillDamage(AActor* Target, float BaseDamage, float AttackDamageScaling, bool bCanCrit,
	EDamageResponse Response, float& FinalDamage, bool& bIsCritical)
{
	FinalDamage = 0.f;
	bIsCritical = false;

	UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
	if (!Health)
	{
		return false;
	}

	FDamageInfo Info;
	Info.Amount = ComputeSkillDamage(BaseDamage, AttackDamageScaling, bCanCrit, bIsCritical);
	Info.bIsCritical = bIsCritical;
	Info.DamageResponse = Response;
	Info.Source = EHitSource::Skill;
	Info.HitstopDuration = Response == EDamageResponse::Stagger ? 0.055f : 0.015f;
	Info.bHitstopInstigator = true;
	Info.CastingSkill = const_cast<USkillBase*>(this);
	Info.Instigator = GetOwningCharacter();

	const FVector HitPoint = Target->GetActorLocation();
	const bool bDamaged = Health->TakeDamage(Info, FinalDamage);
	if (bDamaged) PlaySkillFX(ECombatFXEvent::Impact, HitPoint);

	// Heal Per Hit (row): heal the player for a share of their max health for every enemy damaged.
	if (bDamaged && Definition.HealPerHit > 0.f)
	{
		if (UHealthComponent* OwnerHealth = UHealthComponent::FindHealthComponent(GetOwningCharacter()))
		{
			OwnerHealth->Heal(OwnerHealth->GetMaxHealth() * Definition.HealPerHit);
		}
	}
	return bDamaged;
}

// ----------------------------------------------------------------------------
// Aiming
// ----------------------------------------------------------------------------

FVector USkillBase::GetCrosshairAimPoint(float Range) const
{
	const ACharacter* Character = GetOwningCharacter();
	const UWorld* World = GetWorld();
	if (!Character || !World)
	{
		return FVector::ZeroVector;
	}

	// The weapons' crosshair trace: starts level with the character and stops on living enemies and solid scenery.
	return AWeaponBase::FindCrosshairAimPoint(Character, Range);
}

FVector USkillBase::GetGroundTargetLocation(float Range) const
{
	const ACharacter* Character = GetOwningCharacter();
	const UWorld* World = GetWorld();
	if (!Character || !World)
	{
		return FVector::ZeroVector;
	}

	// Where the crosshair points (far trace), flattened and clamped to Range around the player.
	const FVector CharacterLocation = Character->GetActorLocation();
	const FVector AimPoint = GetCrosshairAimPoint(FMath::Max(Range, 1.f) * 4.f);
	FVector Flat = AimPoint - CharacterLocation;
	Flat.Z = 0.f;
	if (Flat.Size() > Range)
	{
		Flat = Flat.GetSafeNormal() * Range;
	}
	const FVector Probe = CharacterLocation + Flat;

	// Drop onto the ground (level geometry only, so enemies don't lift the circle).
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillGroundTarget), false);
	FCollisionResponseParams Responses;
	const ECollisionChannel Channel = GetWorldTraceSettings(Params, Responses);
	const FVector Start = Probe + FVector(0.f, 0.f, 500.f);
	const FVector End = Probe - FVector(0.f, 0.f, 3000.f);
	if (World->LineTraceSingleByChannel(Hit, Start, End, Channel, Params, Responses))
	{
		return Hit.ImpactPoint;
	}

	// No ground found: use the player's feet height.
	return FVector(Probe.X, Probe.Y, CharacterLocation.Z - Character->GetSimpleCollisionHalfHeight());
}

FVector USkillBase::GetRangedMuzzleLocation() const
{
	const ACharacter* Character = GetOwningCharacter();
	if (!Character)
	{
		return FVector::ZeroVector;
	}

	static const FName MuzzleSocket(TEXT("Muzzle"));
	if (const AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(Character))
	{
		if (const USceneComponent* RangedMesh = Weapon->GetRangedMesh())
		{
			return RangedMesh->DoesSocketExist(MuzzleSocket)
				? RangedMesh->GetSocketLocation(MuzzleSocket)
				: RangedMesh->GetComponentLocation();
		}
	}
	return Character->GetActorLocation() + FVector(0.f, 0.f, 50.f);
}

// ----------------------------------------------------------------------------
// Targeting
// ----------------------------------------------------------------------------

bool USkillBase::IsValidEnemy(const AActor* Actor) const
{
	if (!Actor || Actor == GetOwningCharacter())
	{
		return false;
	}
	if (const APawn* Pawn = Cast<APawn>(Actor); Pawn && Pawn->IsPlayerControlled())
	{
		return false;
	}
	const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Actor);
	return Health && !Health->IsDead();
}

bool USkillBase::HasLineOfSight(const FVector& From, const AActor* Target) const
{
	const UWorld* World = GetWorld();
	if (!World || !Target)
	{
		return false;
	}
	// Level geometry only (same rules as the ground / wall traces): enemies never block the view.
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillLineOfSight), false);
	FCollisionResponseParams Responses;
	const ECollisionChannel Channel = GetWorldTraceSettings(Params, Responses);
	Params.AddIgnoredActor(Target);
	return !World->LineTraceSingleByChannel(Hit, From, Target->GetActorLocation(), Channel, Params, Responses);
}

bool USkillBase::TeleportBehindTarget(AActor* Target)
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !Target || !World)
	{
		return false;
	}

	const FVector TargetLocation = Target->GetActorLocation();
	float TargetRadius = 0.f;
	float TargetHalfHeight = 0.f;
	Target->GetSimpleCollisionCylinder(TargetRadius, TargetHalfHeight);
	const float MyRadius = Character->GetSimpleCollisionRadius();
	const float MyHalfHeight = Character->GetSimpleCollisionHalfHeight();

	// "Behind" = opposite the way the enemy faces (fallback: the far side from the player).
	FVector Back = -Target->GetActorForwardVector().GetSafeNormal2D();
	if (Back.IsNearlyZero())
	{
		Back = (TargetLocation - Character->GetActorLocation()).GetSafeNormal2D();
	}
	const float Distance = TargetRadius + MyRadius + 30.f;
	const float FeetZ = TargetLocation.Z - TargetHalfHeight + MyHalfHeight + 2.f;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillTeleportBehind), false);
	FCollisionResponseParams Responses;
	const ECollisionChannel Channel = GetWorldTraceSettings(Params, Responses);
	Params.AddIgnoredActor(Target);

	for (const float Angle : { 0.f, 45.f, -45.f, 90.f, -90.f, 180.f })
	{
		FVector Spot = TargetLocation + Back.RotateAngleAxis(Angle, FVector::UpVector) * Distance;
		Spot.Z = FeetZ;

		// Never through a wall: the spot must be reachable from the enemy in a straight line.
		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, TargetLocation, Spot, Channel, Params, Responses))
		{
			continue;
		}

		const FRotator Facing(0.f, (TargetLocation - Spot).Rotation().Yaw, 0.f);
		if (Character->TeleportTo(Spot, Facing)) // checks there is room for the capsule
		{
			if (AController* Controller = Character->GetController())
			{
				Controller->SetControlRotation(FRotator(Controller->GetControlRotation().Pitch, Facing.Yaw, 0.f));
			}
			return true;
		}
	}
	return false;
}

AActor* USkillBase::FindNearestVisibleEnemy(FVector Origin, float Range, const TArray<AActor*>& Exclude) const
{
	const UWorld* World = GetWorld();
	if (!World || Range <= 0.f)
	{
		return nullptr;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillFindNearestEnemy), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Range), Params);

	// Closest first, then the first one that can actually be seen.
	TArray<TPair<float, AActor*>> Candidates;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (!IsValidEnemy(Actor) || Exclude.Contains(Actor)
			|| Candidates.ContainsByPredicate([Actor](const TPair<float, AActor*>& C) { return C.Value == Actor; }))
		{
			continue;
		}
		Candidates.Emplace(FVector::DistSquared(Origin, Actor->GetActorLocation()), Actor);
	}
	Candidates.Sort([](const TPair<float, AActor*>& A, const TPair<float, AActor*>& B) { return A.Key < B.Key; });

	for (const TPair<float, AActor*>& Candidate : Candidates)
	{
		if (HasLineOfSight(Origin, Candidate.Value))
		{
			return Candidate.Value;
		}
	}
	return nullptr;
}

AActor* USkillBase::FindLowestHealthVisibleEnemy(FVector Origin, float Range, bool bUseHealthPercent, const TArray<AActor*>& Exclude) const
{
	const UWorld* World = GetWorld();
	if (!World || Range <= 0.f)
	{
		return nullptr;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillFindLowestHealthEnemy), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Range), Params);

	AActor* Best = nullptr;
	float BestHealth = TNumericLimits<float>::Max();
	TSet<AActor*> Checked;

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (!Actor || Checked.Contains(Actor))
		{
			continue;
		}
		Checked.Add(Actor);

		if (!IsValidEnemy(Actor) || Exclude.Contains(Actor))
		{
			continue;
		}
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Actor);
		if (!Health)
		{
			continue;
		}

		float Value = Health->GetCurrentHealth();
		if (bUseHealthPercent)
		{
			const float MaxHealth = Health->GetMaxHealth();
			Value = MaxHealth > 0.f ? Value / MaxHealth : 1.f;
		}

		// Cheap health check first, the line-of-sight trace only for a new best.
		if (Value < BestHealth && HasLineOfSight(Origin, Actor))
		{
			Best = Actor;
			BestHealth = Value;
		}
	}
	return Best;
}

AActor* USkillBase::FindEnemyNearestCrosshair(float Range, float MaxAngle) const
{
	const ACharacter* Character = GetOwningCharacter();
	const UWorld* World = GetWorld();
	if (!Character || !World || Range <= 0.f)
	{
		return nullptr;
	}

	// The camera's view (what the crosshair points along).
	FVector ViewLocation = Character->GetActorLocation();
	FRotator ViewRotation = Character->GetControlRotation();
	if (const APlayerController* PC = Cast<APlayerController>(Character->GetController()))
	{
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	const FVector ViewDirection = ViewRotation.Vector();
	const FVector Origin = Character->GetActorLocation();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(MaxAngle, 0.f, 180.f)));

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillFindCrosshairEnemy), false);
	IgnoreOwnerAndGear(Params);
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Range), Params);

	// Closest to the crosshair first (largest dot product = smallest angle).
	TArray<TPair<float, AActor*>> Candidates;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (!IsValidEnemy(Actor)
			|| Candidates.ContainsByPredicate([Actor](const TPair<float, AActor*>& C) { return C.Value == Actor; }))
		{
			continue;
		}
		const float Dot = FVector::DotProduct(ViewDirection, (Actor->GetActorLocation() - ViewLocation).GetSafeNormal());
		if (Dot >= MinDot)
		{
			Candidates.Emplace(Dot, Actor);
		}
	}
	Candidates.Sort([](const TPair<float, AActor*>& A, const TPair<float, AActor*>& B) { return A.Key > B.Key; });

	for (const TPair<float, AActor*>& Candidate : Candidates)
	{
		if (HasLineOfSight(Origin, Candidate.Value))
		{
			return Candidate.Value;
		}
	}
	return nullptr;
}

bool USkillBase::IsDashEscapeInput(const FVector& MovementInput, const FVector& CameraForward)
{
	const FVector FlatInput = MovementInput.GetSafeNormal2D();
	if (FlatInput.IsNearlyZero())
	{
		return false;
	}
	const FVector FlatForward = CameraForward.GetSafeNormal2D();
	if (FlatForward.IsNearlyZero())
	{
		return false;
	}
	const float Forward = FVector::DotProduct(FlatInput, FlatForward);
	const float Side = FVector::CrossProduct(FlatForward, FlatInput).Z;
	return Forward < 0.35f || FMath::Abs(Side) > 0.6f;
}

AActor* USkillBase::FindCameraDashAssistTarget(float MaxTravelDistance, float& OutEdgeDistance) const
{
	OutEdgeDistance = 0.f;
	const ACharacter* Character = GetOwningCharacter();
	const UWorld* World = GetWorld();
	const float Range = FMath::Min(Definition.DashAssistRange, MaxTravelDistance);
	if (!Character || !World || Range <= 0.f || Definition.DashAssistAngle <= 0.f)
	{
		return nullptr;
	}

	FVector ViewLocation = Character->GetActorLocation();
	FRotator ViewRotation = Character->GetControlRotation();
	if (const APlayerController* PC = Cast<APlayerController>(Character->GetController()))
	{
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	const FVector ViewForward = ViewRotation.Vector();
	const FVector Origin = Character->GetActorLocation();
	float MyRadius = 0.f;
	float MyHalfHeight = 0.f;
	Character->GetSimpleCollisionCylinder(MyRadius, MyHalfHeight);

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillCameraDashAssist), false, Character);
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Range + MyRadius), Params);

	AActor* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!Candidate || !IsValidEnemy(Candidate))
		{
			continue;
		}
		float Radius = 0.f;
		float HalfHeight = 0.f;
		Candidate->GetSimpleCollisionCylinder(Radius, HalfHeight);
		const FVector ToTarget = Candidate->GetActorLocation() - Origin;
		const float FeetDifference = (ToTarget.Z - HalfHeight) + MyHalfHeight;
		if (FMath::Abs(FeetDifference) > 250.f)
		{
			continue;
		}
		const float EdgeDistance = FMath::Max(0.f, ToTarget.Size2D() - Radius - MyRadius);
		if (EdgeDistance < Definition.DashAssistMinDistance || EdgeDistance > Range)
		{
			continue;
		}
		const FVector FromView = (Candidate->GetActorLocation() - ViewLocation).GetSafeNormal();
		if (FromView.IsNearlyZero())
		{
			continue;
		}
		const float Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(ViewForward, FromView), -1.f, 1.f)));
		if (Angle > Definition.DashAssistAngle)
		{
			continue;
		}
		// Center of the view dominates; distance only breaks near ties.
		const float Score = Angle / Definition.DashAssistAngle + 0.2f * EdgeDistance / Range;
		if (Score < BestScore && HasLineOfSight(Origin, Candidate))
		{
			Best = Candidate;
			BestScore = Score;
			OutEdgeDistance = EdgeDistance;
		}
	}
	return Best;
}

FVector USkillBase::ComputeAimLocation() const
{
	return IndicatorShape == EAimIndicatorShape::Line
		? GetCrosshairAimPoint(Definition.Range)
		: GetGroundTargetLocation(Definition.Range);
}

float USkillBase::ComputeLineLength(const FVector& FlatDirection) const
{
	const ACharacter* Character = GetOwningCharacter();
	const UWorld* World = GetWorld();
	const float Range = Definition.Range;
	if (!Character || !World)
	{
		return Range;
	}

	// Stop the rectangle at the first wall (level geometry only, enemies don't shorten it).
	const FVector Start = Character->GetActorLocation();
	const FVector End = Start + FlatDirection * Range;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillLineIndicator), false);
	FCollisionResponseParams Responses;
	const ECollisionChannel Channel = GetWorldTraceSettings(Params, Responses);
	if (World->LineTraceSingleByChannel(Hit, Start, End, Channel, Params, Responses))
	{
		return Hit.Distance;
	}
	return Range;
}

void USkillBase::IgnoreOwnerAndGear(FCollisionQueryParams& Params) const
{
	ACharacter* Character = GetOwningCharacter();
	if (!Character)
	{
		return;
	}
	Params.AddIgnoredActor(Character);

	// Weapons attached to the character (in a socket or floating at an offset).
	TArray<AActor*> Attached;
	Character->GetAttachedActors(Attached, true, true);
	Params.AddIgnoredActors(Attached);

	// Anything spawned with the character as its Owner, attached or not.
	for (AActor* Child : Character->Children)
	{
		if (Child)
		{
			Params.AddIgnoredActor(Child);
		}
	}
}

ECollisionChannel USkillBase::GetWorldTraceSettings(FCollisionQueryParams& Params, FCollisionResponseParams& Responses) const
{
	IgnoreOwnerAndGear(Params);

	// Trace like the player's capsule moves: same channel, same responses. Walls and floors block it
	// whether they are Static or Dynamic meshes; triggers / pickups (overlap only) never do.
	ECollisionChannel Channel = ECC_Pawn;
	const ACharacter* Character = GetOwningCharacter();
	if (const UCapsuleComponent* Capsule = Character ? Character->GetCapsuleComponent() : nullptr)
	{
		Channel = Capsule->GetCollisionObjectType();
		Responses.CollisionResponse = Capsule->GetCollisionResponseToChannels();
	}

	// Enemies (and other characters) never count as ground or walls for skills.
	Responses.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);
	return Channel;
}

void USkillBase::BeginTargeting()
{
	UWorld* World = GetWorld();
	if (bIsTargeting || !World)
	{
		return;
	}
	bIsTargeting = true;
	bHasAimedLocation = false;
	TargetingStartTime = World->GetTimeSeconds();
	LastAimHoldTime = 0.f;

	if (TargetIndicatorClass)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		TargetIndicator = World->SpawnActor<ASkillTargetIndicator>(TargetIndicatorClass, ComputeAimLocation(),
			FRotator::ZeroRotator, Params);
		if (TargetIndicator && IndicatorShape == EAimIndicatorShape::Circle)
		{
			TargetIndicator->SetIndicatorRadius(GetModifiedValue(ESkillStat::Radius, Definition.Radius));
		}
		else if (TargetIndicator && IndicatorShape == EAimIndicatorShape::Cone)
		{
			TargetIndicator->SetIndicatorCone(GetModifiedValue(ESkillStat::Radius, Definition.Radius), Definition.SpreadAngle);
		}
	}

	SetAimMovementMode(true);

	UpdateTargeting();
	World->GetTimerManager().SetTimer(TargetingTimer, this, &USkillBase::UpdateTargeting, 1.f / 60.f, true);

	OnTargetingStarted();
}

void USkillBase::UpdateTargeting()
{
	AimedLocation = ComputeAimLocation();
	if (!TargetIndicator)
	{
		return;
	}

	if (IndicatorShape == EAimIndicatorShape::Circle)
	{
		TargetIndicator->SetActorLocation(AimedLocation + FVector(0.f, 0.f, 2.f));
		return;
	}

	// Line / Cone: starts at the player's feet and points (flat) toward the aimed point.
	const ACharacter* Character = GetOwningCharacter();
	if (!Character)
	{
		return;
	}
	FVector FlatDirection = AimedLocation - Character->GetActorLocation();
	FlatDirection.Z = 0.f;
	FlatDirection = FlatDirection.GetSafeNormal();
	if (FlatDirection.IsNearlyZero())
	{
		FlatDirection = Character->GetActorForwardVector().GetSafeNormal2D();
	}

	const FVector Feet = Character->GetActorLocation() - FVector(0.f, 0.f, Character->GetSimpleCollisionHalfHeight());
	TargetIndicator->SetActorLocationAndRotation(Feet + FVector(0.f, 0.f, 2.f), FlatDirection.Rotation());
	if (IndicatorShape == EAimIndicatorShape::Line)
	{
		TargetIndicator->SetIndicatorLine(ComputeLineLength(FlatDirection),
			GetModifiedValue(ESkillStat::Radius, Definition.Radius) * 2.f);
	}
}

void USkillBase::EndTargeting(bool bKeepAimedLocation)
{
	if (!bIsTargeting)
	{
		return;
	}
	if (bKeepAimedLocation)
	{
		UpdateTargeting(); // final position at the moment of release
	}
	// Charge-up skills read how long it was held (the tap window before the indicator counts too).
	LastAimHoldTime = bKeepAimedLocation ? GetCurrentAimHoldTime() : 0.f;
	bIsTargeting = false;
	bHasAimedLocation = bKeepAimedLocation;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TargetingTimer);
	}
	if (TargetIndicator)
	{
		TargetIndicator->Destroy();
		TargetIndicator = nullptr;
	}

	SetAimMovementMode(false);

	OnTargetingEnded(bKeepAimedLocation);
}

void USkillBase::SetAimMovementMode(bool bEnable)
{
	ACharacter* Character = GetOwningCharacter();
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;

	if (bEnable)
	{
		if (bAimModeApplied || !Character)
		{
			return;
		}
		bAimModeApplied = true;

		// Rooted: ignore WASD. The camera (mouse) still works because only MOVE input is ignored.
		if (bLockMovementWhileAiming)
		{
			if (AController* Controller = Character->GetController())
			{
				Controller->SetIgnoreMoveInput(true);
				LockedController = Controller;
			}
			if (Movement && !Movement->IsFalling())
			{
				Movement->StopMovementImmediately();
			}
		}

		// Face the camera: the standard "aim mode" swap (turn with the controller, not with movement).
		if (bFaceAimWhileAiming && Movement)
		{
			bSavedOrientRotationToMovement = Movement->bOrientRotationToMovement;
			bSavedUseControllerDesiredRotation = Movement->bUseControllerDesiredRotation;
			Movement->bOrientRotationToMovement = false;
			Movement->bUseControllerDesiredRotation = true;
		}
		return;
	}

	if (!bAimModeApplied)
	{
		return;
	}
	bAimModeApplied = false;

	if (LockedController.IsValid())
	{
		LockedController->SetIgnoreMoveInput(false);
	}
	LockedController.Reset();

	if (bFaceAimWhileAiming && Movement)
	{
		Movement->bOrientRotationToMovement = bSavedOrientRotationToMovement;
		Movement->bUseControllerDesiredRotation = bSavedUseControllerDesiredRotation;
	}
}

float USkillBase::GetCurrentAimHoldTime() const
{
	const UWorld* World = GetWorld();
	if (!bIsTargeting || !World)
	{
		return 0.f;
	}
	return static_cast<float>(World->GetTimeSeconds() - TargetingStartTime) + TapThreshold;
}

float USkillBase::ConsumeAimHoldTime()
{
	const float Held = LastAimHoldTime;
	LastAimHoldTime = 0.f;
	return Held;
}

bool USkillBase::ConsumeAimedLocation(FVector& OutLocation)
{
	if (!bHasAimedLocation)
	{
		return false;
	}
	OutLocation = AimedLocation;
	bHasAimedLocation = false;
	return true;
}
