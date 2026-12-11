// HitFeedbackComponent.cpp
// Drop into: Source/PathfinderOtherEarth/Combat/HitFeedbackComponent.cpp

#include "Combat/HitFeedbackComponent.h"

#include "Combat/HealthComponent.h"
#include "Combat/HitstopSubsystem.h"
#include "Combat/CombatShakeSubsystem.h"
#include "GameFramework/Pawn.h"
#include "Components/MeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

namespace
{
	const FName FlashAmountParam(TEXT("FlashAmount"));
	const FName FlashColorParam(TEXT("FlashColor"));
}

UHitFeedbackComponent::UHitFeedbackComponent()
{
	// Ticks only while a flash is fading.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UHitFeedbackComponent::BeginPlay()
{
	Super::BeginPlay();

	Health = UHealthComponent::FindHealthComponent(GetOwner());
	if (Health)
	{
		Health->OnDamaged.AddUniqueDynamic(this, &UHitFeedbackComponent::HandleDamaged);
	}

	// Staggers shake the player's camera (poise breaks come from the Hit Reaction component).
	HitReactions = UHitReactionComponent::FindHitReactions(GetOwner());
	if (HitReactions)
	{
		HitReactions->OnPoiseBroken.AddUniqueDynamic(this, &UHitFeedbackComponent::HandlePoiseBroken);
	}

	if (HitFlashMaterial)
	{
		FlashMID = UMaterialInstanceDynamic::Create(HitFlashMaterial, this);
	}
}

void UHitFeedbackComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Health)
	{
		Health->OnDamaged.RemoveDynamic(this, &UHitFeedbackComponent::HandleDamaged);
	}
	if (HitReactions)
	{
		HitReactions->OnPoiseBroken.RemoveDynamic(this, &UHitFeedbackComponent::HandlePoiseBroken);
	}
	if (bFlashing)
	{
		EndFlash();
	}
	Super::EndPlay(EndPlayReason);
}

void UHitFeedbackComponent::HandleDamaged(const FDamageInfo& DamageInfo, float FinalDamage)
{
	if (FinalDamage <= 0.f)
	{
		return;
	}

	// On Damaged fires before death is decided, so 0 health here = this hit is the kill.
	const bool bKillingBlow = Health && Health->GetCurrentHealth() <= 0.f;

	PlayHitFlash(DamageInfo.bIsCritical);
	ApplyHitstopForHit(DamageInfo, bKillingBlow);
	PlayCameraShakeForHit(DamageInfo, bKillingBlow);
}

// ======================================================================
// Camera shake
// ======================================================================

bool UHitFeedbackComponent::IsPlayerPawn(const AActor* Actor)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	return Pawn && Pawn->IsPlayerControlled();
}

void UHitFeedbackComponent::PlayCameraShakeForHit(const FDamageInfo& DamageInfo, bool bKillingBlow)
{
	if (!bEnableCameraShake)
	{
		return;
	}

	// This character is the player and just got hit.
	if (IsPlayerPawn(GetOwner()))
	{
		UCombatShakeSubsystem::PlayCombatShake(this, ECombatShake::PlayerHit, GetOwner(), CameraShakeMultiplier);
		return;
	}

	// The player hit this character: the strongest moment wins (kill > crit > melee hit; ranged hits only shake on crit / kill).
	AActor* Attacker = DamageInfo.Instigator;
	if (!IsPlayerPawn(Attacker))
	{
		return;
	}

	if (bKillingBlow)
	{
		UCombatShakeSubsystem::PlayCombatShake(this, ECombatShake::Kill, Attacker, CameraShakeMultiplier);
	}
	else if (DamageInfo.bIsCritical)
	{
		UCombatShakeSubsystem::PlayCombatShake(this, ECombatShake::CriticalHit, Attacker, CameraShakeMultiplier);
	}
	else if (DamageInfo.bIsMelee)
	{
		UCombatShakeSubsystem::PlayCombatShake(this, ECombatShake::MeleeHit, Attacker, CameraShakeMultiplier);
	}
}

