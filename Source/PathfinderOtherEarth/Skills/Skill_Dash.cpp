// Skill_Dash.cpp
// Drop into: Source/PathfinderOtherEarth/Skills/Skill_Dash.cpp

#include "Skills/Skill_Dash.h"
#include "Skills/ClassPassive.h"
#include "Skills/AnimNotifyState_CancelWindow.h"
#include "Skills/SkillComponent.h"
#include "Stats/StatsManagerComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "DrawDebugHelpers.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"

static TAutoConsoleVariable<int32> CVarDashDebugAssist(
	TEXT("Dash.DebugAssist"),
	0,
	TEXT("1 = draw which enemy a dash bends toward (yellow), the direction the player steered (white) and the dash (cyan)."),
	ECVF_Cheat);

namespace
{
	/** Enemies whose feet are farther above or below the player's than this stand on another height level (levels are 3 m apart). */
	constexpr float DashAssistMaxHeightDifference = 250.f;
}

bool USkill_Dash::CanActivate_Implementation() const
{
	if (!Super::CanActivate_Implementation())
	{
		return false;
	}
	const ACharacter* Character = GetOwningCharacter();
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement || Movement->MovementMode == MOVE_None)
	{
		return false;
	}
	return bAllowInAir || !Movement->IsFalling();
}

float USkill_Dash::GetSideInputSign() const
{
	const ACharacter* Character = GetOwningCharacter();
	if (!Character)
	{
		return 0.f;
	}

	const FRotator AimYaw(0.f, Character->GetControlRotation().Yaw, 0.f);
	const FVector AimRight = FRotationMatrix(AimYaw).GetUnitAxis(EAxis::Y);

	FVector Input = Character->GetLastMovementInputVector();
	Input.Z = 0.f;
	if (Input.SizeSquared() <= KINDA_SMALL_NUMBER)
	{
		return 0.f;
	}
	const float Side = FVector::DotProduct(Input.GetSafeNormal(), AimRight);
	return Side > 0.3f ? 1.f : (Side < -0.3f ? -1.f : 0.f);
}

FVector USkill_Dash::GetDashDirection() const
{
	const ACharacter* Character = GetOwningCharacter();
	if (!Character)
	{
		return FVector::ForwardVector;
	}

	// Flat camera/crosshair forward and right (yaw only).
	const FRotator AimYaw(0.f, Character->GetControlRotation().Yaw, 0.f);
	const FVector AimForward = AimYaw.Vector();
	const FVector AimRight = FRotationMatrix(AimYaw).GetUnitAxis(EAxis::Y);

	// Holding left/right (A/D) relative to the camera: -1 = left, +1 = right, 0 = neither.
	const float SideSign = GetSideInputSign();
	const float SideRadians = FMath::DegreesToRadians(SideInputAngle);

	switch (Direction)
	{
	case EDashDirection::AwayFromAim:
		// Straight back, tilted toward A/D by Side Input Angle.
		return (-AimForward * FMath::Cos(SideRadians * FMath::Abs(SideSign))
			+ AimRight * SideSign * FMath::Sin(SideRadians)).GetSafeNormal();
	case EDashDirection::TowardAim:
		return (AimForward * FMath::Cos(SideRadians * FMath::Abs(SideSign))
			+ AimRight * SideSign * FMath::Sin(SideRadians)).GetSafeNormal();
	case EDashDirection::MovementInput:
	default:
	{
		FVector Input = Character->GetLastMovementInputVector();
		Input.Z = 0.f;
		if (Input.SizeSquared() > KINDA_SMALL_NUMBER)
		{
			return Input.GetSafeNormal();
		}
		return Character->GetActorForwardVector().GetSafeNormal2D();
	}
	}
}

