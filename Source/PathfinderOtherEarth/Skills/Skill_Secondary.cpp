#include "Skills/Skill_Secondary.h"
#include "Skills/SkillComponent.h"
#include "Skills/Skill_FanStance.h"
#include "Skills/SkillTargetIndicator.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "TimerManager.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"

namespace SecondaryRows
{
	const FName Sweep(TEXT("Secondary_Rogue"));
	const FName Soul(TEXT("Secondary_Assassin"));
	const FName BurstRing(TEXT("Secondary_Daredevil"));
	const FName Precision(TEXT("Secondary_Ranger"));
	const FName Crescent(TEXT("Secondary_Crossbowman"));
	const FName Fan(TEXT("Secondary_Deadeye"));
	const FName Well(TEXT("Secondary_Wizard"));
	const FName Rift(TEXT("Secondary_BattleMage"));
	const FName Combo(TEXT("Secondary_Monk"));
	const FName Cry(TEXT("Secondary_Warrior"));
	const FName Rend(TEXT("Secondary_DarkKnight"));
}

float USkill_Secondary::Range() const
{
	return FMath::Max(1.f, GetModifiedValue(ESkillStat::Distance, Definition.Range));
}

float USkill_Secondary::Radius() const
{
	return FMath::Max(1.f, GetModifiedValue(ESkillStat::Radius, Definition.Radius));
}

float USkill_Secondary::Duration() const
{
	return FMath::Max(0.05f, GetModifiedValue(ESkillStat::Duration, Definition.EffectDuration));
}

FVector USkill_Secondary::AimDirection() const
{
	const ACharacter* Character = GetOwningCharacter();
	const FVector Aim = GetCrosshairAimPoint(Range() * 4.f) - Character->GetActorLocation();
	return Aim.GetSafeNormal2D(UE_SMALL_NUMBER, Character->GetActorForwardVector().GetSafeNormal2D());
}

bool USkill_Secondary::CanActivate_Implementation() const
{
	if (!Super::CanActivate_Implementation() || !GetWorld())
	{
		return false;
	}
	if (GetSkillRow() == SecondaryRows::Soul)
	{
		return !GetOwningCharacter()->GetCharacterMovement()->IsFalling()
			&& FindEnemyNearestCrosshair(Range(), Definition.SpreadAngle) != nullptr;
	}
	return true;
}

TArray<AActor*> USkill_Secondary::Targets(const FVector& Start, const FVector& End, float Width) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SecondarySweep), false);
	IgnoreOwnerAndGear(Params);
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Width), Params);
	TArray<AActor*> Result;
	for (const FHitResult& Hit : Hits)
	{
		AActor* Enemy = Hit.GetActor();
		if (IsValidEnemy(Enemy) && HasLineOfSight(Start, Enemy))
		{
			Result.AddUnique(Enemy);
		}
	}
	return Result;
}

bool USkill_Secondary::BeginCastFX(int32 StrikeNumber, bool bClosedFan)
{
	bool bPlayed = false;
	if (UAnimMontage* Montage = Definition.Montage.LoadSynchronous())
	{
		if (auto* Anim = GetOwningCharacter()->GetMesh()->GetAnimInstance())
		{
			const float Start = FMath::Clamp(MontageStartSeconds, 0.f, FMath::Max(0.f, Montage->GetPlayLength() - KINDA_SMALL_NUMBER));
			bPlayed = Anim->Montage_Play(Montage, 1.f, EMontagePlayReturnType::MontageLength, Start) > 0.f;
		}
	}
	PlaySkillFX(ECombatFXEvent::Release, GetOwningCharacter()->GetActorLocation());
	OnCastFX(GetOwningCharacter()->GetActorLocation(), Heading, StrikeNumber, bClosedFan);
	return bPlayed;
}

bool USkill_Secondary::Strike(AActor* Enemy, float Scale)
{
	float FinalDamage = 0.f;
	bool bCrit = false;
	const FVector Location = IsValid(Enemy) ? Enemy->GetActorLocation() : Origin;
	const bool bHit = IsValidEnemy(Enemy) && ApplySkillDamage(Enemy, GetModifiedValue(ESkillStat::Damage, Definition.Damage) * Scale,
		Definition.AttackDamageScaling, Definition.bCanCrit, EDamageResponse::DefaultReaction, FinalDamage, bCrit);
	if (bHit && FinalDamage > 0.f)
	{
		OnHitFX(Enemy, Location, FinalDamage, bCrit);
	}
	return bHit;
}

