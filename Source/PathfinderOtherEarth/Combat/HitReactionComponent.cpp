// HitReactionComponent.cpp
// Drop into: Source/PathfinderOtherEarth/Combat/HitReactionComponent.cpp

#include "Combat/HitReactionComponent.h"

#include "Combat/HealthComponent.h"
#include "Stats/StatsManagerComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "GameFramework/Character.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogHitReaction, Log, All);

namespace
{
	/** Status Effect source used for poise-break staggers (refreshes itself, never stacks). */
	const FName PoiseStaggerSource(TEXT("PoiseBreak"));
}

UHitReactionComponent::UHitReactionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UHitReactionComponent* UHitReactionComponent::FindHitReactions(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UHitReactionComponent>() : nullptr;
}

EHitDirection UHitReactionComponent::GetHitDirection(const AActor* Victim, const AActor* Attacker)
{
	if (!Victim || !Attacker)
	{
		return EHitDirection::Front;
	}

	const FVector ToAttacker = (Attacker->GetActorLocation() - Victim->GetActorLocation()).GetSafeNormal2D();
	if (ToAttacker.IsNearlyZero())
	{
		return EHitDirection::Front;
	}

	// Whichever axis the attacker is most on decides the side.
	const float ForwardDot = FVector::DotProduct(Victim->GetActorForwardVector().GetSafeNormal2D(), ToAttacker);
	const float RightDot = FVector::DotProduct(Victim->GetActorRightVector().GetSafeNormal2D(), ToAttacker);
	if (FMath::Abs(ForwardDot) >= FMath::Abs(RightDot))
	{
		return ForwardDot >= 0.f ? EHitDirection::Front : EHitDirection::Back;
	}
	return RightDot >= 0.f ? EHitDirection::Right : EHitDirection::Left;
}

// ======================================================================
// Setup
// ======================================================================

void UHitReactionComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentPoise = MaxPoise;
	LoadEnemyReactionRow();

	Health = UHealthComponent::FindHealthComponent(GetOwner());
	if (Health)
	{
		Health->OnDamaged.AddUniqueDynamic(this, &UHitReactionComponent::HandleDamaged);
	}
	else
	{
		UE_LOG(LogHitReaction, Warning, TEXT("%s: no Health Component on the owner, so hits can't be reacted to."), *GetNameSafe(GetOwner()));
	}
}

void UHitReactionComponent::LoadEnemyReactionRow()
{
	if (!Cast<AEnemyCharacterBase>(GetOwner()) || !EnemyReactionTable) return;
	const auto* Stats = GetOwner()->FindComponentByClass<UStatsManagerComponent>();
	if (!Stats || Stats->ClassStatsRow.RowName.IsNone()) return;
	const auto* Row = EnemyReactionTable->FindRow<FEnemyReactionRow>(Stats->ClassStatsRow.RowName, TEXT("Enemy reactions"), false);
	if (!Row) return;
	if (Row->Front) FlinchFront = Row->Front;
	if (Row->Back) FlinchBack = Row->Back;
	if (Row->Left) FlinchLeft = Row->Left;
	if (Row->Right) FlinchRight = Row->Right;
	if (Row->Stagger)
		if (auto* Status = UStatusEffectComponent::FindStatusEffects(GetOwner()))
			Status->SetStaggerMontage(Row->Stagger);
}

void UHitReactionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Health)
	{
		Health->OnDamaged.RemoveDynamic(this, &UHitReactionComponent::HandleDamaged);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PoiseRegenTimer);
	}
	Super::EndPlay(EndPlayReason);
}

// ======================================================================
// Reacting to a hit
// ======================================================================