float USkill_Dash::ScoreAssistTarget(const FSkillDefinition& Rules, const FVector& DashDirection, const FVector& ToTarget, float EdgeDistance)
{
	if (Rules.DashAssistRange <= 0.f || EdgeDistance > Rules.DashAssistRange || EdgeDistance < Rules.DashAssistMinDistance)
	{
		return -1.f;
	}
	const FVector ToTargetFlat = ToTarget.GetSafeNormal2D();
	const FVector DashFlat = DashDirection.GetSafeNormal2D();
	if (ToTargetFlat.IsNearlyZero() || DashFlat.IsNearlyZero())
	{
		return -1.f;
	}
	const float Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(DashFlat, ToTargetFlat), -1.0, 1.0)));
	if (Angle > Rules.DashAssistAngle)
	{
		return -1.f;
	}
	// The angle counts as much as the distance.
	return EdgeDistance / Rules.DashAssistRange + Angle / FMath::Max(Rules.DashAssistAngle, 1.f);
}

float USkill_Dash::GetAssistedDistance(const FSkillDefinition& Rules, float FullDistance, float EdgeDistance)
{
	return FMath::Clamp(EdgeDistance - Rules.DashAssistStopGap, 0.f, FMath::Max(FullDistance, 0.f));
}

AActor* USkill_Dash::FindAssistTarget(const FVector& DashDirection, float& OutEdgeDistance) const
{
	OutEdgeDistance = 0.f;
	const ACharacter* Character = GetOwningCharacter();
	const UWorld* World = GetWorld();
	if (!Character || !World || Definition.DashAssistRange <= 0.f)
	{
		return nullptr;
	}

	const FVector Origin = Character->GetActorLocation();
	float MyRadius = 0.f;
	float MyHalfHeight = 0.f;
	Character->GetSimpleCollisionCylinder(MyRadius, MyHalfHeight);

	// The sphere finds an enemy as soon as it touches its collision, so big enemies count from their edge too.
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillDashAssist), false, Character);
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Definition.DashAssistRange + MyRadius), Params);

	AActor* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!Candidate || Candidate == Best || !IsValidEnemy(Candidate))
		{
			continue;
		}

		float Radius = 0.f;
		float HalfHeight = 0.f;
		Candidate->GetSimpleCollisionCylinder(Radius, HalfHeight);
		const FVector ToTarget = Candidate->GetActorLocation() - Origin;

		const float FeetDifference = (ToTarget.Z - HalfHeight) + MyHalfHeight;
		if (FMath::Abs(FeetDifference) > DashAssistMaxHeightDifference)
		{
			continue;
		}

		const float EdgeDistance = FMath::Max(0.f, ToTarget.Size2D() - Radius - MyRadius);
		const float Score = ScoreAssistTarget(Definition, DashDirection, ToTarget, EdgeDistance);
		if (Score < 0.f || Score >= BestScore || !HasLineOfSight(Origin, Candidate))
		{
			continue;
		}
		Best = Candidate;
		BestScore = Score;
		OutEdgeDistance = EdgeDistance;
	}
	return Best;
}

UAnimMontage* USkill_Dash::PickRootMotionMontage(float SideSign)
{
	// Straight: the Blueprint's montage, else the row's Montage.
	UAnimMontage* Straight = RootMotionMontage ? RootMotionMontage.Get() : Definition.Montage.LoadSynchronous();

	if (SideSign < 0.f && RootMotionMontageLeft)
	{
		return RootMotionMontageLeft;
	}
	if (SideSign > 0.f && RootMotionMontageRight)
	{
		return RootMotionMontageRight;
	}
	return Straight;
}