void USkill_Secondary::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	if (!Character || !GetWorld() || !OwningComponent)
	{
		EndSkill();
		return;
	}
	Origin = Character->GetActorLocation();
	Heading = AimDirection();
	const FName Row = GetSkillRow();
	if (Row == SecondaryRows::Precision || Row == SecondaryRows::Cry)
	{
		if (bBuffFXActive)
		{
			ExpireBuff();
		}
		AttacksLeft = Row == SecondaryRows::Cry ? Definition.ProjectileCount : 1;
		if (Row == SecondaryRows::Cry)
		{
			if (auto* Health = UHealthComponent::FindHealthComponent(Character))
			{
				Health->SetDamageTakenModifier(Row, -Definition.SecondaryMagnitude);
			}
		}
		GetWorld()->GetTimerManager().SetTimer(BuffTimer, this, &USkill_Secondary::ExpireBuff, Duration(), false);
		bBuffFXActive = true;
		BeginCastFX();
		OnBuffStarted(Duration());
		EndSkill();
		return;
	}

	if (Row == SecondaryRows::Soul)
	{
		BeginSoulTie();
	}
	else if (Row == SecondaryRows::Crescent)
	{
		BeginCrescent();
	}
	else if (Row == SecondaryRows::Well || Row == SecondaryRows::Rift)
	{
		BeginField();
	}
	else
	{
		Burst();
		EndSkill();
		return;
	}
	if (IsActive())
	{
		LastUpdate = GetWorld()->GetTimeSeconds();
		GetWorld()->GetTimerManager().SetTimer(StepTimer, this, &USkill_Secondary::Step, 1.f / 60.f, true);
	}
}

// War Cry snapshots once per shot or swing, before projectiles or melee hit windows are created.
float USkill_Secondary::ConsumeAttackMultiplier()
{
	if (GetSkillRow() != SecondaryRows::Cry || AttacksLeft <= 0)
	{
		return 1.f;
	}
	--AttacksLeft;
	return 1.f + Definition.Magnitude;
}

float USkill_Secondary::PrecisionMultiplier(const AActor* Target) const
{
	const ACharacter* Character = GetOwningCharacter();
	if (GetSkillRow() != SecondaryRows::Precision || AttacksLeft <= 0 || !Character || !Target)
	{
		return 1.f;
	}
	const double Distance = FVector::Dist(Character->GetActorLocation(), Target->GetActorLocation());
	return 1.f + FMath::Lerp(Definition.Magnitude, Definition.SecondaryMagnitude, float(FMath::Clamp(Distance / Range(), 0., 1.)));
}

void USkill_Secondary::ConsumePrecision(AActor* Target, float Damage, bool bCritical)
{
	if (GetSkillRow() == SecondaryRows::Precision && AttacksLeft > 0 && Target)
	{
		GetWorld()->GetTimerManager().ClearTimer(BuffTimer);
		ExpireBuff();
		PlaySkillFX(ECombatFXEvent::Impact, Target->GetActorLocation());
		OnHitFX(Target, Target->GetActorLocation(), Damage, bCritical);
	}
}

void USkill_Secondary::ExpireBuff()
{
	AttacksLeft = 0;
	if (GetSkillRow() == SecondaryRows::Cry)
	{
		if (auto* Health = UHealthComponent::FindHealthComponent(GetOwningCharacter()))
		{
			Health->RemoveDamageTakenModifier(GetSkillRow());
		}
	}
	if (bBuffFXActive)
	{
		bBuffFXActive = false;
		OnBuffEnded();
	}
}

void USkill_Secondary::ShowArea(const FVector& At, const FVector& Forward, float Length, float Width, float Life, bool bCone)
{
	const TCHAR* Path = bCone ? TEXT("/Game/Systems/Skills_System/BP_ConeIndicator.BP_ConeIndicator_C")
		: TEXT("/Game/Systems/Skills_System/BP_LineIndicator.BP_LineIndicator_C");
	if (UClass* Type = LoadClass<ASkillTargetIndicator>(nullptr, Path))
	{
		if (auto* Marker = GetWorld()->SpawnActor<ASkillTargetIndicator>(Type, At + FVector(0, 0, 4), Forward.Rotation()))
		{
			Marker->SetActorEnableCollision(false);
			Marker->SetLifeSpan(Life);
			if (bCone)
			{
				Marker->SetIndicatorCone(Length, Width);
			}
			else
			{
				Marker->SetIndicatorLine(Length, Width);
			}
		}
	}
}