void UHitReactionComponent::HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage)
{
	// On Damaged fires before death is decided, so a lethal hit shows 0 health here: the death handles the body.
	if (FinalDamage <= 0.f || !Health || Health->IsDead() || Health->GetCurrentHealth() <= 0.f)
	{
		return;
	}

	// Player interruptions are designated by the incoming attack, independent of enemy poise.
	if (const APawn* Pawn = Cast<APawn>(GetOwner()); Pawn && Pawn->IsPlayerControlled()) return;
	AActor* Attacker = DamageInfo.Instigator;
	const EHitDirection Direction = GetHitDirection(GetOwner(), Attacker);

	// "Stagger" hits break poise outright.
	if (DamageInfo.DamageResponse == EDamageResponse::Stagger)
	{
		BreakPoiseInternal(Direction, Attacker);
		return;
	}

	const float PoiseDamage = DamageInfo.PoiseDamage > 0.f ? DamageInfo.PoiseDamage : DefaultPoiseDamage;
	if (ApplyPoiseDamageInternal(PoiseDamage, Direction, Attacker))
	{
		return; // staggered: no flinch on top
	}

	TryFlinch(Direction, Attacker);
}

bool UHitReactionComponent::ApplyPoiseDamage(float Amount, AActor* Attacker)
{
	if (Health && Health->IsDead())
	{
		return false;
	}
	return ApplyPoiseDamageInternal(Amount, GetHitDirection(GetOwner(), Attacker), Attacker);
}

bool UHitReactionComponent::ApplyPoiseDamageInternal(float Amount, EHitDirection Direction, AActor* Attacker)
{
	if (MaxPoise <= 0.f || Amount <= 0.f)
	{
		return false;
	}

	// Already stunned / staggered: no build-up, so the enemy can't be chain-staggered forever.
	if (IsOwnerIncapacitated())
	{
		return false;
	}

	// Hyper armor while mid-attack.
	const float Scaled = Amount * (IsOwnerAttacking() ? AttackingPoiseMultiplier : 1.f);
	if (Scaled <= 0.f)
	{
		return false;
	}

	CurrentPoise = FMath::Max(0.f, CurrentPoise - Scaled);
	RestartRegenTimer();
	OnPoiseChanged.Broadcast(CurrentPoise, MaxPoise);

	if (CurrentPoise <= 0.f)
	{
		BreakPoiseInternal(Direction, Attacker);
		return true;
	}
	return false;
}

void UHitReactionComponent::BreakPoise(AActor* Attacker)
{
	if (Health && Health->IsDead())
	{
		return;
	}
	BreakPoiseInternal(GetHitDirection(GetOwner(), Attacker), Attacker);
}

void UHitReactionComponent::BreakPoiseInternal(EHitDirection Direction, AActor* Attacker)
{
	// Refill first, so the next stagger needs a full bar again.
	CurrentPoise = MaxPoise;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PoiseRegenTimer);
	}
	OnPoiseChanged.Broadcast(CurrentPoise, MaxPoise);

	// The Status Effect component owns staggers: cancels the attack, pauses the AI, plays its Stagger Montage,
	// and respects Immune To Stagger.
	bool bStaggered = false;
	if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(GetOwner()))
	{
		bStaggered = Status->ApplyStagger(PoiseStaggerSource, StaggerDuration);
	}
	else if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		// No Status Effect component: at least cancel the current attack.
		Character->StopAnimMontage();
		bStaggered = true;
	}

	if (bStaggered)
	{
		NextFlinchTime = Now() + StaggerDuration;
		OnPoiseBroken.Broadcast(Direction, Attacker);
	}
}