bool USkill_Dash::StartRootMotionDash(ACharacter* Character, float SideSign)
{
	UAnimMontage* Montage = PickRootMotionMontage(SideSign);
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	UAnimInstance* AnimInstance = Mesh ? Mesh->GetAnimInstance() : nullptr;
	if (!Montage || !AnimInstance)
	{
		return false;
	}

	// Shorter / longer than the animation, but always the same length.
	Character->SetAnimRootMotionTranslationScale(RootMotionScale);
	bAppliedRootMotionScale = true;

	const float PlayRate = FMath::Max(0.1f, RootMotionPlayRate);
	const float Length = Character->PlayAnimMontage(Montage, PlayRate);
	if (Length <= 0.f)
	{
		Character->SetAnimRootMotionTranslationScale(1.f);
		bAppliedRootMotionScale = false;
		return false;
	}
	ActiveDashMontage = Montage;

	// The dash ends when the montage starts blending out (finished or interrupted),
	// so the player can act again during the blend back to normal.
	FOnMontageBlendingOutStarted BlendingOut;
	BlendingOut.BindUObject(this, &USkill_Dash::OnDashMontageBlendingOut);
	AnimInstance->Montage_SetBlendingOutDelegate(BlendingOut, Montage);

	// Safety net in case the montage never reports back (e.g. the anim instance was replaced).
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(DashTimer, this, &USkill_Dash::FinishDash, Length + 0.5f, false);
	}
	return true;
}

void USkill_Dash::OnDashMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage && Montage == ActiveDashMontage)
	{
		FinishDash();
	}
}

namespace DashRows
{
	const FName Warrior(TEXT("Dash_Warrior"));
	const FName VoidWalker(TEXT("Dash_Darkknight"));
	const FName Paladin(TEXT("Dash_Paladin"));
	const FName Nataraja(TEXT("Dash_Crossbowman"));
	const FName Zephyr(TEXT("Dash_Deadeye"));
}

void USkill_Dash::ConfigureDash()
{
	const FName Row = GetSkillRow();
	const bool bWeaponHit = Row == DashRows::Warrior || Row == DashRows::VoidWalker;
	if (!bWeaponHit && Row != DashRows::Paladin && Row != DashRows::Nataraja && Row != DashRows::Zephyr)
	{
		return;
	}

	// These rows reuse the Rogue montage and timing. Only A/D change the heading.
	Direction = EDashDirection::TowardAim;
	SideInputAngle = 90.f;
	bPassThroughEnemies = Row != DashRows::Paladin;
	bDealsDamage = bWeaponHit;
	if (Definition.Radius > 0.f)
	{
		HitRadius = Definition.Radius;
	}
	Knockback = Row == DashRows::Warrior ? 600.f : 0.f;
}

void USkill_Dash::ApplySpeedBonus()
{
	ACharacter* Character = GetOwningCharacter();
	UStatsManagerComponent* Stats = Character ? Character->FindComponentByClass<UStatsManagerComponent>() : nullptr;
	if (!Stats || !GetWorld() || Definition.EffectDuration <= 0.f)
	{
		return;
	}

	const bool bEclipse = GetSkillRow() == DashRows::Nataraja;
	const float Bonus = bEclipse
		? FMath::Min(Definition.SecondaryMagnitude, Definition.Magnitude * ++EclipseStacks)
		: Definition.Magnitude;
	const ECharacterStatType Stat = bEclipse ? ECharacterStatType::AttackSpeed : ECharacterStatType::MovementSpeed;
	Stats->SetSourceModifier(GetSkillRow(), Stat, EModifierMode::Percent, Bonus);
	GetWorld()->GetTimerManager().SetTimer(SpeedBonusTimer, this, &USkill_Dash::ClearSpeedBonus, Definition.EffectDuration, false);
}

void USkill_Dash::ClearSpeedBonus()
{
	EclipseStacks = 0;
	if (ACharacter* Character = GetOwningCharacter())
	{
		if (UStatsManagerComponent* Stats = Character->FindComponentByClass<UStatsManagerComponent>())
		{
			Stats->RemoveSourceModifiers(GetSkillRow());
		}
	}
}

void USkill_Dash::NativeOnRemoved()
{
	if (GetSkillRow() == DashRows::Nataraja || GetSkillRow() == DashRows::Zephyr)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(SpeedBonusTimer);
		}
		ClearSpeedBonus();
	}
	Super::NativeOnRemoved();
}