void USkill_Secondary::Burst()
{
	const FName Row = GetSkillRow();
	const auto* Fan = Cast<USkill_FanStance>(OwningComponent->GetSkill(ESkillSlot::Basic));
	const bool bPierce = Row == SecondaryRows::Fan && Fan && Fan->IsClosed();
	const bool bCombo = Row == SecondaryRows::Combo;
	const bool bMontagePlayed = BeginCastFX(bCombo ? ComboStep + 1 : 0, bPierce);
	if (bCombo && !bMontagePlayed)
	{
		// Use raw sequences so ordinary weapon hit notifies cannot add another hit to E.
		const bool bKick = ComboStep >= 2;
		const TCHAR* Clip = bKick
			? TEXT("/Game/Animations/Classes/Monk/AS_Monk_Melee_03.AS_Monk_Melee_03")
			: TEXT("/Game/Animations/Classes/Monk/AS_Monk_Melee_01.AS_Monk_Melee_01");
		UAnimInstance* Anim = GetOwningCharacter()->GetMesh()->GetAnimInstance();
		if (UAnimSequence* Sequence = LoadObject<UAnimSequence>(nullptr, Clip); Anim && Sequence)
		{
			const float Start = bKick ? Sequence->GetPlayLength() * 0.65f : 0.f;
			Anim->PlaySlotAnimationAsDynamicMontage(Sequence, TEXT("DefaultSlot"), 0.06f, 0.12f, 1.f, 1, -1.f, Start);
		}
	}
	const float Reach = bPierce ? Range() : Radius();
	const float Angle = Definition.SpreadAngle;
	const float HalfWidth = Definition.SecondaryMagnitude;
	const FVector End = bPierce ? Origin + Heading * Reach : Origin;
	const FVector Feet = Origin - FVector(0, 0, GetOwningCharacter()->GetSimpleCollisionHalfHeight());
	ShowArea(Feet, Heading, Reach, bPierce ? HalfWidth * 2.f : Angle, 0.2f, !bPierce);
	for (AActor* Enemy : Targets(Origin, End, bPierce ? HalfWidth : Reach))
	{
		const FVector Delta = Enemy->GetActorLocation() - Origin;
		if (FMath::Abs(Delta.Z) > 180.f || (!bPierce && Angle < 360.f &&
			FVector::DotProduct(Heading, Delta.GetSafeNormal2D()) < FMath::Cos(FMath::DegreesToRadians(Angle * 0.5f))))
		{
			continue;
		}
		float Scale = 1.f;
		UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Enemy);
		if (Row == SecondaryRows::Sweep && Status && Status->IsSlowed())
		{
			Scale += Definition.Magnitude;
		}
		else if (Row == SecondaryRows::BurstRing && Delta.Size2D() >= Reach * Definition.SecondaryMagnitude)
		{
			Scale += Definition.Magnitude;
		}
		else if (Row == SecondaryRows::Rend && UHealthComponent::FindHealthComponent(Enemy)->GetHealthPercent() < Definition.SecondaryMagnitude)
		{
			Scale += Definition.Magnitude;
		}
		else if (bPierce)
		{
			Scale = Definition.Magnitude / FMath::Max(Definition.Damage, 1.f);
		}
		if (Strike(Enemy, Scale) && bCombo && ++ComboHits.FindOrAdd(Enemy) == 4 && IsValid(Status))
		{
			Status->ApplyArmorBreak(Row, Duration());
		}
	}
	if (bCombo)
	{
		// Two punches, then three kicks. Each target earns its own four-hit threshold.
		if (++ComboStep == 5)
		{
			ResetCombo();
		}
		else
		{
			GetWorld()->GetTimerManager().SetTimer(ComboTimer, this, &USkill_Secondary::ResetCombo, Definition.Magnitude, false);
		}
	}
}

void USkill_Secondary::ResetCombo()
{
	ComboHits.Reset();
	ComboStep = 0;
}