void UHitReactionComponent::TryFlinch(EHitDirection Direction, AActor* Attacker)
{
	if (!bEnableFlinch || Now() < NextFlinchTime || IsOwnerIncapacitated())
	{
		return;
	}
	if (IsOwnerAttacking() && !bFlinchWhileAttacking)
	{
		return;
	}

	NextFlinchTime = Now() + FlinchCooldown;

	auto* Character = Cast<ACharacter>(GetOwner());
	auto* Montage = GetFlinchMontage(Direction);
	if (auto* Enemy = Cast<AEnemyCharacterBase>(Character))
	{
		auto* Anim = Enemy->GetMesh() ? Enemy->GetMesh()->GetAnimInstance() : nullptr;
		// Only the additive upper-body overlay may overlap an attack.
		const bool bSafe = Montage && Montage->IsValidSlot(TEXT("UpperBody"))
			&& Montage->IsValidAdditive() && !Montage->HasRootMotion();
		float Played = 0.f;
		if (Anim && Montage && (bSafe || !Enemy->IsAttacking()))
		{
			Played = Anim->Montage_Play(Montage, 1.f, EMontagePlayReturnType::MontageLength, 0.f, false);
		}
		UE_LOG(LogHitReaction, Verbose, TEXT("%s flinch=%s attacking=%d additiveOverlay=%d accepted=%d"),
			*Enemy->GetName(), *GetNameSafe(Montage), Enemy->IsAttacking(), bSafe, Played > 0.f);
		if (Played > 0.f && UE_LOG_ACTIVE(LogHitReaction, Verbose))
		{
			FTimerHandle Probe;
			GetWorld()->GetTimerManager().SetTimer(Probe, FTimerDelegate::CreateWeakLambda(this,
				[this, WeakAnim = TWeakObjectPtr<UAnimInstance>(Anim), WeakClip = TWeakObjectPtr<UAnimMontage>(Montage)]()
				{
					if (auto* Instance = WeakAnim.Get(); Instance && WeakClip.IsValid())
					{
						UE_LOG(LogHitReaction, Verbose, TEXT("%s %s position=%.3f UpperBody weight=%.3f attacking=%d"),
							*GetNameSafe(GetOwner()), *GetNameSafe(WeakClip.Get()), Instance->Montage_GetPosition(WeakClip.Get()),
							Instance->GetSlotMontageGlobalWeight(TEXT("UpperBody")), IsOwnerAttacking());
					}
				}), 0.10f, false);
		}
	}
	else if (Character && Montage)
	{
		Character->PlayAnimMontage(Montage);
	}
	OnFlinched.Broadcast(Direction, Attacker);
}

// ======================================================================
// Poise refill
// ======================================================================

void UHitReactionComponent::ResetPoise()
{
	RefillPoise();
}

void UHitReactionComponent::RefillPoise()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PoiseRegenTimer);
	}
	if (CurrentPoise != MaxPoise)
	{
		CurrentPoise = MaxPoise;
		OnPoiseChanged.Broadcast(CurrentPoise, MaxPoise);
	}
}

void UHitReactionComponent::RestartRegenTimer()
{
	UWorld* World = GetWorld();
	if (!World || PoiseRegenDelay <= 0.f)
	{
		return;
	}
	World->GetTimerManager().SetTimer(PoiseRegenTimer, this, &UHitReactionComponent::RefillPoise, PoiseRegenDelay, false);
}

float UHitReactionComponent::GetPoisePercent() const
{
	return MaxPoise > 0.f ? FMath::Clamp(CurrentPoise / MaxPoise, 0.f, 1.f) : 1.f;
}

// ======================================================================
// Helpers
// ======================================================================

UAnimMontage* UHitReactionComponent::GetFlinchMontage(EHitDirection Direction) const
{
	UAnimMontage* Picked = nullptr;
	switch (Direction)
	{
	case EHitDirection::Back:  Picked = FlinchBack;  break;
	case EHitDirection::Left:  Picked = FlinchLeft;  break;
	case EHitDirection::Right: Picked = FlinchRight; break;
	default: break;
	}
	return Picked ? Picked : FlinchFront.Get();
}

bool UHitReactionComponent::IsOwnerAttacking() const
{
	const AEnemyCharacterBase* Enemy = Cast<AEnemyCharacterBase>(GetOwner());
	return Enemy && Enemy->IsAttacking();
}

bool UHitReactionComponent::IsOwnerIncapacitated() const
{
	const UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(GetOwner());
	return Status && Status->IsIncapacitated();
}

double UHitReactionComponent::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}