void USkill_Dash::ActivateSkill_Implementation()
{
	ACharacter* Character = GetOwningCharacter();
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	UWorld* World = GetWorld();
	if (!Movement || !World || !OwningComponent)
	{
		EndSkill();
		return;
	}

	const float SideSign = GetSideInputSign();
	ConfigureDash();
	CurrentDashDirection = GetDashDirection();
	if (GetSkillRow() == DashRows::Paladin)
	{
		if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(Character))
		{
			Health->AddBarrier(Health->GetMaxHealth() * Definition.Magnitude);
		}
	}
	else if (GetSkillRow() == DashRows::Zephyr)
	{
		ApplySpeedBonus();
	}

	// Auto-target: bend the dash toward an enemy close to its direction. Not for animation-driven dashes,
	// their direction and length belong to the animation.
	const FVector SteeredDirection = CurrentDashDirection;
	float AssistEdgeDistance = 0.f;
	const AActor* AssistTarget = bUseRootMotion ? nullptr : FindAssistTarget(SteeredDirection, AssistEdgeDistance);
	if (AssistTarget)
	{
		CurrentDashDirection = (AssistTarget->GetActorLocation() - Character->GetActorLocation()).GetSafeNormal2D();
	}

	// Facing: a step back keeps looking at the crosshair, other dashes face where they go.
	// (Root motion dashes need this: the animation moves the character relative to where it faces.)
	if (bRotateToDashDirection)
	{
		// A step back keeps facing the crosshair exactly (even when angled by A/D).
		const float FaceYaw = (Direction == EDashDirection::AwayFromAim)
			? Character->GetControlRotation().Yaw
			: CurrentDashDirection.Rotation().Yaw;
		Character->SetActorRotation(FRotator(0.f, FaceYaw, 0.f));
	}

	// State tags (damage checks State.Invincible, CanPerformAction checks State.Dashing).
	// Root motion dashes with Invincible During Dash unticked get State.Invincible from the
	// Invincible Window notify state in the montage instead.
	OwningComponent->AddStateTag(TAG_State_Dashing);
	if (bInvincibleDuringDash)
	{
		OwningComponent->AddStateTag(TAG_State_Invincible);
	}

	// Let the capsule slide through enemies (restored when the dash ends).
	if (bPassThroughEnemies)
	{
		if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			SavedPawnResponse = Capsule->GetCollisionResponseToChannel(ECC_Pawn);
			Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
			bChangedCollision = true;
		}
	}

	// Animation-driven: the montage's root motion moves the character and decides when the dash ends.
	const bool bRootMotionStarted = bUseRootMotion && StartRootMotionDash(Character, SideSign);

	if (!bRootMotionStarted)
	{
		if (bUseRootMotion)
		{
			UE_LOG(LogTemp, Warning, TEXT("Skill_Dash %s: Use Root Motion is on but no montage could play; using the code-driven dash."),
				*GetSkillRow().ToString());
		}

		// Accessories / ability cards can change these (e.g. +20% dash distance).
		float FinalDistance = FMath::Max(0.f, OwningComponent->GetModifiedSkillValue(GetSlot(), ESkillStat::Distance, DashDistance));
		const float FinalDuration = FMath::Max(0.05f, OwningComponent->GetModifiedSkillValue(GetSlot(), ESkillStat::Duration, DashDuration));

		// Auto-target: end in front of the enemy, in the same time. Dashes through enemies keep their full length.
		bool bStopAtTarget = false;
		if (AssistTarget && !bPassThroughEnemies)
		{
			const float AssistedDistance = GetAssistedDistance(Definition, FinalDistance, AssistEdgeDistance);
			bStopAtTarget = AssistedDistance < FinalDistance;
			FinalDistance = AssistedDistance;
		}

#if ENABLE_DRAW_DEBUG
		if (AssistTarget && CVarDashDebugAssist.GetValueOnGameThread() > 0)
		{
			const FVector Start = Character->GetActorLocation();
			DrawDebugSphere(World, AssistTarget->GetActorLocation(), AssistTarget->GetSimpleCollisionRadius() + 10.f, 12, FColor::Yellow, false, 2.f);
			DrawDebugLine(World, Start, Start + SteeredDirection * FinalDistance, FColor::White, false, 2.f, 0, 3.f);
			DrawDebugLine(World, Start, Start + CurrentDashDirection * FinalDistance, FColor::Cyan, false, 2.f, 0, 3.f);
		}
#endif

		// Root Motion Source: fixed distance over fixed time.
		TSharedPtr<FRootMotionSource_ConstantForce> Force = MakeShared<FRootMotionSource_ConstantForce>();
		Force->InstanceName = TEXT("SkillDash");
		Force->AccumulateMode = ERootMotionAccumulateMode::Override;
		Force->Priority = 5;
		Force->Force = CurrentDashDirection * (FinalDistance / FinalDuration);
		Force->Duration = FinalDuration;
		// Keep some momentum after the dash, but never faster than normal run speed.
		Force->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
		Force->FinishVelocityParams.ClampVelocity = Movement->MaxWalkSpeed;
		if (bStopAtTarget)
		{
			// No leftover speed carrying the player into the enemy.
			Force->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
			Force->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
		}
		RootMotionID = Movement->ApplyRootMotionSource(Force);

		PlaySkillMontage();
		World->GetTimerManager().SetTimer(DashTimer, this, &USkill_Dash::FinishDash, FinalDuration, false);
	}

	// Eclipse Step uses the same unique enemy sweep as damaging dashes.
	if (bDealsDamage || GetSkillRow() == DashRows::Nataraja || OwningComponent->GetCurrentSubclass() == ESubclass::Daredevil)
	{
		HitActorsThisDash.Reset();
		LastSweepLocation = Character->GetActorLocation();
		SweepForHits(); // catches enemies already touching us at the start
		World->GetTimerManager().SetTimer(HitTimer, this, &USkill_Dash::SweepForHits, 1.f / 60.f, true);
	}

	OnDashStarted(CurrentDashDirection);
}