void UHitFeedbackComponent::HandlePoiseBroken(EHitDirection Direction, AActor* Attacker)
{
	if (bEnableCameraShake && IsPlayerPawn(Attacker))
	{
		UCombatShakeSubsystem::PlayCombatShake(this, ECombatShake::Stagger, Attacker, CameraShakeMultiplier);
	}
}

// ======================================================================
// Hitstop
// ======================================================================

void UHitFeedbackComponent::ApplyHitstopForHit(const FDamageInfo& DamageInfo, bool bKillingBlow)
{
	UWorld* World = GetWorld();
	if (!bEnableHitstop || !World || DamageInfo.HitstopDuration <= 0.f)
	{
		return;
	}

	// Rapid hits don't keep re-freezing this character (killing blows always get theirs).
	const double Now = World->GetTimeSeconds();
	if (!bKillingBlow && Now - LastHitstopTime < MinTimeBetweenHitstops)
	{
		return;
	}

	UHitstopSubsystem* Hitstop = World->GetSubsystem<UHitstopSubsystem>();
	if (!Hitstop)
	{
		return;
	}

	float Duration = DamageInfo.HitstopDuration;
	if (DamageInfo.bIsCritical)
	{
		Duration *= CriticalHitstopMultiplier;
	}
	if (bKillingBlow)
	{
		Duration *= KillHitstopMultiplier;
	}
	Duration = FMath::Min(Duration, MaxHitstop);

	LastHitstopTime = Now;
	Hitstop->Freeze(GetOwner(), Duration, HitstopTimeDilation);

	// Melee: the attacker feels the impact too.
	if (DamageInfo.bHitstopInstigator && DamageInfo.Instigator && DamageInfo.Instigator != GetOwner())
	{
		Hitstop->Freeze(DamageInfo.Instigator, Duration, HitstopTimeDilation);
	}
}

// ======================================================================
// Hit flash
// ======================================================================

void UHitFeedbackComponent::PlayHitFlash(bool bCritical)
{
	if (!bEnableHitFlash || !FlashMID)
	{
		return;
	}

	UMeshComponent* Mesh = GetFlashMesh();
	if (!Mesh)
	{
		return;
	}

	// Remember the mesh's own overlay only when a flash isn't already showing (otherwise it's ours).
	if (!bFlashing)
	{
		PreviousOverlay = Mesh->GetOverlayMaterial();
	}

	FlashMID->SetVectorParameterValue(FlashColorParam, bCritical ? CriticalFlashColor : FlashColor);
	FlashMID->SetScalarParameterValue(FlashAmountParam, 1.f);
	Mesh->SetOverlayMaterial(FlashMID);

	bFlashing = true;
	FlashElapsed = 0.f;
	SetComponentTickEnabled(true);
}

void UHitFeedbackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bFlashing || !FlashMID)
	{
		SetComponentTickEnabled(false);
		return;
	}

	// DeltaTime is slowed by hitstop, so the flash holds bright while the hit freezes (intended).
	FlashElapsed += DeltaTime;
	const float Alpha = 1.f - FMath::Clamp(FlashElapsed / FMath::Max(FlashDuration, 0.01f), 0.f, 1.f);
	FlashMID->SetScalarParameterValue(FlashAmountParam, Alpha);

	if (Alpha <= 0.f)
	{
		EndFlash();
	}
}

void UHitFeedbackComponent::EndFlash()
{
	bFlashing = false;
	SetComponentTickEnabled(false);

	if (UMeshComponent* Mesh = GetFlashMesh())
	{
		if (Mesh->GetOverlayMaterial() == FlashMID)
		{
			Mesh->SetOverlayMaterial(PreviousOverlay);
		}
	}
	PreviousOverlay = nullptr;
}

UMeshComponent* UHitFeedbackComponent::GetFlashMesh() const
{
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		return Character->GetMesh();
	}
	return GetOwner() ? GetOwner()->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
}