void USkill_Secondary::BeginSoulTie()
{
	ACharacter* Character = GetOwningCharacter();
	AActor* Target = FindEnemyNearestCrosshair(Range(), Definition.SpreadAngle);
	if (!Target)
	{
		EndSkill();
		OwningComponent->RefundCharge(GetSlot());
		return;
	}
	Heading = (Target->GetActorLocation() - Origin).GetSafeNormal2D();
	float Travel = FVector::Dist2D(Origin, Target->GetActorLocation()) + Definition.Magnitude;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SoulTiePath), false);
	FCollisionResponseParams Responses;
	const ECollisionChannel Channel = GetWorldTraceSettings(Params, Responses);
	const float HalfHeight = Character->GetSimpleCollisionHalfHeight();
	const float BodyRadius = Character->GetSimpleCollisionRadius();
	FHitResult Hit;
	if (GetWorld()->SweepSingleByChannel(Hit, Origin, Origin + Heading * Travel, FQuat::Identity, Channel,
		FCollisionShape::MakeCapsule(BodyRadius, HalfHeight - 3.f), Params, Responses))
	{
		Travel = FMath::Max(0.f, Hit.Distance - 2.f);
	}
	// Stop before gaps, even if the target is standing beyond one.
	for (float D = 0.f; D < Travel; )
	{
		const float Next = FMath::Min(Travel, D + BodyRadius);
		const FVector Probe = Origin + Heading * Next;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Probe, Probe - FVector(0, 0, HalfHeight + 80.f), Channel, Params, Responses)
			|| !Character->GetCharacterMovement()->IsWalkable(Hit))
		{
			Travel = D;
			break;
		}
		D = Next;
	}
	if (Travel < BodyRadius || Heading.IsNearlyZero())
	{
		EndSkill();
		OwningComponent->RefundCharge(GetSlot());
		return;
	}
	Previous = Origin;
	Remaining = Duration();
	auto* Capsule = Character->GetCapsuleComponent();
	PreviousPawnResponse = Capsule->GetCollisionResponseToChannel(ECC_Pawn);
	Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	bChangedCollision = true;
	TSharedPtr<FRootMotionSource_ConstantForce> Force = MakeShared<FRootMotionSource_ConstantForce>();
	Force->InstanceName = TEXT("SoulTie");
	Force->Priority = 6;
	Force->AccumulateMode = ERootMotionAccumulateMode::Override;
	Force->Duration = Remaining;
	Force->Force = Heading * (Travel / Remaining);
	Force->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	Force->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	MotionId = Character->GetCharacterMovement()->ApplyRootMotionSource(Force);
	BeginCastFX();
}

void USkill_Secondary::BeginCrescent()
{
	Previous = Origin;
	Remaining = Range();
	// Bound the return if the owner outruns the disc or speed is tuned to zero.
	GetWorld()->GetTimerManager().SetTimer(BuffTimer, this, &USkill_Secondary::StopCrescent,
		FMath::Max(3.f, 4.f * Range() / FMath::Max(1.f, Definition.ProjectileSpeed)), false);
	bReturning = false;
	BeginCastFX();
	if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/items/Weapons/Crossbowman_Weapon/SM_AstralChakram.SM_AstralChakram")))
	{
		auto* Visual = NewObject<UStaticMeshComponent>(GetOwningCharacter());
		Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Visual->SetStaticMesh(Mesh);
		Visual->SetWorldLocation(Origin);
		Visual->RegisterComponent();
		Disc = Visual;
		OnChakramLaunched(Visual);
	}
}

void USkill_Secondary::SweepPath(const FVector& To)
{
	for (AActor* Enemy : Targets(Previous, To, Radius()))
	{
		if (!HitThisPass.Contains(Enemy))
		{
			HitThisPass.Add(Enemy);
			Strike(Enemy);
		}
	}
	Previous = To;
}

void USkill_Secondary::StopCrescent()
{
	EndSkill();
}

void USkill_Secondary::StepCrescent(float Delta)
{
	const FVector Home = GetOwningCharacter()->GetActorLocation();
	if (bReturning)
	{
		Heading = (Home - Previous).GetSafeNormal();
		Remaining = FVector::Dist(Home, Previous);
	}
	const float Move = FMath::Min(Remaining, Definition.ProjectileSpeed * Delta);
	FVector To = Previous + Heading * Move;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CrescentPath), false);
	FCollisionResponseParams Responses;
	const ECollisionChannel Channel = GetWorldTraceSettings(Params, Responses);
	FHitResult Wall;
	if (GetWorld()->LineTraceSingleByChannel(Wall, Previous, To, Channel, Params, Responses))
	{
		To = Wall.Location - Heading * 2.f;
		Remaining = 0.f;
	}
	SweepPath(To);
	if (Disc.IsValid())
	{
		Disc->SetWorldLocation(To);
		Disc->AddLocalRotation(FRotator(0.f, Delta * 1080.f, 0.f));
	}
	Remaining -= Move;
	if (Remaining <= 1.f)
	{
		if (bReturning)
		{
			EndSkill();
			return;
		}
		bReturning = true;
		HitThisPass.Reset();
	}
}