void USkill_Dash::SweepForHits()
{
	ACharacter* Character = GetOwningCharacter();
	UWorld* World = GetWorld();
	if (!Character || !World || !OwningComponent)
	{
		return;
	}

	const FVector Current = Character->GetActorLocation();
	const float Radius = FMath::Max(1.f, OwningComponent->GetModifiedSkillValue(GetSlot(), ESkillStat::Radius, HitRadius));

	TArray<FHitResult> Hits;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SkillDashSweep), false, Character);
	World->SweepMultiByObjectType(Hits, LastSweepLocation, Current, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius), Params);
	LastSweepLocation = Current;

	const float BaseDamage = OwningComponent->GetModifiedSkillValue(GetSlot(), ESkillStat::Damage, Definition.Damage);

	for (const FHitResult& Hit : Hits)
	{
		AActor* Target = Hit.GetActor();
		if (!Target || Target == Character || HitActorsThisDash.Contains(Target))
		{
			continue;
		}

		// Only enemies: skip anything the player controls and anything without health.
		if (const APawn* TargetPawn = Cast<APawn>(Target); TargetPawn && TargetPawn->IsPlayerControlled())
		{
			continue;
		}
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
		if (!Health || Health->IsDead())
		{
			continue;
		}

		HitActorsThisDash.Add(Target);
		if (auto* Passive = OwningComponent->GetPassive()) Passive->DashCrossed();
		if (GetSkillRow() == DashRows::Nataraja)
		{
			ApplySpeedBonus();
			continue;
		}

		float FinalDamage = 0.f;
		bool bCrit = false;
		if (BaseDamage > 0.f)
		{
			const EDamageResponse Response = Knockback > 0.f ? EDamageResponse::Knockback : EDamageResponse::DefaultReaction;
			ApplySkillDamage(Target, BaseDamage, Definition.AttackDamageScaling, Definition.bCanCrit, Response, FinalDamage, bCrit);
		}

		// Knockback along the dash, through the Status Effect component (elites / bosses resist or stagger).
		if (Knockback > 0.f && !Health->IsDead())
		{
			if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target))
			{
				Status->ApplyKnockback(Target->GetActorLocation() - CurrentDashDirection * 100.f, Knockback, Knockback * 0.25f);
			}
		}

		// Flourish: every enemy hit cuts the time left on this dash's cooldown (works with extra dash charges).
		if (Definition.Magnitude > 0.f)
		{
			OwningComponent->ReduceCooldown(GetSlot(), Definition.Magnitude);
		}

		OnDashHit(Target, FinalDamage, bCrit);
	}
}

bool USkill_Dash::CanExitDash() const
{
	if (!GetWorld() || !IsActive()) return false;
	if (ActiveDashMontage)
	{
		// An authored window, including its per-action flags, takes precedence over the fallback.
		if (ActiveDashMontage->Notifies.ContainsByPredicate([](const FAnimNotifyEvent& Event)
			{ return Cast<UAnimNotifyState_CancelWindow>(Event.NotifyStateClass) != nullptr; })) return false;
		const ACharacter* Hero = GetOwningCharacter();
		const UAnimInstance* Anim = Hero && Hero->GetMesh() ? Hero->GetMesh()->GetAnimInstance() : nullptr;
		return Anim && Anim->Montage_GetPosition(ActiveDashMontage) >= ActiveDashMontage->GetPlayLength() * CancelStartFraction;
	}
	const FTimerManager& Timers = GetWorld()->GetTimerManager();
	const float Duration = Timers.GetTimerRate(DashTimer);
	return Duration > 0.f && Timers.GetTimerElapsed(DashTimer) >= Duration * CancelStartFraction;
}

void USkill_Dash::FinishDash()
{
	RootMotionID = 0; // the source already ended on its own
	EndSkill();
}

void USkill_Dash::RestoreCollision()
{
	if (!bChangedCollision)
	{
		return;
	}
	if (ACharacter* Character = GetOwningCharacter())
	{
		if (UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			Capsule->SetCollisionResponseToChannel(ECC_Pawn, SavedPawnResponse);
		}
	}
	bChangedCollision = false;
}

void USkill_Dash::NativeOnSkillEnded()
{
	UWorld* World = GetWorld();
	ACharacter* Character = GetOwningCharacter();

	// Last sweep for the final stretch of the dash, then stop sweeping.
	if (World && World->GetTimerManager().IsTimerActive(HitTimer))
	{
		SweepForHits();
	}
	if (World)
	{
		World->GetTimerManager().ClearTimer(DashTimer);
		World->GetTimerManager().ClearTimer(HitTimer);
	}
	HitActorsThisDash.Reset();

	// Cut short (e.g. class changed mid-dash): stop the movement too.
	if (RootMotionID != 0)
	{
		if (Character)
		{
			Character->GetCharacterMovement()->RemoveRootMotionSourceByID(RootMotionID);
		}
		RootMotionID = 0;
	}

	// Root motion dash: put the distance scale back, and stop the montage if it is still playing
	// (only when the dash was cut short; a finished dash is already blending out).
	if (bAppliedRootMotionScale && Character)
	{
		Character->SetAnimRootMotionTranslationScale(1.f);
	}
	bAppliedRootMotionScale = false;

	if (UAnimMontage* Montage = ActiveDashMontage)
	{
		ActiveDashMontage = nullptr;
		USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
		if (UAnimInstance* AnimInstance = Mesh ? Mesh->GetAnimInstance() : nullptr)
		{
			if (AnimInstance->Montage_IsPlaying(Montage))
			{
				AnimInstance->Montage_Stop(0.15f, Montage);
			}
		}
	}

	RestoreCollision();

	if (OwningComponent)
	{
		OwningComponent->RemoveStateTag(TAG_State_Dashing);
		OwningComponent->RemoveStateTag(TAG_State_Invincible);
	}
}