void USkill_Secondary::BeginField()
{
	const FVector Ground = GetGroundTargetLocation(Range());
	BeginCastFX();
	Origin = Ground + FVector(0, 0, GetOwningCharacter()->GetSimpleCollisionHalfHeight());
	Remaining = Duration();
	if (GetSkillRow() == SecondaryRows::Rift)
	{
		Heading = FVector::CrossProduct(FVector::UpVector, Heading);
		ShowArea(Ground - Heading * Radius(), Heading, Radius() * 2.f, Definition.Magnitude * 2.f, Remaining, false);
	}
	else
	{
		ShowArea(Ground, Heading, Radius(), 360.f, Remaining, true);
	}
	OnFieldCreated(Ground, Heading, Radius(), Remaining);
	StepField(0.f);
}

void USkill_Secondary::StepField(float Delta)
{
	const bool bRift = GetSkillRow() == SecondaryRows::Rift;
	const float Width = bRift ? Definition.Magnitude : Radius();
	const FVector Offset = bRift ? Heading * Radius() : FVector::ZeroVector;
	TSet<TWeakObjectPtr<AActor>> NowInside;
	for (AActor* Enemy : Targets(Origin - Offset, Origin + Offset, Width))
	{
		if (FMath::Abs(Enemy->GetActorLocation().Z - Origin.Z) > 200.f)
		{
			continue;
		}
		if (bRift)
		{
			NowInside.Add(Enemy);
			if (!Inside.Contains(Enemy))
			{
				Strike(Enemy);
			}
			continue;
		}
		const UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Enemy);
		ACharacter* Victim = Cast<ACharacter>(Enemy);
		if (!Victim || (Status && Status->bImmuneToDisplacement))
		{
			continue;
		}
		FVector Pull = Origin - Victim->GetActorLocation();
		Pull.Z = 0.f;
		const float Travel = FMath::Min(float(Pull.Size()) - 70.f, Definition.Magnitude * Delta);
		if (Travel > 0.f)
		{
			Victim->AddActorWorldOffset(Pull.GetSafeNormal() * Travel, true);
		}
	}
	Inside = MoveTemp(NowInside);
}

void USkill_Secondary::Step()
{
	ACharacter* Character = GetOwningCharacter();
	const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Character);
	if (!Character || !GetWorld() || (Health && Health->IsDead()))
	{
		EndSkill();
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const float Delta = float(Now - LastUpdate);
	if (Delta <= 0.f)
	{
		return;
	}
	LastUpdate = Now;
	if (GetSkillRow() == SecondaryRows::Crescent)
	{
		StepCrescent(Delta);
		return;
	}
	if (GetSkillRow() == SecondaryRows::Soul)
	{
		SweepPath(Character->GetActorLocation());
	}
	else
	{
		StepField(FMath::Min(Remaining, Delta));
	}
	Remaining -= Delta;
	if (Remaining <= 0.f)
	{
		EndSkill();
	}
}

void USkill_Secondary::NativeOnSkillEnded()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(StepTimer);
		if (GetSkillRow() == SecondaryRows::Crescent)
		{
			GetWorld()->GetTimerManager().ClearTimer(BuffTimer);
		}
	}
	if (ACharacter* Character = GetOwningCharacter(); Character && bChangedCollision)
	{
		Character->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, PreviousPawnResponse);
		Character->GetCharacterMovement()->RemoveRootMotionSourceByID(MotionId);
	}
	bChangedCollision = false;
	if (Disc.IsValid())
	{
		Disc->DestroyComponent();
		Disc.Reset();
	}
	HitThisPass.Reset();
	Inside.Reset();
	Super::NativeOnSkillEnded();
}

void USkill_Secondary::NativeOnRemoved()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(ComboTimer);
		GetWorld()->GetTimerManager().ClearTimer(BuffTimer);
	}
	ExpireBuff();
	ResetCombo();
	Super::NativeOnRemoved();
}
