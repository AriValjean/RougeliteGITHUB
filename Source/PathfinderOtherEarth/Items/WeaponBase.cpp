// WeaponBase.cpp
// Drop into: Source/PathfinderOtherEarth/Items/WeaponBase.cpp

#include "WeaponBase.h"
#include "Combat/CombatFX.h"
#include "AnimNotifyState_GroundSlam.h"
#include "Animation/AnimNotifyLibrary.h"
#include "AnimNotifyState_HitWindow.h"
#include "AnimNotify_WeaponBurst.h"
#include "AnimNotify_WeaponProjectile.h"

#include "Stats/StatsManagerComponent.h"
#include "Skills/SkillComponent.h"
#include "Skills/ClassPassive.h"
#include "Skills/Skill_Secondary.h"
#include "Skills/Skill_FanStance.h"
#include "Combat/DamageDebug.h"
#include "Core/OutlineSubsystem.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Items/WeaponProjectile.h"
#include "Items/HoverWeaponsComponent.h"
#include "Items/AnimNotify_ReleaseShot.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Balance/WeaponBalance.h"
#include "Combat/AimStanceComponent.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "Sound/SoundBase.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/OverlapResult.h"
#include "DrawDebugHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogWeaponBase, Log, All);

namespace
{
	/** Armor Break source name for on-hit empowerment (refreshes, never stacks). */
	const FName OnHitArmorBreakSource(TEXT("WeaponOnHit"));

	/** Chest height above the middle of the capsule. */
	constexpr float ShotOriginHeight = 40.f;

	/** The crosshair only counts as blocked when the shot stops at least this far short of the aim point. */
	constexpr float BlockedShotTolerance = 75.f;

	/** A target a shot can hurt: alive, not the shooter, not the player (same as AWeaponProjectile::IsValidTarget). */
	bool IsShotTarget(const AActor* Actor, const AActor* Shooter)
	{
		if (!Actor || Actor == Shooter)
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
}

AWeaponBase::AWeaponBase()
{
	// Tick settings are left to the Blueprint child (BP_WeaponBase) so current behaviour is unchanged.
}

AWeaponBase* AWeaponBase::FindWeaponOn(const AActor* Character)
{
	if (!Character)
	{
		return nullptr;
	}
	TArray<AActor*> Attached;
	Character->GetAttachedActors(Attached, true, true);
	for (AActor* Actor : Attached)
	{
		if (AWeaponBase* Weapon = Cast<AWeaponBase>(Actor))
		{
			return Weapon;
		}
	}
	for (AActor* Child : Character->Children)
	{
		if (AWeaponBase* Weapon = Cast<AWeaponBase>(Child))
		{
			return Weapon;
		}
	}
	return nullptr;
}

void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();
	LinkClassAnimLayers();
	UOutlineSubsystem::MarkActor(this, EOutlineKind::Hero); // row meshes are shown on these same components

	// Strike target marker (player weapons only; the check itself skips non-Strike slots).
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (OwnerPawn && OwnerPawn->IsPlayerControlled())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(StrikeTargetTimer, this, &AWeaponBase::UpdateStrikeTarget, StrikeTargetUpdateInterval, true);
		}
	}
}

void AWeaponBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAnimInstance* Anim = BoundAnimInstance.Get())
	{
		Anim->OnMontageBlendingOut.RemoveDynamic(this, &AWeaponBase::HandleMontageBlendingOut);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FireBufferTimer);
		World->GetTimerManager().ClearTimer(ShotFacingTimer);
		World->GetTimerManager().ClearTimer(AutoHolsterTimer);
		World->GetTimerManager().ClearTimer(StrikeTargetTimer);
	}
	if (IsValid(StrikeMarker))
	{
		StrikeMarker->Destroy();
	}
	StrikeMarker = nullptr;
	ReleasePlantedSwing();
	if (UWorld* LungeWorld = GetWorld())
	{
		LungeWorld->GetTimerManager().ClearTimer(LungeOrientTimer);
		LungeWorld->GetTimerManager().ClearTimer(LungeTickTimer);
		LungeWorld->GetTimerManager().ClearTimer(WeaponSizeTimer);
		LungeWorld->GetTimerManager().ClearTimer(HolsterGlideTimer);
	}
	RestoreOrientAfterLunge();
	EndWeaponTrail();
	RecallThrownWeapons();
	StopAuras();

	// Take this class's idle / run layers back out (unless the next weapon already brought the same ones).
	if (LinkedAnimLayerClass && !IsLayerClassUsedByOtherWeapon())
	{
		if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
		{
			if (USkeletalMeshComponent* Mesh = Character->GetMesh())
			{
				Mesh->UnlinkAnimClassLayers(LinkedAnimLayerClass);
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}

// ----------------------------------------------------------------------
// Class animation layers + auto-holster
// ----------------------------------------------------------------------

void AWeaponBase::LinkClassAnimLayers()
{
	if (!LinkedAnimLayerClass)
	{
		return;
	}
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	if (!Mesh)
	{
		UE_LOG(LogWeaponBase, Warning, TEXT("%s: no owning character mesh, can't link %s."), *GetName(), *GetNameSafe(LinkedAnimLayerClass));
		return;
	}
	Mesh->LinkAnimClassLayers(LinkedAnimLayerClass);
}

bool AWeaponBase::IsLayerClassUsedByOtherWeapon() const
{
	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return false;
	}
	TArray<AActor*> Candidates;
	OwnerActor->GetAttachedActors(Candidates, true, true);
	for (AActor* Child : OwnerActor->Children)
	{
		Candidates.AddUnique(Child);
	}
	for (const AActor* Actor : Candidates)
	{
		const AWeaponBase* Other = Cast<AWeaponBase>(Actor);
		if (Other && Other != this && !Other->IsActorBeingDestroyed() && Other->LinkedAnimLayerClass == LinkedAnimLayerClass)
		{
			return true;
		}
	}
	return false;
}

void AWeaponBase::RestartAutoHolsterTimer()
{
	CancelAutoHolster();
	UWorld* World = GetWorld();
	if (World && AutoHolsterDelay > 0.f)
	{
		World->GetTimerManager().SetTimer(AutoHolsterTimer, this, &AWeaponBase::TryAutoHolster, AutoHolsterDelay, false);
	}
}

void AWeaponBase::CancelAutoHolster()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoHolsterTimer);
	}
	bQuickHolster = false;
	if (bHolsterPending)
	{
		bHolsterPending = false;
		// Stop the put-away if it is still playing (an attack usually replaces it anyway).
		UAnimInstance* Anim = GetOwnerAnimInstance();
		if (Anim && PlayingHolsterMontage && Anim->Montage_IsPlaying(PlayingHolsterMontage))
		{
			Anim->Montage_Stop(0.1f, PlayingHolsterMontage);
		}
		UnfoldWeapon();
	}
}

void AWeaponBase::PutAwayWeapon()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoHolsterTimer); // no second put-away later
	}
	bQuickHolster = true;
	TryAutoHolster();
}

bool AWeaponBase::IsNonRangedMontagePlaying(const UAnimInstance* Anim) const
{
	if (!Anim)
	{
		return false;
	}
	for (const FAnimMontageInstance* Instance : Anim->MontageInstances)
	{
		// IsActive = playing and not already blending out.
		if (Instance && Instance->IsActive() && !RangedMontages.Contains(Instance->Montage))
		{
			return true;
		}
	}
	return false;
}

void AWeaponBase::StopRangedMontages(UAnimInstance* Anim) const
{
	if (!Anim)
	{
		return;
	}
	for (const TObjectPtr<UAnimMontage>& Montage : RangedMontages)
	{
		if (Montage && Anim->Montage_IsActive(Montage))
		{
			Anim->Montage_Stop(0.15f, Montage);
		}
	}
}

UAnimMontage* AWeaponBase::GetActiveHolsterMontage() const
{
	if (UAnimMontage* SlotMontage = bMeleeInHand ? MeleeHolsterMontage.Get() : RangedHolsterMontage.Get())
	{
		return SlotMontage;
	}
	// The melee weapon that swaps with a ranged one must not play the ranged weapon's put-away.
	if (bOneWeaponInHand && bMeleeInHand)
	{
		return nullptr;
	}
	return HolsterMontage;
}

void AWeaponBase::TryAutoHolster()
{
	if (!bIsDrawn || bHolsterPending)
	{
		bQuickHolster = false;
		return;
	}
	UWorld* World = GetWorld();
	UAnimInstance* Anim = GetOwnerAnimInstance();

	// Never cut into another montage (attack, dodge, skill): try again shortly.
	// Quick put-away (sprint, jump): this weapon's own ranged shot may be cut, and the retry is almost immediate.
	const bool bMontageBlocks = bQuickHolster ? IsNonRangedMontagePlaying(Anim) : (Anim && Anim->IsAnyMontagePlaying());
	if (bMeleeBusy || bMontageBlocks)
	{
		if (World)
		{
			World->GetTimerManager().SetTimer(AutoHolsterTimer, this, &AWeaponBase::TryAutoHolster,
				bQuickHolster ? 0.05f : 0.5f, false);
		}
		return;
	}

	const float HolsterPlayRate = bQuickHolster ? FMath::Max(0.1f, QuickHolsterPlayRate) : 1.f;
	if (bQuickHolster)
	{
		StopRangedMontages(Anim); // also when there is no Holster Montage: don't keep aiming with empty hands
	}
	bQuickHolster = false;

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UAnimMontage* Montage = GetActiveHolsterMontage(); // the bow's or the dagger's: whichever is in the hand
	if (!Montage || !Character || !Anim || Character->PlayAnimMontage(Montage, HolsterPlayRate) <= 0.f)
	{
		Holster(); // no put-away animation: holster instantly
		return;
	}

	bHolsterPending = true;
	PlayingHolsterMontage = Montage;
	FOnMontageBlendingOutStarted BlendingOut;
	BlendingOut.BindUObject(this, &AWeaponBase::OnHolsterMontageBlendingOut);
	Anim->Montage_SetBlendingOutDelegate(BlendingOut, Montage);
}

void AWeaponBase::NotifyHolsterPoint(float GlideTime, float GlideArc)
{
	if (!bHolsterPending)
	{
		return;
	}
	bHolsterPending = false;

	UWorld* World = GetWorld();
	if (!World || GlideTime <= 0.f)
	{
		Holster();
		return;
	}

	// Glide: remember where every mesh is, holster as always, then let each one travel from the old spot to the new one.
	TArray<TPair<USceneComponent*, FTransform>> Before;
	for (USceneComponent* Mesh : { RangedMesh.Get(), MeleeMesh.Get(), RangedOffHandMesh.Get(), MeleeOffHandMesh.Get() })
	{
		if (Mesh && !Before.ContainsByPredicate([Mesh](const TPair<USceneComponent*, FTransform>& Entry) { return Entry.Key == Mesh; }))
		{
			Before.Emplace(Mesh, Mesh->GetComponentTransform());
		}
	}
	Holster();

	const FVector Behind = GetOwner() ? -GetOwner()->GetActorForwardVector() : FVector::ZeroVector;
	for (const TPair<USceneComponent*, FTransform>& Entry : Before)
	{
		const USceneComponent* Parent = Entry.Key->GetAttachParent();
		if (!Parent)
		{
			continue;
		}
		const FTransform Socket = Parent->GetSocketTransform(Entry.Key->GetAttachSocketName());
		FHolsterGlide Glide;
		Glide.Mesh = Entry.Key;
		Glide.StartLocation = Socket.InverseTransformPosition(Entry.Value.GetLocation());
		Glide.StartRotation = Socket.InverseTransformRotation(Entry.Value.GetRotation());
		Glide.Arc = Socket.InverseTransformVectorNoScale(Behind) * GlideArc;
		if (Glide.StartLocation.SizeSquared() > 1.f) // not the ones that were in their holster already
		{
			HolsterGlides.Add(Glide);
		}
	}
	if (HolsterGlides.IsEmpty())
	{
		return;
	}

	// The quick put-away (sprint) plays faster, so the glide does too.
	const UAnimInstance* Anim = GetOwnerAnimInstance();
	const float PlayRate = Anim && PlayingHolsterMontage ? Anim->Montage_GetPlayRate(PlayingHolsterMontage) : 1.f;
	HolsterGlideDuration = GlideTime / FMath::Max(0.1f, PlayRate);
	HolsterGlideStartTime = World->GetTimeSeconds();
	World->GetTimerManager().SetTimer(HolsterGlideTimer, this, &AWeaponBase::TickHolsterGlide, 0.008f, true);
	TickHolsterGlide(); // back to the hand's spot this very frame
}

void AWeaponBase::TickHolsterGlide()
{
	const UWorld* World = GetWorld();
	const float Time = World && HolsterGlideDuration > 0.f
		? static_cast<float>(World->GetTimeSeconds() - HolsterGlideStartTime) / HolsterGlideDuration : 1.f;
	if (Time >= 1.f)
	{
		StopHolsterGlide();
		return;
	}
	const float Alpha = FMath::SmoothStep(0.f, 1.f, Time);
	for (const FHolsterGlide& Glide : HolsterGlides)
	{
		if (USceneComponent* Mesh = Glide.Mesh.Get())
		{
			Mesh->SetRelativeLocationAndRotation(
				Glide.StartLocation * (1.f - Alpha) + Glide.Arc * FMath::Sin(UE_PI * Alpha),
				FQuat::Slerp(Glide.StartRotation, FQuat::Identity, Alpha));
		}
	}
}

void AWeaponBase::StopHolsterGlide()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HolsterGlideTimer);
	}
	for (const FHolsterGlide& Glide : HolsterGlides)
	{
		if (USceneComponent* Mesh = Glide.Mesh.Get())
		{
			Mesh->SetRelativeLocationAndRotation(FVector::ZeroVector, FQuat::Identity);
		}
	}
	HolsterGlides.Reset();
}

void AWeaponBase::NotifyFoldPoint()
{
	if (bHolsterPending && !bFoldedInHand && (RangedHolsteredRowMesh || MeleeHolsteredRowMesh))
	{
		bFoldedInHand = true;
		ApplyRowMeshes();
	}
}

void AWeaponBase::UnfoldWeapon()
{
	if (bFoldedInHand)
	{
		bFoldedInHand = false;
		ApplyRowMeshes();
	}
}

void AWeaponBase::OnHolsterMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage != PlayingHolsterMontage || !bHolsterPending)
	{
		return;
	}
	bHolsterPending = false;
	// Finished without a Holster Weapon notify: put the weapon away now. Interrupted (attack): keep it drawn.
	if (!bInterrupted)
	{
		Holster();
	}
	else
	{
		UnfoldWeapon();
	}
}

// ----------------------------------------------------------------------
// Shared
// ----------------------------------------------------------------------

void AWeaponBase::SetAttackSlots(const FAttackSlot& InRangedSlot, const FAttackSlot& InMeleeSlot)
{
	RangedSlotData = InRangedSlot;
	MeleeSlotData = InMeleeSlot;
	RangedShotsPerSecond = FMath::Max(0.f, InRangedSlot.AttackSpeed);
	MeleeSpeedMultiplier = InMeleeSlot.AttackSpeed > 0.f ? InMeleeSlot.AttackSpeed : 1.f;
	MeleeComboCount = FMath::Max(1, InMeleeSlot.ComboCount);
	RangedComboCount = FMath::Max(1, InRangedSlot.ComboCount);
	RangedDamage = InRangedSlot.Damage;
	MeleeDamage = InMeleeSlot.Damage;
	MeleeComboIndex = 0;
	RangedComboIndex = 0;
	LastRangedFireTime = -1.0;

	RangedDrawSocket = InRangedSlot.DrawSocket;
	RangedHolsterSocket = InRangedSlot.HolsterSocket;
	MeleeDrawSocket = InMeleeSlot.DrawSocket;
	MeleeHolsterSocket = InMeleeSlot.HolsterSocket;
	RangedOffHandDrawSocket = InRangedSlot.OffHandDrawSocket;
	RangedOffHandHolsterSocket = InRangedSlot.OffHandHolsterSocket;
	MeleeOffHandDrawSocket = InMeleeSlot.OffHandDrawSocket;
	MeleeOffHandHolsterSocket = InMeleeSlot.OffHandHolsterSocket;

	// Soft references -> loaded assets, once per equip (not per attack). Empty soft refs are skipped.
	RangedProjectileClass = InRangedSlot.ProjectileClass.LoadSynchronous();
	MeleeProjectileClass = InMeleeSlot.ProjectileClass.LoadSynchronous();

	// Row meshes (None = keep the Blueprint's mesh). Applied now if the mesh components are already known,
	// otherwise when the Blueprint calls Set Weapon Meshes.
	RangedRowMesh = InRangedSlot.WeaponMesh.LoadSynchronous();
	MeleeRowMesh = InMeleeSlot.WeaponMesh.LoadSynchronous();
	RangedOffHandRowMesh = InRangedSlot.OffHandMesh.LoadSynchronous();
	MeleeOffHandRowMesh = InMeleeSlot.OffHandMesh.LoadSynchronous();
	RangedHolsteredRowMesh = InRangedSlot.HolsteredMesh.LoadSynchronous();
	MeleeHolsteredRowMesh = InMeleeSlot.HolsteredMesh.LoadSynchronous();

	// Hover weapons: the ranged mesh floats behind the character, so it never goes on a hand's mesh component.
	HoverWeapons = FindComponentByClass<UHoverWeaponsComponent>();
	if (HoverWeapons)
	{
		HoverWeapons->Setup(RangedRowMesh, InRangedSlot);
		HoverWeapons->OnChanged.BindUObject(this, &AWeaponBase::UpdateAuras); // each floating weapon has its own aura
		RangedRowMesh = nullptr;
	}
	ApplyRowMeshes();

	LoadedSlotAssets.Reset();
	PreloadSlotAssets(InRangedSlot, RangedMontages);
	PreloadSlotAssets(InMeleeSlot, MeleeMontages);
	RangedHolsterMontage = InRangedSlot.HolsterMontage.LoadSynchronous();
	MeleeHolsterMontage = InMeleeSlot.HolsterMontage.LoadSynchronous();

	if (MeleeMontages.Num() > 0 && MeleeMontages.Num() != MeleeComboCount)
	{
		UE_LOG(LogWeaponBase, Warning, TEXT("%s: melee Combo Count is %d but the melee slot has %d Attack Montages. Make them match."),
			*GetName(), MeleeComboCount, MeleeMontages.Num());
	}
	if (RangedMontages.Num() > 1 && RangedMontages.Num() != RangedComboCount)
	{
		UE_LOG(LogWeaponBase, Warning, TEXT("%s: ranged Combo Count is %d but the ranged slot has %d Attack Montages. Make them match."),
			*GetName(), RangedComboCount, RangedMontages.Num());
	}
	UpdateAuras(); // only matters when the slots change while the weapon is already in the hand
}

UAnimMontage* AWeaponBase::GetAttackMontage(bool bMelee) const
{
	const TArray<TObjectPtr<UAnimMontage>>& Montages = bMelee ? MeleeMontages : RangedMontages;
	if (Montages.Num() == 0)
	{
		UE_LOG(LogWeaponBase, Warning, TEXT("%s: no %s Attack Montage loaded. Check the row's %s Slot -> Attack Montage."),
			*GetName(), bMelee ? TEXT("melee") : TEXT("ranged"), bMelee ? TEXT("Melee") : TEXT("Ranged"));
		return nullptr;
	}
	const int32 Index = FMath::Clamp(bMelee ? MeleeComboIndex : RangedComboIndex, 0, Montages.Num() - 1);
	return Montages[Index];
}

// ----------------------------------------------------------------------
// Projectiles
// ----------------------------------------------------------------------

FVector AWeaponBase::GetCrosshairAimPoint(float Range) const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor ? FindCrosshairAimPoint(OwnerActor, Range) : GetActorLocation() + GetActorForwardVector() * Range;
}

void AWeaponBase::GetAimRay(const AActor* Shooter, FVector& OutStart, FVector& OutDirection)
{
	OutStart = FVector::ZeroVector;
	OutDirection = FVector::ForwardVector;
	if (!Shooter)
	{
		return;
	}

	// The camera (player), or the shooter's eyes (anything else).
	FVector ViewLocation;
	FRotator ViewRotation;
	Shooter->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	if (const APawn* Pawn = Cast<APawn>(Shooter))
	{
		if (const APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
		{
			PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		}
	}
	OutDirection = ViewRotation.Vector();

	// Slide the start along the view until it is level with the front of the shooter. Still exactly on the crosshair's line.
	const float Ahead = FVector::DotProduct(Shooter->GetActorLocation() - ViewLocation, OutDirection) + Shooter->GetSimpleCollisionRadius();
	OutStart = ViewLocation + OutDirection * FMath::Max(0.f, Ahead);
}

FVector AWeaponBase::GetShotOrigin(const AActor* Shooter)
{
	return Shooter ? Shooter->GetActorLocation() + FVector(0.f, 0.f, ShotOriginHeight) : FVector::ZeroVector;
}

FVector AWeaponBase::FindCrosshairAimPoint(const AActor* Shooter, float Range, const UPrimitiveComponent** OutComponent)
{
	FVector Start;
	FVector Direction;
	GetAimRay(Shooter, Start, Direction);
	const FVector End = Start + Direction * Range;

	FHitResult Hit;
	AActor* Enemy = nullptr;
	const bool bHit = TraceShot(Shooter, Start, End, /*bSkipStartOverlaps*/ true, Hit, Enemy);
	if (OutComponent)
	{
		*OutComponent = bHit ? Hit.GetComponent() : nullptr;
	}
	return bHit ? FVector(Hit.ImpactPoint) : End;
}

bool AWeaponBase::TraceShot(const AActor* Shooter, const FVector& Start, const FVector& End, bool bSkipStartOverlaps,
	FHitResult& OutHit, AActor*& OutEnemy, float Radius)
{
	OutHit = FHitResult();
	OutEnemy = nullptr;
	const UWorld* World = Shooter ? Shooter->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	// Never the shooter, anything attached to them (weapons) or anything they own (their projectiles in flight).
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponShot), false);
	Params.AddIgnoredActor(Shooter);
	TArray<AActor*> Attached;
	Shooter->GetAttachedActors(Attached, true, true);
	Params.AddIgnoredActors(Attached);
	for (const AActor* Child : Shooter->Children)
	{
		if (Child)
		{
			Params.AddIgnoredActor(Child);
		}
	}

	// 1) Scenery, tested the way a Weapon Projectile flies: solid static / movable meshes block it, triggers don't.
	FCollisionResponseParams Responses(ECR_Ignore);
	Responses.CollisionResponse.SetResponse(ECC_WorldStatic, ECR_Block);
	Responses.CollisionResponse.SetResponse(ECC_WorldDynamic, ECR_Block);
	FCollisionQueryParams SceneryParams = Params;
	const FCollisionShape Shape = FCollisionShape::MakeSphere(FMath::Max(0.f, Radius)); // radius 0 = a line trace
	FHitResult SceneryHit;
	bool bScenery = false;
	constexpr int32 MaxStartOverlaps = 4;
	for (int32 Try = 0; Try <= MaxStartOverlaps; ++Try)
	{
		bScenery = World->SweepSingleByChannel(SceneryHit, Start, End, FQuat::Identity, ECC_WorldDynamic, Shape, SceneryParams, Responses);
		if (!bScenery || !bSkipStartOverlaps || !SceneryHit.bStartPenetrating || !SceneryHit.GetComponent())
		{
			break;
		}
		SceneryParams.AddIgnoredComponent(SceneryHit.GetComponent()); // Start is inside this one: look past it
		bScenery = false;
	}

	// 2) Living enemies in front of that scenery. By object type, because enemy shields only overlap.
	const FVector EnemyEnd = bScenery ? FVector(SceneryHit.Location) : End;
	TArray<FHitResult> PawnHits;
	World->SweepMultiByObjectType(PawnHits, Start, EnemyEnd, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), Shape, Params);
	for (const FHitResult& PawnHit : PawnHits) // nearest first
	{
		if (bSkipStartOverlaps && PawnHit.bStartPenetrating)
		{
			continue;
		}
		if (IsShotTarget(PawnHit.GetActor(), Shooter))
		{
			OutHit = PawnHit;
			OutEnemy = PawnHit.GetActor();
			return true;
		}
	}

	if (!bScenery)
	{
		return false;
	}
	OutHit = SceneryHit;

	// Something an enemy holds (a sword attached to it) counts as hitting that enemy, like it does for projectiles.
	AActor* Blocker = SceneryHit.GetActor();
	for (AActor* Candidate : { Blocker, Blocker ? Blocker->GetAttachParentActor() : nullptr, Blocker ? Blocker->GetOwner() : nullptr })
	{
		if (IsShotTarget(Candidate, Shooter))
		{
			OutEnemy = Candidate;
			break;
		}
	}
	return true;
}

bool AWeaponBase::IsShotPathBlocked(const AActor* Shooter, const FVector& Origin, const FVector& AimPoint,
	const UPrimitiveComponent* AimComponent, float Radius)
{
	auto StopsShort = [&AimPoint](const FHitResult& Hit)
	{
		return FVector::Dist(Hit.ImpactPoint, AimPoint) > BlockedShotTolerance;
	};

	// The middle of the shot.
	FHitResult Hit;
	AActor* Enemy = nullptr;
	if (TraceShot(Shooter, Origin, AimPoint, /*bSkipStartOverlaps*/ false, Hit, Enemy) && !Enemy && StopsShort(Hit))
	{
		return true;
	}
	if (Radius <= 0.f)
	{
		return false;
	}

	// Its full thickness, so it can't clip the edge of a rock. Touching what is aimed at doesn't count: a thick shot
	// aimed at the ground far away always touches that ground a little early.
	return TraceShot(Shooter, Origin, AimPoint, /*bSkipStartOverlaps*/ false, Hit, Enemy, Radius)
		&& !Enemy && Hit.GetComponent() != AimComponent && StopsShort(Hit);
}

FVector AWeaponBase::GetClearShotStart(const AActor* Shooter, const FVector& Muzzle, const FVector& AimPoint, float Radius,
	const UPrimitiveComponent* AimComponent)
{
	const FVector Chest = GetShotOrigin(Shooter);
	if (!Shooter || !IsShotPathBlocked(Shooter, Muzzle, AimPoint, AimComponent, Radius)
		|| IsShotPathBlocked(Shooter, Chest, AimPoint, AimComponent, Radius))
	{
		return Muzzle;
	}

	// Just in front of the body (never past the target), so it doesn't appear inside the character.
	const FVector ToAim = AimPoint - Chest;
	return Chest + ToAim.GetSafeNormal() * FMath::Min(Shooter->GetSimpleCollisionRadius(), ToAim.Size() * 0.5f);
}

float AWeaponBase::GetProjectileRadius(TSubclassOf<AActor> ProjectileClass)
{
	const AWeaponProjectile* Defaults = ProjectileClass ? Cast<AWeaponProjectile>(ProjectileClass->GetDefaultObject()) : nullptr;
	return Defaults ? Defaults->HitRadius : 0.f;
}

TSubclassOf<AActor> AWeaponBase::GetCurrentRangedProjectileClass() const
{
	if (const USkillComponent* Skills = GetOwnerSkills())
	{
		const FWeaponEmpowerment Empowerment = Skills->GetWeaponEmpowerment();
		if (Empowerment.RangedProjectileOverride)
		{
			return Empowerment.RangedProjectileOverride.Get();
		}
	}
	return GetProjectileClass(false);
}

bool AWeaponBase::IsRangedShotBlocked() const
{
	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor || (RangedSlotData.Delivery != EAttackDelivery::Projectile && RangedSlotData.Delivery != EAttackDelivery::Hitscan))
	{
		return false;
	}
	const UPrimitiveComponent* AimComponent = nullptr;
	const FVector AimPoint = FindCrosshairAimPoint(OwnerActor, RangedSlotData.TraceRange > 0.f ? RangedSlotData.TraceRange : 10000.f, &AimComponent);
	const float Radius = RangedSlotData.Delivery == EAttackDelivery::Projectile ? GetProjectileRadius(GetCurrentRangedProjectileClass()) : 0.f;
	return IsShotPathBlocked(OwnerActor, GetShotOrigin(OwnerActor), AimPoint, AimComponent, Radius);
}

AActor* AWeaponBase::SpawnAttackProjectile(bool bMelee)
{
	TSubclassOf<AActor> ProjectileClass = GetProjectileClass(bMelee);
	FAttackSlot Slot = bMelee ? MeleeSlotData : RangedSlotData;

	// Skill empowerment (M1 only): a different projectile (chi fist, sniper round) and / or more damage.
	if (!bMelee)
	{
		if (const USkillComponent* Skills = GetOwnerSkills())
		{
			const FWeaponEmpowerment Empowerment = Skills->GetWeaponEmpowerment();
			if (Empowerment.RangedProjectileOverride)
			{
				ProjectileClass = Empowerment.RangedProjectileOverride.Get();
			}
			Slot.Damage *= Empowerment.RangedDamageMultiplier;
		}
	}

	// Muzzle: the slot mesh's "Muzzle" socket, else the mesh, else (no mesh: thrown knife) the slot's hand.
	return SpawnProjectileFrom(GetSlotMuzzleLocation(bMelee), ProjectileClass, Slot, bMelee, FProjectileCast());
}

bool AWeaponBase::IsMeleeSpell() const
{
	return MeleeSlotData.Delivery == EAttackDelivery::Projectile && GetProjectileClass(true) != nullptr;
}

void AWeaponBase::CastMeleeProjectile(const FProjectileCast& CastSettings)
{
	const AActor* Shooter = GetOwner();
	if (!Shooter || !bMeleeBusy || AreAttacksBlocked())
	{
		return;
	}
	FAttackSlot Slot = MeleeSlotData;
	Slot.TraceRange *= GetMeleeRangeMultiplier();
	SpawnProjectileFrom(GetShotOrigin(Shooter), GetProjectileClass(true), Slot, /*bMelee*/ true, CastSettings);
}

AActor* AWeaponBase::SpawnProjectileFrom(const FVector& Start, TSubclassOf<AActor> ProjectileClass, const FAttackSlot& Slot,
	bool bMelee, const FProjectileCast& CastSettings)
{
	UWorld* World = GetWorld();
	if (!World || !ProjectileClass)
	{
		return nullptr;
	}
	FVector Muzzle = Start;

	// Aim at whatever is under the crosshair, so shots land where the player points even though they
	// leave from the weapon. If the aim point is behind / on top of the muzzle, fly along the camera instead.
	const float Range = Slot.TraceRange > 0.f ? Slot.TraceRange : 10000.f;
	const UPrimitiveComponent* AimComponent = nullptr;
	const AActor* Shooter = GetOwner();
	const FVector AimPoint = Shooter ? FindCrosshairAimPoint(Shooter, Range, &AimComponent) : GetCrosshairAimPoint(Range);

	// Next to cover the weapon can be blocked while the character isn't: then it starts at the chest.
	if (Shooter)
	{
		Muzzle = GetClearShotStart(Shooter, Muzzle, AimPoint, GetProjectileRadius(ProjectileClass), AimComponent);
	}
	FVector Direction = AimPoint - Muzzle;
	FVector CameraForward = GetActorForwardVector();
	if (const AActor* OwnerActor = GetOwner())
	{
		FVector EyeLocation;
		FRotator EyeRotation;
		OwnerActor->GetActorEyesViewPoint(EyeLocation, EyeRotation);
		if (const APawn* Pawn = Cast<APawn>(OwnerActor))
		{
			if (const APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
			{
				PC->GetPlayerViewPoint(EyeLocation, EyeRotation);
			}
		}
		CameraForward = EyeRotation.Vector();
	}
	if (Direction.Size() < 50.f || FVector::DotProduct(Direction.GetSafeNormal(), CameraForward) < 0.f)
	{
		Direction = CameraForward;
	}
	Direction.Normalize();

	const FTransform SpawnTransform(Direction.Rotation(), Muzzle);
	AActor* OwnerActor = GetOwner();

	// Weapon projectiles: set up before Begin Play (deferred spawn), so even a point-blank hit has its data.
	if (ProjectileClass->IsChildOf(AWeaponProjectile::StaticClass()))
	{
		AWeaponProjectile* Projectile = World->SpawnActorDeferred<AWeaponProjectile>(ProjectileClass, SpawnTransform,
			OwnerActor, Cast<APawn>(OwnerActor), ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Projectile)
		{
			return nullptr;
		}
		const float Scale = bMelee ? MeleeCryScale : RangedCryScale;
		if (Scale == 1.f)
		{
			Projectile->InitFromWeapon(this, Slot, Direction, bMelee, CastSettings);
		}
		else
		{
			FAttackSlot Empowered = Slot;
			Empowered.Damage *= Scale;
			Projectile->InitFromWeapon(this, Empowered, Direction, bMelee, CastSettings);
		}
		UGameplayStatics::FinishSpawningActor(Projectile, SpawnTransform);
		return Projectile;
	}

	// Any other actor class (old Blueprint projectiles): just spawn it facing the aim point.
	UE_LOG(LogWeaponBase, Warning, TEXT("%s: Projectile Class %s isn't a Weapon Projectile child, so it gets no damage data."),
		*GetName(), *GetNameSafe(ProjectileClass));
	FActorSpawnParameters Params;
	Params.Owner = OwnerActor;
	Params.Instigator = Cast<APawn>(OwnerActor);
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World->SpawnActor<AActor>(ProjectileClass, SpawnTransform, Params);
}

void AWeaponBase::PreloadSlotAssets(const FAttackSlot& Slot, TArray<TObjectPtr<UAnimMontage>>& OutMontages)
{
	OutMontages.Reset();

	auto LoadPath = [this](const FSoftObjectPath& Path)
	{
		if (Path.IsNull())
		{
			return;
		}
		if (UObject* Asset = Path.TryLoad())
		{
			LoadedSlotAssets.Add(Asset);
		}
		else
		{
			UE_LOG(LogWeaponBase, Warning, TEXT("%s: could not load %s from its attack slot."), *GetName(), *Path.ToString());
		}
	};

	for (const TSoftObjectPtr<UAnimMontage>& Montage : Slot.AttackMontage)
	{
		if (Montage.IsNull())
		{
			continue;
		}
		if (UAnimMontage* Loaded = Montage.LoadSynchronous())
		{
			OutMontages.Add(Loaded);
			LoadedSlotAssets.Add(Loaded);
		}
		else
		{
			UE_LOG(LogWeaponBase, Warning, TEXT("%s: could not load montage %s from its attack slot."), *GetName(), *Montage.ToString());
		}
	}
	LoadPath(Slot.AttackSound.ToSoftObjectPath());
	LoadPath(Slot.ImpactSound.ToSoftObjectPath());
	LoadPath(Slot.CriticalImpactSound.ToSoftObjectPath());
	LoadPath(Slot.ImpactFX.ToSoftObjectPath());
	LoadPath(Slot.CriticalImpactFX.ToSoftObjectPath());
	LoadPath(Slot.TrailFX.ToSoftObjectPath());
	LoadPath(Slot.TracerFX.ToSoftObjectPath());
	LoadPath(Slot.MuzzleFX.ToSoftObjectPath());
	LoadPath(Slot.AuraFX.ToSoftObjectPath());
}

// ----------------------------------------------------------------------
// Sockets
// ----------------------------------------------------------------------

void AWeaponBase::SetWeaponMeshes(USceneComponent* InRangedMesh, USceneComponent* InMeleeMesh)
{
	RangedMesh = InRangedMesh;
	MeleeMesh = InMeleeMesh;
	ApplyRowMeshes(); // the row's meshes replace the Blueprint's (if the row has any)
	Holster(); // start on the holster sockets (Blueprint overrides still run)
}

void AWeaponBase::SetOffHandMeshes(USceneComponent* InRangedOffHandMesh, USceneComponent* InMeleeOffHandMesh)
{
	RangedOffHandMesh = InRangedOffHandMesh;
	MeleeOffHandMesh = InMeleeOffHandMesh;
	ApplyRowMeshes(); // the slot's Off Hand Mesh, or the same row mesh in both hands
	Holster();
}

void AWeaponBase::RefreshFanStance(bool bDraw)
{
	if (bDraw)
	{
		Draw();
		RestartAutoHolsterTimer();
	}
	ApplyRowMeshes();
	UpdateAuras();
}

float AWeaponBase::BeginEmpoweredAttack() const
{
	auto* Skills = GetOwnerSkills();
	auto* Buff = Skills ? Cast<USkill_Secondary>(Skills->GetSkill(ESkillSlot::Secondary)) : nullptr;
	auto* Passive = Skills ? Skills->GetPassive() : nullptr;
	return (Buff ? Buff->ConsumeAttackMultiplier() : 1.f) * (Passive ? Passive->StartWeaponAttack() : 1.f);
}

void AWeaponBase::ApplyRowMeshes()
{
	auto* Skills = GetOwnerSkills();
	const auto* Stance = Skills ? Cast<USkill_FanStance>(Skills->GetSkill(ESkillSlot::Basic)) : nullptr;
	const bool bStanceClosed = Stance && Stance->IsClosed();
	auto ApplyOne = [this](USceneComponent* Component, UStaticMesh* Mesh, const TCHAR* SlotName)
	{
		if (!Component || !Mesh)
		{
			return; // no component yet, or the row has no mesh: keep the Blueprint's
		}
		UStaticMeshComponent* MeshComponent = Cast<UStaticMeshComponent>(Component);
		if (!MeshComponent)
		{
			UE_LOG(LogWeaponBase, Warning, TEXT("%s: the %s mesh component isn't a Static Mesh Component, so the row's Weapon Mesh %s can't be shown."),
				*GetName(), SlotName, *GetNameSafe(Mesh));
			return;
		}
		if (MeshComponent->GetStaticMesh() != Mesh)
		{
			MeshComponent->SetStaticMesh(Mesh);
			// Row meshes are sized in the asset (Build Scale), so drop the Blueprint component's scale.
			// The melee weapon keeps its Weapon Size: put away while it still shrinks, the new mesh finishes the shrink from the same size.
			const bool bIsMeleeWeapon = Component == MeleeMesh.Get() || Component == MeleeOffHandMesh.Get();
			MeshComponent->SetRelativeScale3D(FVector(bIsMeleeWeapon ? MeleeWeaponSize : 1.f));
		}
	};

	// Holstered slots show their Holstered Mesh, if the row has one (closed book); otherwise the Weapon Mesh.
	// Fold Weapon: closed already, though still in the hand.
	UStaticMesh* RangedLook = (!bRangedSlotOut || bFoldedInHand || bStanceClosed) && RangedHolsteredRowMesh ? RangedHolsteredRowMesh.Get() : RangedRowMesh.Get();
	UStaticMesh* MeleeLook = (!bMeleeSlotOut || bFoldedInHand || bStanceClosed) && MeleeHolsteredRowMesh ? MeleeHolsteredRowMesh.Get() : MeleeRowMesh.Get();

	// One weapon for both slots (staff, greatsword): the melee slot's mesh wins, ranged as fallback.
	if (RangedMesh && RangedMesh == MeleeMesh)
	{
		ApplyOne(MeleeMesh, MeleeLook ? MeleeLook : RangedLook, TEXT("shared"));
	}
	else
	{
		ApplyOne(RangedMesh, RangedLook, TEXT("ranged"));
		ApplyOne(MeleeMesh, MeleeLook, TEXT("melee"));
	}
	// Off hand: the slot's own Off Hand Mesh (shield), else the same mesh as the main hand (dual wield).
	ApplyOne(RangedOffHandMesh, RangedOffHandRowMesh ? RangedOffHandRowMesh.Get() : RangedLook, TEXT("ranged off-hand"));
	ApplyOne(MeleeOffHandMesh, MeleeOffHandRowMesh ? MeleeOffHandRowMesh.Get() : MeleeLook, TEXT("melee off-hand"));

	// No Off Hand Draw Socket in the row = nothing in the off hand (two-handed weapon): hide it instead of leaving it at the feet.
	if (RangedOffHandMesh)
	{
		RangedOffHandMesh->SetVisibility(!RangedOffHandDrawSocket.IsNone(), /*bPropagateToChildren*/ true);
	}
	if (MeleeOffHandMesh)
	{
		MeleeOffHandMesh->SetVisibility(!MeleeOffHandDrawSocket.IsNone(), /*bPropagateToChildren*/ true);
	}

	// Still in the air: that hand stays empty.
	for (int32 HandIndex = 0; HandIndex < 2; ++HandIndex)
	{
		if (USceneComponent* Thrown = HandIndex == 1 ? RangedOffHandMesh.Get() : RangedMesh.Get(); Thrown && ThrownWeapons[HandIndex].IsValid())
		{
			Thrown->SetVisibility(false, /*bPropagateToChildren*/ true);
		}
	}
}

void AWeaponBase::SetSlotsInHand(bool bRanged, bool bMelee)
{
	bRangedSlotOut = bRanged;
	bMeleeSlotOut = bMelee;
	bFoldedInHand = false; // drawn is open, holstered is closed anyway

	// Rows without a Holstered Mesh never change look, so leave their meshes alone.
	if (RangedHolsteredRowMesh || MeleeHolsteredRowMesh)
	{
		ApplyRowMeshes();
	}
	if (HoverWeapons)
	{
		HoverWeapons->SetShown(bRanged);
	}
	UpdateAuras(); // after the meshes, so an aura starts on the drawn look (open book)
}

void AWeaponBase::Draw_Implementation()
{
	if (bOneWeaponInHand)
	{
		DrawSlot(bMeleeInHand); // bring out whichever weapon was used last
		return;
	}
	AttachMeshesToSockets(true);
}

void AWeaponBase::DrawSlot(bool bMelee)
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
	if (!Body)
	{
		return;
	}
	StopHolsterGlide(); // drawn again while it was still flying
	bIsDrawn = true;
	bMeleeInHand = bMelee;

	const FAttachmentTransformRules Rules(EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget,
		EAttachmentRule::KeepRelative, false);
	auto AttachOne = [&](USceneComponent* Mesh, FName Socket)
	{
		if (Mesh && !Socket.IsNone() && Body->DoesSocketExist(Socket))
		{
			Mesh->AttachToComponent(Body, Rules, Socket);
		}
	};

	// Same mesh for both slots (staff): just put it in the hand.
	if (RangedMesh && RangedMesh == MeleeMesh)
	{
		SetSlotsInHand(true, true);
		AttachOne(MeleeMesh, MeleeDrawSocket.IsNone() ? RangedDrawSocket : MeleeDrawSocket);
		AttachOne(RangedOffHandMesh, RangedOffHandDrawSocket); // one per hand (chakrams): the off hand comes along
		AttachOne(MeleeOffHandMesh, MeleeOffHandDrawSocket);
		return;
	}

	// Used weapon in the hand, the other one holstered. Without a holster socket the other one stays where it is.
	const bool bOtherCanHolster = bMelee
		? !(RangedHolsterSocket.IsNone() && RangedOffHandHolsterSocket.IsNone())
		: !(MeleeHolsterSocket.IsNone() && MeleeOffHandHolsterSocket.IsNone());
	SetSlotsInHand(!bMelee || (bRangedSlotOut && !bOtherCanHolster), bMelee || (bMeleeSlotOut && !bOtherCanHolster));
	AttachOne(bMelee ? MeleeMesh.Get() : RangedMesh.Get(), bMelee ? MeleeDrawSocket : RangedDrawSocket);
	const FName OtherHolster = bMelee ? RangedHolsterSocket : MeleeHolsterSocket;
	if (!OtherHolster.IsNone())
	{
		AttachOne(bMelee ? RangedMesh.Get() : MeleeMesh.Get(), OtherHolster);
	}

	// Dual wield: the used slot's off-hand weapon comes out too; the other slot's goes to its off-hand holster.
	AttachOne(bMelee ? MeleeOffHandMesh.Get() : RangedOffHandMesh.Get(), bMelee ? MeleeOffHandDrawSocket : RangedOffHandDrawSocket);
	const FName OtherOffHandHolster = bMelee ? RangedOffHandHolsterSocket : MeleeOffHandHolsterSocket;
	if (!OtherOffHandHolster.IsNone())
	{
		AttachOne(bMelee ? RangedOffHandMesh.Get() : MeleeOffHandMesh.Get(), OtherOffHandHolster);
	}
}

void AWeaponBase::Holster_Implementation()
{
	AttachMeshesToSockets(false);
}

void AWeaponBase::AttachMeshesToSockets(bool bToHands)
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Body = Character ? Character->GetMesh() : nullptr;
	if (!Body)
	{
		return;
	}
	StopHolsterGlide();
	bIsDrawn = bToHands;
	SetSlotsInHand(bToHands, bToHands); // open or close weapons that have a Holstered Mesh

	// Snap position and rotation to the socket, keep the component's own scale.
	const FAttachmentTransformRules Rules(EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget,
		EAttachmentRule::KeepRelative, false);

	auto AttachOne = [&](USceneComponent* Mesh, FName Socket)
	{
		if (!Mesh || Socket.IsNone())
		{
			return;
		}
		if (!Body->DoesSocketExist(Socket))
		{
			UE_LOG(LogWeaponBase, Warning, TEXT("%s: socket '%s' doesn't exist on %s."),
				*GetNameSafe(this), *Socket.ToString(), *GetNameSafe(Body->GetSkeletalMeshAsset()));
			return;
		}
		Mesh->AttachToComponent(Body, Rules, Socket);
	};

	// No holster socket set: fall back to the hand, so a weapon never floats.
	const FName MeleeSocket = bToHands || MeleeHolsterSocket.IsNone() ? MeleeDrawSocket : MeleeHolsterSocket;
	const FName RangedSocket = bToHands || RangedHolsterSocket.IsNone() ? RangedDrawSocket : RangedHolsterSocket;

	if (RangedMesh && RangedMesh == MeleeMesh)
	{
		// One weapon for both slots (staff, greatsword): the melee slot's sockets win, ranged as fallback.
		AttachOne(MeleeMesh, MeleeSocket.IsNone() ? RangedSocket : MeleeSocket);
	}
	else
	{
		AttachOne(RangedMesh, RangedSocket);
		AttachOne(MeleeMesh, MeleeSocket);
	}

	// Dual wield off-hand meshes, same rule: no off-hand holster socket = stays in the off hand.
	const FName RangedOffSocket = bToHands || RangedOffHandHolsterSocket.IsNone() ? RangedOffHandDrawSocket : RangedOffHandHolsterSocket;
	const FName MeleeOffSocket = bToHands || MeleeOffHandHolsterSocket.IsNone() ? MeleeOffHandDrawSocket : MeleeOffHandHolsterSocket;
	AttachOne(RangedOffHandMesh, RangedOffSocket);
	AttachOne(MeleeOffHandMesh, MeleeOffSocket);
}

float AWeaponBase::GetAttackSpeedMultiplier() const
{
	const AActor* OwnerActor = GetOwner();
	const UStatsManagerComponent* Stats = OwnerActor ? OwnerActor->FindComponentByClass<UStatsManagerComponent>() : nullptr;
	const float Stat = Stats ? Stats->GetTotal(ECharacterStatType::AttackSpeed) : 1.f;

	// A missing / zero stat must never freeze attacks: treat it as normal speed.
	return Stat > 0.f ? FMath::Max(0.1f, Stat) : 1.f;
}

float AWeaponBase::GetAttackPlayRate(bool bMelee) const
{
	return GetAttackSpeedMultiplier() * (bMelee ? MeleeSpeedMultiplier : 1.f);
}

void AWeaponBase::NotifySkillsOfAttack(bool bMelee)
{
	// Let skills react to attacks (Titan's Wrath shockwaves).
	if (const AActor* OwnerActor = GetOwner())
	{
		if (USkillComponent* Skills = OwnerActor->FindComponentByClass<USkillComponent>())
		{
			Skills->NotifyWeaponAttack(bMelee);
		}
	}
}

// ----------------------------------------------------------------------
// Ranged: fire rate
// ----------------------------------------------------------------------

float AWeaponBase::GetRangedStrikeRange() const
{
	return RangedSlotData.TraceRange > 0.f ? RangedSlotData.TraceRange : DefaultStrikeRange;
}

bool AWeaponBase::HasRangedTarget() const
{
	return RangedSlotData.Delivery != EAttackDelivery::Strike || FindStrikeTarget(GetRangedStrikeRange()) != nullptr;
}

float AWeaponBase::GetImpactPause(bool bMelee, float Configured) const
{
	const float Base = Configured > 0.f ? Configured : (bMelee ? DefaultMeleeHitstop : 0.012f);
	const bool bFinisher = bMelee && MeleeComboCount > 1 && MeleeComboIndex == MeleeComboCount - 1;
	return bFinisher ? Base * FinisherHitstopScale : Base;
}

bool AWeaponBase::CanFireNow() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() >= RangedReadyTime && !bShotPending;
}

void AWeaponBase::ClearQueuedAttack()
{
	bSwingQueued = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(QueuedSwingTimer);
		World->GetTimerManager().ClearTimer(FireBufferTimer);
	}
}

void AWeaponBase::LockWeaponMovement(TWeakObjectPtr<AController>& Lock)
{
	ACharacter* Hero = Cast<ACharacter>(GetOwner());
	if (!Hero || !Hero->IsPlayerControlled() || Lock.IsValid()) return;
	Lock = Hero->GetController();
	Lock->SetIgnoreMoveInput(true);
	Hero->ConsumeMovementInputVector();
	if (UCharacterMovementComponent* Move = Hero->GetCharacterMovement())
	{
		Move->Velocity.X = 0.f;
		Move->Velocity.Y = 0.f;
	}
}

void AWeaponBase::CheckSwingRecovery()
{
	UAnimInstance* Anim = GetOwnerAnimInstance();
	UAnimMontage* Montage = CurrentMeleeMontage.Get();
	if (!Anim || !Montage || !Anim->Montage_IsActive(Montage)
		|| (bReachedHitFrame && Anim->Montage_GetPosition(Montage) >= LastImpactTime))
	{
		StopLunge();
		RestoreOrientAfterLunge();
		ReleasePlantedSwing();
	}
}

void AWeaponBase::ReleasePlantedSwing()
{
	if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(SwingRecoveryTimer);
	if (AController* Controller = PlantedController.Get()) Controller->SetIgnoreMoveInput(false);
	PlantedController.Reset();
}

void AWeaponBase::CancelCombatAttack()
{
	if (auto* Anim = GetOwnerAnimInstance())
	{
		if (UAnimMontage* Shot = GetAttackMontage(false); Shot && Anim->Montage_IsPlaying(Shot))
			Anim->Montage_Stop(0.06f, Shot);
	}
	ClearQueuedAttack();
	UAnimMontage* SwingMontage = CurrentMeleeMontage.Get();
	CurrentMeleeMontage.Reset();
	bMeleeBusy = false;
	bComboWindowOpen = false;
	MeleeComboIndex = 0;
	ReleasePlantedSwing();
	StopLunge();
	RestoreOrientAfterLunge();
	if (bShotPending) CancelPendingShot();
	if (SwingMontage)
	{
		EndWeaponTrail();
		if (UAnimInstance* Anim = GetOwnerAnimInstance()) Anim->Montage_Stop(0.06f, SwingMontage);
	}
}

bool AWeaponBase::TryFire()
{
	UWorld* World = GetWorld();
	if (!World || AreAttacksBlocked() || !HasRangedTarget())
	{
		return false;
	}

	const double Now = World->GetTimeSeconds();
	if (Now >= RangedReadyTime)
	{
		World->GetTimerManager().ClearTimer(FireBufferTimer);
		PerformFire();
		return true;
	}

	// Slightly early: remember the click and fire the moment it's allowed.
	const double Remaining = RangedReadyTime - Now;
	if (Remaining <= FireInputBuffer)
	{
		World->GetTimerManager().SetTimer(FireBufferTimer, this, &AWeaponBase::PerformFire,
			FMath::Max(0.01f, static_cast<float>(Remaining)), false);
		return true;
	}
	return false;
}

void AWeaponBase::PerformFire()
{
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;

	// The last shot is still on its way out (very high fire rate): let it go first, so none is lost.
	if (bShotPending)
	{
		ReleaseShotNow();
	}

	// Strike: no enemy, no shot (a buffered click can lose its enemy before it goes off). Otherwise remember who it is for.
	if (RangedSlotData.Delivery == EAttackDelivery::Strike)
	{
		AActor* Target = FindStrikeTarget(GetRangedStrikeRange());
		if (!Target)
		{
			return;
		}
		StrikeShotTarget = Target;
		StrikeShotLocation = Target->GetActorLocation();
		bHasStrikeShot = true;
	}

	// Fire Rate Multiplier from skills (Sniper's Nest 0.5 = half as many shots per second).
	float FireRateMultiplier = 1.f;
	if (const USkillComponent* Skills = GetOwnerSkills())
	{
		FireRateMultiplier = Skills->GetWeaponEmpowerment().FireRateMultiplier;
	}
	const float ShotsPerSecond = RangedShotsPerSecond * GetAttackSpeedMultiplier() * FireRateMultiplier;
	const double ShotInterval = ShotsPerSecond > 0.f ? 1.0 / ShotsPerSecond : 0.0;
	RangedReadyTime = Now + ShotInterval;

	// Ranged combo (visual cycle): next shot's montage if the player kept firing, otherwise back to shot 1.
	const bool bKeptFiring = RangedComboCount > 1 && LastRangedFireTime >= 0.0
		&& (Now - LastRangedFireTime) <= ShotInterval + RangedComboResetTime;
	RangedComboIndex = bKeptFiring ? (RangedComboIndex + 1) % RangedComboCount : 0;
	if (HoverWeapons)
	{
		RangedComboIndex = HoverWeapons->GetNextIndex() % RangedComboCount; // the gesture belongs to the weapon that leaves
	}
	LastRangedFireTime = Now;

	RestartAutoHolsterTimer(); // back in combat: put-away happens Auto Holster Delay after the last attack

	bMeleeInHand = false; // last weapon used (picks the Holster Montage)
	if (bOneWeaponInHand)
	{
		DrawSlot(false); // ranged weapon to the hand, melee weapon to its holster
	}
	BindAnimEvents();
	Fire(); // the montage

	// Does the montage say when the shot leaves? Looked up after Fire, so an older shot's montage being replaced isn't a cancel.
	const UAnimInstance* Anim = GetOwnerAnimInstance();
	UAnimMontage* Montage = RangedMontages.Num() > 0 ? GetAttackMontage(false) : nullptr;
	const bool bHasReleaseNotify = Anim && Montage && Anim->Montage_IsPlaying(Montage)
		&& Montage->Notifies.ContainsByPredicate([](const FAnimNotifyEvent& Event) { return Cast<UAnimNotify_ReleaseShot>(Event.Notify) != nullptr; });

	bShotPending = true;
	bShotReachedRelease = !bHasReleaseNotify;
	ShotReleaseReadyTime = Now;
	ShotHand = EWeaponHand::MainHand;
	PendingShotMontage = bHasReleaseNotify ? Montage : nullptr;
	if (HoverWeapons)
	{
		HoverWeapons->SetAiming(true); // the next one tips toward the aim until the shot leaves
	}
	TryReleaseShot();
}

void AWeaponBase::DelayNextShot(float Seconds)
{
	UWorld* World = GetWorld();
	if (!World || Seconds <= 0.f)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	RangedReadyTime = FMath::Max(RangedReadyTime, Now + Seconds);

	// An early click is already waiting for the old time: move it along.
	FTimerManager& Timers = World->GetTimerManager();
	if (Timers.IsTimerActive(FireBufferTimer))
	{
		Timers.SetTimer(FireBufferTimer, this, &AWeaponBase::PerformFire,
			FMath::Max(0.01f, static_cast<float>(RangedReadyTime - Now)), false);
	}
}

void AWeaponBase::PlayShotFollowUp(UAnimMontage* Montage)
{
	static const FName FullBodySlot(TEXT("DefaultSlot"));
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	const UAnimInstance* Anim = GetOwnerAnimInstance();
	if (!Montage || !Character || !Anim || bMeleeBusy || Anim->IsSlotActive(FullBodySlot))
	{
		return;
	}
	RestartAutoHolsterTimer(); // still fighting
	Character->PlayAnimMontage(Montage, GetAttackPlayRate(false));
}

// ----------------------------------------------------------------------
// Ranged: when the shot leaves
// ----------------------------------------------------------------------

void AWeaponBase::NotifyShotReleasePoint(EWeaponHand Hand)
{
	if (!bShotPending || bShotReachedRelease)
	{
		return;
	}

	// A swing or a full-body move (dash, stagger) took over while the arms were still playing the shot.
	static const FName FullBodySlot(TEXT("DefaultSlot"));
	const UAnimInstance* Anim = GetOwnerAnimInstance();
	if (bMeleeBusy || (Anim && Anim->IsSlotActive(FullBodySlot)))
	{
		CancelPendingShot();
		return;
	}

	bShotReachedRelease = true;
	ShotReleaseReadyTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	ShotHand = Hand;
	TryReleaseShot();
}

bool AWeaponBase::IsFacingAim() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement || !Character->GetController() || !Movement->bUseControllerDesiredRotation)
	{
		return true; // nothing is turning the character to the aim, so there is nothing to wait for
	}
	return FMath::Abs(FMath::FindDeltaAngleDegrees(Character->GetActorRotation().Yaw, Character->GetControlRotation().Yaw)) <= ShotFacingAngle;
}

void AWeaponBase::TryReleaseShot()
{
	UWorld* World = GetWorld();
	if (!World || !bShotPending || !bShotReachedRelease)
	{
		return;
	}
	if (IsFacingAim() || World->GetTimeSeconds() - ShotReleaseReadyTime >= MaxShotFacingWait)
	{
		ReleaseShotNow();
		return;
	}
	if (!World->GetTimerManager().IsTimerActive(ShotFacingTimer))
	{
		World->GetTimerManager().SetTimer(ShotFacingTimer, this, &AWeaponBase::TryReleaseShot, 0.01f, true);
	}
}

void AWeaponBase::ReleaseShotNow()
{
	bShotPending = false;
	PendingShotMontage.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ShotFacingTimer);
	}
	RangedGroup = MakeShared<FPassiveAttackGroup>();
	RangedCryScale = BeginEmpoweredAttack();
	PlayMuzzleFX();
	ReleaseShot();
	if (HoverWeapons)
	{
		HoverWeapons->TakeNext(GetAttackPlayRate(false)); // after Release Shot: the projectile starts where it floats
	}
	NotifySkillsOfAttack(false);
}

void AWeaponBase::CancelPendingShot()
{
	bShotPending = false;
	PendingShotMontage.Reset();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ShotFacingTimer);
		RangedReadyTime = World->GetTimeSeconds();
	}
	if (HoverWeapons)
	{
		HoverWeapons->SetAiming(false); // it stays on her back
	}
}

// ----------------------------------------------------------------------
// Thrown weapons (a ranged projectile with Return To Owner)
// ----------------------------------------------------------------------

void AWeaponBase::NotifyThrownWeaponOut(AWeaponProjectile* Projectile)
{
	const int32 HandIndex = ShotHand == EWeaponHand::OffHand && RangedOffHandMesh ? 1 : 0;
	if (AWeaponProjectile* Previous = ThrownWeapons[HandIndex].Get(); Previous && Previous != Projectile)
	{
		Previous->FinishReturn(); // this hand's last throw isn't back yet (it had a long way): there is only one weapon
	}
	ThrownWeapons[HandIndex] = Projectile;
	ShowThrownWeaponMesh(HandIndex, false);
}

void AWeaponBase::NotifyThrownWeaponBack(const AWeaponProjectile* Projectile)
{
	for (int32 HandIndex = 0; HandIndex < 2; ++HandIndex)
	{
		// The projectile is being destroyed right now, so plain Get() could already say None.
		if (Projectile && ThrownWeapons[HandIndex].GetEvenIfUnreachable() == Projectile)
		{
			ThrownWeapons[HandIndex].Reset();
			ShowThrownWeaponMesh(HandIndex, true);
		}
	}
}

FVector AWeaponBase::GetThrownWeaponHome(const AWeaponProjectile* Projectile) const
{
	return GetHandMuzzleLocation(false, Projectile && ThrownWeapons[1].Get() == Projectile);
}

void AWeaponBase::RecallThrownWeapons()
{
	for (TWeakObjectPtr<AWeaponProjectile>& Thrown : ThrownWeapons)
	{
		if (AWeaponProjectile* Projectile = Thrown.Get())
		{
			Projectile->FinishReturn(); // calls Notify Thrown Weapon Back
		}
	}
}

void AWeaponBase::ShowThrownWeaponMesh(int32 HandIndex, bool bShow)
{
	if (USceneComponent* HandMesh = HandIndex == 1 ? RangedOffHandMesh.Get() : RangedMesh.Get())
	{
		HandMesh->SetVisibility(bShow, /*bPropagateToChildren*/ true);
		UpdateAuras(); // the aura leaves and comes back with it
	}
}

// ----------------------------------------------------------------------
// Melee: animation-driven combo
// ----------------------------------------------------------------------

UAnimInstance* AWeaponBase::GetOwnerAnimInstance() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	return Mesh ? Mesh->GetAnimInstance() : nullptr;
}

void AWeaponBase::BindAnimEvents()
{
	UAnimInstance* Anim = GetOwnerAnimInstance();
	if (!Anim || BoundAnimInstance.Get() == Anim)
	{
		return;
	}
	if (UAnimInstance* Old = BoundAnimInstance.Get())
	{
		Old->OnMontageBlendingOut.RemoveDynamic(this, &AWeaponBase::HandleMontageBlendingOut);
	}
	Anim->OnMontageBlendingOut.AddUniqueDynamic(this, &AWeaponBase::HandleMontageBlendingOut);
	BoundAnimInstance = Anim;
}

bool AWeaponBase::TrySwing()
{
	// A skill is channeling (State.Channeling): no swings.
	if (AreAttacksBlocked())
	{
		return false;
	}

	// Idle: start the combo.
	if (!bMeleeBusy)
	{
		StartSwing(false);
		return true;
	}

	// Inside the combo window: next swing right now.
	if (bComboWindowOpen)
	{
		StartSwing(true);
		return true;
	}

	// Mid-swing: remember it for the window (never interrupts the current swing).
	if (bBufferSwingInput)
	{
		bSwingQueued = true;
		return true;
	}
	return false;
}

void AWeaponBase::StartSwing(bool bContinueCombo)
{
	ReleasePlantedSwing();
	StopLunge();
	RestoreOrientAfterLunge();
	bReachedHitFrame = false;
	MeleeGroup = MakeShared<FPassiveAttackGroup>();
	MeleeCryScale = BeginEmpoweredAttack();
	MeleeComboIndex = bContinueCombo ? (MeleeComboIndex + 1) % MeleeComboCount : 0;
	BeginMeleeHitWindow(); // clean start: nobody hit yet, normal damage (each hit bar then opens its own window)
	bSwingQueued = false;
	bComboWindowOpen = false;
	bWindowSeenThisSwing = false;
	bMeleeBusy = true;
	BindAnimEvents();
	RestartAutoHolsterTimer();

	RecallThrownWeapons(); // chakrams: never swing an empty hand

	bMeleeInHand = true; // last weapon used (picks the Holster Montage)
	if (bOneWeaponInHand)
	{
		DrawSlot(true); // melee weapon to the hand, ranged weapon to its holster
	}

	// The Blueprint plays the montage inside Swing. The previous swing's montage blending out because of
	// it is expected, so ignore that event while starting.
	UAimStanceComponent* AimStance = IsMeleeSpell() && GetOwner() ? GetOwner()->FindComponentByClass<UAimStanceComponent>() : nullptr;
	if (AimStance)
	{
		AimStance->BeginAimStance(); // a spell: face the crosshair during the cast
	}
	else
	{
		// Soft lock: face the best enemy in front and lunge toward it before the swing plays.
		ApplyMeleeMagnetism();
	}

	bStartingSwing = true;
	Swing();
	bStartingSwing = false;

	UAnimInstance* Anim = GetOwnerAnimInstance();
	CurrentMeleeMontage = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
	if (CurrentMeleeMontage.IsValid() && Anim)
	{
		const USkillComponent* Skills = GetOwnerSkills();
		const bool bPaladinSmash = Skills && Skills->GetCurrentSubclass() == ESubclass::Paladin
			&& MeleeComboIndex == MeleeComboCount - 1;
		LockWeaponMovement(PlantedController);
		if (!bPaladinSmash && !PlantedSwings.Contains(MeleeComboIndex + 1))
		{
			// Use montage time so play rate and impact pauses cannot shorten the lock.
			LastImpactTime = 0.f;
			for (const FAnimNotifyEvent& Event : CurrentMeleeMontage->Notifies)
			{
				const auto* Burst = Cast<UAnimNotify_WeaponBurst>(Event.Notify);
				if (Cast<UAnimNotifyState_HitWindow>(Event.NotifyStateClass)
					|| Cast<UAnimNotifyState_GroundSlam>(Event.NotifyStateClass)
					|| Cast<UAnimNotify_WeaponProjectile>(Event.Notify) || (Burst && Burst->bMeleeSlot))
				{
					LastImpactTime = FMath::Max(LastImpactTime, Event.GetEndTriggerTime());
				}
			}
			if (PlantedController.IsValid() && LastImpactTime > 0.f)
			{
				GetWorld()->GetTimerManager().SetTimer(SwingRecoveryTimer, this,
					&AWeaponBase::CheckSwingRecovery, 0.01f, true);
			}
		}
		if (FAnimMontageInstance* Instance = Anim->GetActiveInstanceForMontage(CurrentMeleeMontage.Get()); Instance && !bPaladinSmash && !PlantedSwings.Contains(MeleeComboIndex + 1))
		{
			// Scope root motion suppression to this swing. Dash montages keep their own root motion.
			Instance->PushDisableRootMotion();
		}
	}
	if (!CurrentMeleeMontage.IsValid())
	{
		bMeleeBusy = false; // nothing played (missing montage): don't lock melee
	}

	NotifySkillsOfAttack(true);
}

void AWeaponBase::StartQueuedSwingNextTick(bool bContinueCombo)
{
	// Starting a montage from inside an animation event is safer one frame later.
	if (UWorld* World = GetWorld())
	{
		TWeakObjectPtr<AWeaponBase> WeakThis(this);
		QueuedSwingTimer = World->GetTimerManager().SetTimerForNextTick([WeakThis, bContinueCombo]()
		{
			if (AWeaponBase* Weapon = WeakThis.Get())
			{
				Weapon->StartSwing(bContinueCombo);
			}
		});
	}
}

void AWeaponBase::OpenComboWindow()
{
	if (!bMeleeBusy)
	{
		return;
	}
	bComboWindowOpen = true;
	bWindowSeenThisSwing = true;

	if (bSwingQueued)
	{
		bSwingQueued = false;
		StartQueuedSwingNextTick(true);
	}
}

void AWeaponBase::CloseComboWindow()
{
	bComboWindowOpen = false;
}

void AWeaponBase::HandleMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	// The shot's montage ended before its Release Shot notify.
	if (bShotPending && !bShotReachedRelease && Montage && Montage == PendingShotMontage.Get())
	{
		if (bInterrupted)
		{
			CancelPendingShot();
		}
		else
		{
			ReleaseShotNow(); // the notify sits in the blend out: don't lose the shot
		}
	}

	if (bStartingSwing || !Montage || Montage != CurrentMeleeMontage.Get())
	{
		return;
	}

	EndWeaponTrail(); // safety: the swing ended / was cut off before its Weapon Trail notify closed

	ReleasePlantedSwing();
	const bool bWasQueued = bSwingQueued;
	const bool bHadWindow = bWindowSeenThisSwing;
	bMeleeBusy = false;
	bComboWindowOpen = false;
	bSwingQueued = false;
	CurrentMeleeMontage.Reset();

	// Cut off by something else (stagger, dash, another montage): the combo resets.
	if (bInterrupted)
	{
		MeleeComboIndex = 0;
		return;
	}

	// Swing finished with a click waiting: no window on this montage = treat the end as the window
	// (continue the combo); window existed but was missed = start over at swing 1.
	if (bWasQueued)
	{
		StartQueuedSwingNextTick(!bHadWindow);
	}
}

// ----------------------------------------------------------------------
// Damage
// ----------------------------------------------------------------------

float AWeaponBase::ComputeHitDamage(float BaseDamage, float SlotCritRate, float SlotCritDamage, bool& bIsCritical)
{
	bIsCritical = false;

	// The weapon manager spawns weapons with Owner = the character, so Get Owner is the character.
	const AActor* OwnerActor = GetOwner();
	const UStatsManagerComponent* Stats = OwnerActor ? OwnerActor->FindComponentByClass<UStatsManagerComponent>() : nullptr;

	if (!Stats)
	{
		UE_LOG(LogWeaponBase, Warning, TEXT("ComputeHitDamage: %s has no owner with a StatsManagerComponent."), *GetNameSafe(this));
		return BaseDamage;
	}

	// Attack Damage stat: a multiplier (base 1.0). Same rule as skills, so weapons and skills scale together.
	float AttackDamageStat = 1.f;
	Stats->GetStatTotal(ECharacterStatType::AttackDamage, AttackDamageStat);

	// Damage variance (Project Settings > Game > Balance): e.g. 0.9 - 1.1, rolled once per hit, before the crit.
	const float VarianceRoll = UWeaponBalanceLibrary::RollDamageVariance();
	const float ScaledDamage = BaseDamage * AttackDamageStat * VarianceRoll;

	// Crit chance: class stat + weapon slot bonus (fractions, 0.1 = 10%).
	float CritRateStat = 0.f;
	Stats->GetStatTotal(ECharacterStatType::CriticalRate, CritRateStat);
	const float CritChance = FMath::Clamp(CritRateStat + SlotCritRate, 0.f, 1.f);
	bIsCritical = FMath::FRand() < CritChance;

	// Ambush: the first weapon hit out of stealth (Veil Step) is always a crit. Used up by this hit.
	USkillComponent* Skills = OwnerActor->FindComponentByClass<USkillComponent>();
	if (Skills && Skills->ConsumeAmbushCrit())
	{
		bIsCritical = true;
		if (PathfinderDamageDebug::IsEnabled())
		{
			PathfinderDamageDebug::Print(FString::Printf(TEXT("[Weapon] %s: AMBUSH (guaranteed crit from stealth)"), *GetNameSafe(this)));
		}
	}

	if (!bIsCritical)
	{
		if (PathfinderDamageDebug::IsEnabled())
		{
			PathfinderDamageDebug::Print(FString::Printf(TEXT("[Weapon] %s: base %.1f x attack %.2f x roll %.2f = %.1f (no crit, chance %.0f%%)"),
				*GetNameSafe(this), BaseDamage, AttackDamageStat, VarianceRoll, ScaledDamage, CritChance * 100.f));
		}
		return ScaledDamage;
	}

	// Crit multiplier: class stat (base 1.5) + weapon slot bonus.
	float CritDamageStat = 0.f;
	Stats->GetStatTotal(ECharacterStatType::CriticalDamage, CritDamageStat);
	const float CritMultiplier = CritDamageStat + SlotCritDamage;

	if (PathfinderDamageDebug::IsEnabled())
	{
		PathfinderDamageDebug::Print(FString::Printf(TEXT("[Weapon] %s: base %.1f x attack %.2f x roll %.2f = %.1f, CRIT x%.2f = %.1f"),
			*GetNameSafe(this), BaseDamage, AttackDamageStat, VarianceRoll, ScaledDamage, CritMultiplier, ScaledDamage * CritMultiplier));
	}
	return ScaledDamage * CritMultiplier;
}

// ----------------------------------------------------------------------
// Hits (shared by the melee trace, hitscan and projectiles)
// ----------------------------------------------------------------------

USkillComponent* AWeaponBase::GetOwnerSkills() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor ? OwnerActor->FindComponentByClass<USkillComponent>() : nullptr;
}

bool AWeaponBase::AreAttacksBlocked() const
{
	const USkillComponent* Skills = GetOwnerSkills();
	return Skills && Skills->AreWeaponAttacksBlocked();
}

float AWeaponBase::GetMeleeRangeMultiplier() const
{
	const USkillComponent* Skills = GetOwnerSkills();
	return Skills ? FMath::Max(0.1f, Skills->GetWeaponEmpowerment().MeleeRangeMultiplier) : 1.f;
}

bool AWeaponBase::ApplyWeaponHit(AActor* Target, bool bMelee, float& FinalDamage, bool& bIsCritical, float DamageMultiplier,
	float KnockbackMultiplier)
{
	FinalDamage = 0.f;
	bIsCritical = false;

	UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
	if (!Health || Health->IsDead())
	{
		return false;
	}

	const FAttackSlot& Slot = bMelee ? MeleeSlotData : RangedSlotData;
	float BaseDamage = GetSlotDamage(bMelee) * (bMelee ? MeleeCryScale : RangedCryScale) * FMath::Max(0.f, DamageMultiplier);
	if (!bMelee)
	{
		if (const USkillComponent* Skills = GetOwnerSkills())
		{
			BaseDamage *= Skills->GetWeaponEmpowerment().RangedDamageMultiplier;
		}
	}

	FDamageInfo Info;
	Info.Amount = ComputeHitDamage(BaseDamage, Slot.CritRate, Slot.CritDamageModifier, bIsCritical);
	Info.bIsCritical = bIsCritical;
	Info.DamageResponse = EDamageResponse::DefaultReaction;
	Info.PoiseDamage = Slot.StaggerPower;
	Info.HitstopDuration = GetImpactPause(bMelee, Slot.Hitstop);
	Info.bHitstopInstigator = true;
	Info.Source = bMelee ? EHitSource::WeaponMelee : EHitSource::WeaponRanged;
	Info.bBlockableShot = !bMelee && Slot.Delivery == EAttackDelivery::Hitscan;
	Info.Instigator = GetOwner();
	Info.AttackGroup = GetAttackGroup(bMelee);

	if (!Health->TakeDamage(Info, FinalDamage))
	{
		return false;
	}

	// The slot's hit sound + effect, on the side of the enemy facing the attacker
	// (melee and hitscan don't carry the exact trace point here, so use the edge of its collision).
	FVector ImpactLocation = Target->GetActorLocation();
	FVector ToAttacker = FVector::ZeroVector;
	if (const AActor* Attacker = GetOwner())
	{
		ToAttacker = (Attacker->GetActorLocation() - ImpactLocation).GetSafeNormal2D();
		float Radius = 0.f;
		float HalfHeight = 0.f;
		Target->GetSimpleCollisionCylinder(Radius, HalfHeight);
		ImpactLocation += ToAttacker * Radius * 0.8f;
	}
	PlayImpactSound(this, Slot, bIsCritical, ImpactLocation);
	PlayImpactFX(this, Slot, bIsCritical, ImpactLocation, ToAttacker);

	// The slot's knockback, pushed away from the attacker (elites / bosses resist on their own).
	const float Knockback = Slot.Knockback * FMath::Max(0.f, KnockbackMultiplier);
	if (Knockback > 0.f && !Health->IsDead())
	{
		if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target))
		{
			const AActor* OwnerActor = GetOwner();
			FVector Away = OwnerActor ? (Target->GetActorLocation() - OwnerActor->GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
			if (Away.IsNearlyZero())
			{
				Away = GetActorForwardVector().GetSafeNormal2D();
			}
			Status->ApplyKnockback(Target->GetActorLocation() - Away * 100.f, Knockback, Knockback * 0.25f);
		}
	}

	HandleHitLanded(Target, FinalDamage, bIsCritical, bMelee);
	return true;
}

void AWeaponBase::HandleHitLanded(AActor* Target, float FinalDamage, bool bIsCritical, bool bMelee)
{
	if (!Target)
	{
		return;
	}

	if (USkillComponent* Skills = GetOwnerSkills())
	{
		// On-hit Armor Break from skills (Enlightenment): standard strength, refreshed by every hit.
		const FWeaponEmpowerment Empowerment = Skills->GetWeaponEmpowerment();
		if (Empowerment.bArmorBreakOnHit && Empowerment.ArmorBreakDuration > 0.f)
		{
			if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target))
			{
				Status->ApplyArmorBreak(OnHitArmorBreakSource, Empowerment.ArmorBreakDuration);
			}
		}

		// On Weapon Hit, and On Weapon Kill if this hit killed it (Monk dash reset).
		Skills->NotifyWeaponHit(Target, FinalDamage, bIsCritical, bMelee);
	}

	// Barrier Per Hit (Paladin's Radiant Strike): a temporary shield for the attacker, per enemy hit.
	const FAttackSlot& HitSlot = bMelee ? MeleeSlotData : RangedSlotData;
	if (HitSlot.BarrierPerHit > 0.f)
	{
		if (UHealthComponent* OwnerHealth = UHealthComponent::FindHealthComponent(GetOwner()))
		{
			OwnerHealth->AddBarrier(OwnerHealth->GetMaxHealth() * HitSlot.BarrierPerHit);
		}
	}

	OnWeaponHitLanded(Target, FinalDamage, bIsCritical, bMelee);
}

// ----------------------------------------------------------------------
// Melee magnetism (soft lock)
// ----------------------------------------------------------------------

AActor* AWeaponBase::FindMeleeMagnetismTarget() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	UWorld* World = GetWorld();
	if (!Character || !World || MagnetismRange <= 0.f)
	{
		return nullptr;
	}

	// The cone points where the player steers; standing still, where the camera looks (the crosshair).
	FVector AimDir = Character->GetLastMovementInputVector().GetSafeNormal2D();
	if (AimDir.IsNearlyZero())
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		Character->GetActorEyesViewPoint(ViewLocation, ViewRotation);
		if (const APlayerController* PC = Cast<APlayerController>(Character->GetController()))
		{
			PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		}
		AimDir = ViewRotation.Vector().GetSafeNormal2D();
	}
	if (AimDir.IsNearlyZero())
	{
		AimDir = Character->GetActorForwardVector().GetSafeNormal2D();
	}

	const FVector Origin = Character->GetActorLocation();
	FCollisionObjectQueryParams Pawns(ECC_Pawn);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MeleeMagnetism), false);
	Params.AddIgnoredActor(Character);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, Pawns, FCollisionShape::MakeSphere(MagnetismRange), Params);

	const float CosCone = FMath::Cos(FMath::DegreesToRadians(MagnetismConeAngle));
	AActor* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	TSet<AActor*> Checked;

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!Candidate || Checked.Contains(Candidate))
		{
			continue;
		}
		Checked.Add(Candidate);

		// Living enemies only (never the player or allies controlled by a player).
		if (const APawn* Pawn = Cast<APawn>(Candidate); Pawn && Pawn->IsPlayerControlled())
		{
			continue;
		}
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Candidate);
		if (!Health || Health->IsDead())
		{
			continue;
		}

		const FVector ToTarget = (Candidate->GetActorLocation() - Origin);
		const float Distance = ToTarget.Size2D();
		const FVector Dir = ToTarget.GetSafeNormal2D();
		const float Dot = Dir.IsNearlyZero() ? 1.f : FVector::DotProduct(AimDir, Dir);
		if (Distance > MagnetismRange || Dot < CosCone)
		{
			continue;
		}

		// Not through walls.
		FHitResult WallHit;
		FCollisionQueryParams LosParams(SCENE_QUERY_STAT(MeleeMagnetismLOS), false);
		LosParams.AddIgnoredActor(Character);
		LosParams.AddIgnoredActor(Candidate);
		if (World->LineTraceSingleByObjectType(WallHit, Origin, Candidate->GetActorLocation(), FCollisionObjectQueryParams(ECC_WorldStatic), LosParams))
		{
			continue;
		}

		// Closer and more centered wins (angle counts as much as distance).
		const float AngleFraction = (1.f - Dot) / FMath::Max(1.f - CosCone, KINDA_SMALL_NUMBER);
		const float Score = Distance / MagnetismRange + AngleFraction;
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}
	return Best;
}

void AWeaponBase::ApplyMeleeMagnetism()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Character || !Movement)
	{
		return;
	}
	AActor* Target = bEnableMeleeMagnetism ? FindMeleeMagnetismTarget() : nullptr;
	if (!Target)
	{
		// Nothing to lock onto: swing where the camera looks (replaces the Set Actor Rotation the input graph did).
		if (bFaceCameraWithoutTarget)
		{
			Character->SetActorRotation(FRotator(0.f, Character->GetControlRotation().Yaw, 0.f));
		}
		return;
	}

	const FVector Origin = Character->GetActorLocation();
	const FVector ToTarget = Target->GetActorLocation() - Origin;
	const FVector Dir = ToTarget.GetSafeNormal2D();
	if (Dir.IsNearlyZero())
	{
		return;
	}

	// Face the target right away.
	Character->SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));

	// Don't let Orient Rotation To Movement turn us away again during the lunge.
	if (Movement->bOrientRotationToMovement && !bLungeDisabledOrient)
	{
		Movement->bOrientRotationToMovement = false;
		bLungeDisabledOrient = true;
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(LungeOrientTimer, this, &AWeaponBase::RestoreOrientAfterLunge,
			FMath::Max(LungeDuration, 0.05f), false);
	}

	// Lunge: stop Lunge Stop Gap short of the target's collision edge, never farther than Max Lunge Distance.
	float MyRadius = 0.f;
	float MyHalfHeight = 0.f;
	Character->GetSimpleCollisionCylinder(MyRadius, MyHalfHeight);
	float TargetRadius = 0.f;
	float TargetHalfHeight = 0.f;
	Target->GetSimpleCollisionCylinder(TargetRadius, TargetHalfHeight);

	const float StopDistance = MyRadius + TargetRadius + LungeStopGap;
	const float LungeLength = FMath::Min(ToTarget.Size2D() - StopDistance, MaxLungeDistance);

	if (bDebugMeleeMagnetism)
	{
		DrawDebugSphere(GetWorld(), Target->GetActorLocation(), TargetRadius + 10.f, 12, FColor::Yellow, false, 2.f);
		DrawDebugLine(GetWorld(), Origin, Origin + Dir * FMath::Max(LungeLength, 0.f), FColor::Cyan, false, 2.f, 0, 3.f);
	}

	if (LungeLength <= 5.f || Movement->IsFalling())
	{
		return; // already close enough (or in the air): just turn
	}

	// Move along the path ourselves (eased, capsule sweep each frame): stops at walls and at the enemy, and works
	// whatever the attack montage does with root motion or movement.
	if (UWorld* World = GetWorld())
	{
		StopLunge();
		Movement->StopMovementImmediately(); // no leftover run speed carrying us past the target
		LungeStart = Origin;
		LungeEnd = Origin + Dir * LungeLength;
		LungeStartTime = World->GetTimeSeconds();
		World->GetTimerManager().SetTimer(LungeTickTimer, this, &AWeaponBase::TickLunge, 0.008f, true);
	}
}

void AWeaponBase::TickLunge()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	const UWorld* World = GetWorld();
	if (!Character || !World || LungeDuration <= 0.f)
	{
		StopLunge();
		return;
	}

	const FVector Steering = Character->GetLastMovementInputVector();
	if (!PlantedController.IsValid() && Steering.SizeSquared2D() > 0.16f
		&& FVector::DotProduct(Steering.GetSafeNormal2D(), (LungeEnd - LungeStart).GetSafeNormal2D()) < 0.5f)
	{
		StopLunge();
		RestoreOrientAfterLunge();
		Character->SetActorRotation(FRotator(0.f, Steering.Rotation().Yaw, 0.f));
		return;
	}
	const float Alpha = FMath::Clamp(static_cast<float>((World->GetTimeSeconds() - LungeStartTime) / LungeDuration), 0.f, 1.f);
	const float Eased = 1.f - FMath::Square(1.f - Alpha); // fast start, soft stop
	FVector Desired = FMath::Lerp(LungeStart, LungeEnd, Eased);
	Desired.Z = Character->GetActorLocation().Z; // keep the current height (floor / slopes)

	FHitResult Hit;
	Character->SetActorLocation(Desired, /*bSweep*/ true, &Hit);
	if (Hit.bBlockingHit || Alpha >= 1.f)
	{
		StopLunge();
	}
}

void AWeaponBase::StopLunge()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LungeTickTimer);
	}
}

void AWeaponBase::RestoreOrientAfterLunge()
{
	if (!bLungeDisabledOrient)
	{
		return;
	}
	bLungeDisabledOrient = false;
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->bOrientRotationToMovement = true;
		}
	}
}

FVector AWeaponBase::GetMuzzleLocation() const
{
	return GetSlotMuzzleLocation(/*bMelee*/ false);
}

FVector AWeaponBase::GetSlotMuzzleLocation(bool bMelee) const
{
	if (!bMelee && ShotHand == EWeaponHand::BothHands)
	{
		return (GetHandMuzzleLocation(false, false) + GetHandMuzzleLocation(false, true)) * 0.5f;
	}
	return GetHandMuzzleLocation(bMelee, !bMelee && ShotHand == EWeaponHand::OffHand);
}

FVector AWeaponBase::GetHandMuzzleLocation(bool bMelee, bool bOffHand) const
{
	if (!bMelee && HoverWeapons)
	{
		return HoverWeapons->GetNextLocation(); // the one that leaves next
	}
	static const FName MuzzleSocket(TEXT("Muzzle"));
	const USceneComponent* OffHandMesh = bMelee ? MeleeOffHandMesh.Get() : RangedOffHandMesh.Get();
	const USceneComponent* MainMesh = bMelee ? MeleeMesh.Get() : RangedMesh.Get();
	// A weapon with no off-hand mesh (staff, bow) shoots from its one mesh, whichever hand is picked.
	if (const USceneComponent* SlotMesh = bOffHand && OffHandMesh ? OffHandMesh : MainMesh)
	{
		return SlotMesh->DoesSocketExist(MuzzleSocket) ? SlotMesh->GetSocketLocation(MuzzleSocket) : SlotMesh->GetComponentLocation();
	}

	// No mesh for this slot (e.g. the Assassin's thrown knife only exists as the projectile): leave from the hand.
	// Off hand: the slot's Off Hand Draw Socket, else the left fist.
	const FName OffHandSocket = bMelee ? MeleeOffHandDrawSocket : RangedOffHandDrawSocket;
	const FName HandSocket = bOffHand ? (OffHandSocket.IsNone() ? LeftFistStartSocket : OffHandSocket)
		: (bMelee ? MeleeDrawSocket : RangedDrawSocket);
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (const USkeletalMeshComponent* Body = Character->GetMesh(); Body && !HandSocket.IsNone() && Body->DoesSocketExist(HandSocket))
		{
			return Body->GetSocketLocation(HandSocket);
		}
	}
	return GetActorLocation();
}

AActor* AWeaponBase::HitscanTraceAndDamage()
{
	UWorld* World = GetWorld();
	AActor* OwnerActor = GetOwner();
	if (!World || !OwnerActor)
	{
		return nullptr;
	}

	// 1) What the crosshair points at. 2) A straight shot there from the chest, so cover the camera can see past stops it.
	const float Range = RangedSlotData.TraceRange > 0.f ? RangedSlotData.TraceRange : 10000.f;
	const FVector AimPoint = FindCrosshairAimPoint(OwnerActor, Range);
	const FVector Origin = GetShotOrigin(OwnerActor);
	FVector AimStart;
	FVector ViewDirection;
	GetAimRay(OwnerActor, AimStart, ViewDirection);
	FVector Direction = (AimPoint - Origin).GetSafeNormal();
	if (Direction.IsNearlyZero() || FVector::DotProduct(Direction, ViewDirection) < 0.f)
	{
		Direction = ViewDirection; // aiming at something right against the character
	}

	// A little past the aim point: it lies exactly on the surface, and the shot has to reach into it.
	const FVector TraceEnd = Origin + Direction * (FVector::Dist(Origin, AimPoint) + 30.f);
	FHitResult Hit;
	AActor* HitActor = nullptr;
	const bool bHit = TraceShot(OwnerActor, Origin, TraceEnd, /*bSkipStartOverlaps*/ false, Hit, HitActor);

	// The tracer leaves from the gun and ends where the shot landed (or flies out to full range on a miss).
	PlayTracerFX(GetMuzzleLocation(), bHit ? FVector(Hit.ImpactPoint) : TraceEnd);

	if (!HitActor)
	{
		return nullptr;
	}

	// The shared hit path: damage, crit, knockback, impact sound / FX, poise, on-hit effects.
	float FinalDamage = 0.f;
	bool bIsCritical = false;
	return ApplyWeaponHit(HitActor, /*bMelee*/ false, FinalDamage, bIsCritical) ? HitActor : nullptr;
}

void AWeaponBase::PlayMuzzleFX()
{
	UNiagaraSystem* System = RangedSlotData.MuzzleFX.Get();
	USceneComponent* Gun = ShotHand == EWeaponHand::OffHand && RangedOffHandMesh ? RangedOffHandMesh.Get() : RangedMesh.Get();
	if (!System || !Gun)
	{
		return;
	}
	static const FName MuzzleSocket(TEXT("Muzzle"));
	const FName Socket = Gun->DoesSocketExist(MuzzleSocket) ? MuzzleSocket : NAME_None;
	// Attached, so the flash stays on the gun while it moves; pooled because it plays every shot.
	ApplyFXColor(UNiagaraFunctionLibrary::SpawnSystemAttached(System, Gun, Socket, RangedSlotData.MuzzleOffset, FRotator::ZeroRotator,
		EAttachLocation::KeepRelativeOffset, /*bAutoDestroy*/ true, /*bAutoActivate*/ true, ENCPoolMethod::AutoRelease), RangedSlotData);
}

void AWeaponBase::ApplyFXColor(UNiagaraComponent* Effect, const FAttackSlot& Slot)
{
	static const FName ColorParameter(TEXT("Color"));
	if (Effect && Slot.FXColor.A > 0.f)
	{
		Effect->SetVariableLinearColor(ColorParameter, Slot.FXColor);
	}
}

void AWeaponBase::UpdateAuras()
{
	/** One place an aura belongs right now. */
	struct FAuraSpot
	{
		USceneComponent* Parent = nullptr;
		FName Socket;
		UNiagaraSystem* System = nullptr;
		const FAttackSlot* Slot = nullptr;
	};
	TArray<FAuraSpot, TInlineAllocator<4>> Spots;

	auto AddMesh = [&Spots](USceneComponent* Mesh, const FAttackSlot& Slot)
	{
		// Get(), not LoadSynchronous(): preloaded on equip.
		UNiagaraSystem* System = Slot.AuraFX.Get();
		const UStaticMeshComponent* StaticMesh = Cast<UStaticMeshComponent>(Mesh);
		if (System && StaticMesh && StaticMesh->GetStaticMesh() && StaticMesh->IsVisible())
		{
			Spots.Add({ Mesh, NAME_None, System, &Slot });
		}
	};

	if (RangedMesh && RangedMesh == MeleeMesh)
	{
		// One weapon for both slots (staff, book): one aura, the melee slot's wins, ranged as fallback.
		if (bRangedSlotOut || bMeleeSlotOut)
		{
			const FAttackSlot& AuraSlot = MeleeSlotData.AuraFX.IsNull() ? RangedSlotData : MeleeSlotData;
			AddMesh(MeleeMesh, AuraSlot);
			if (MeleeOffHandMesh && MeleeOffHandMesh == RangedOffHandMesh)
			{
				AddMesh(MeleeOffHandMesh, AuraSlot); // one per hand (chakrams)
			}
		}
	}
	else
	{
		if (bRangedSlotOut)
		{
			AddMesh(RangedMesh, RangedSlotData);
			AddMesh(RangedOffHandMesh, RangedSlotData);
		}
		if (bMeleeSlotOut)
		{
			AddMesh(MeleeMesh, MeleeSlotData);
			AddMesh(MeleeOffHandMesh, MeleeSlotData);
		}
	}

	// Floating behind the character: one aura each. The ones that were thrown are hidden, so they have none.
	if (HoverWeapons && bRangedSlotOut)
	{
		for (UStaticMeshComponent* Floating : HoverWeapons->GetMeshes())
		{
			AddMesh(Floating, RangedSlotData);
		}
	}

	// Fists: no weapon mesh, so both hands burn while she fights (with either slot).
	if (bUnarmedMelee && (bRangedSlotOut || bMeleeSlotOut))
	{
		USkeletalMeshComponent* Body = GetOwnerBody();
		if (UNiagaraSystem* System = MeleeSlotData.AuraFX.Get(); System && Body)
		{
			for (const FName Socket : { RightFistEndSocket, LeftFistEndSocket })
			{
				if (Body->DoesSocketExist(Socket))
				{
					Spots.Add({ Body, Socket, System, &MeleeSlotData });
				}
			}
		}
	}

	// Keep the auras that are already right (this runs on every attack), fade out the others.
	for (int32 Index = ActiveAuras.Num() - 1; Index >= 0; --Index)
	{
		UNiagaraComponent* Aura = ActiveAuras[Index];
		const int32 Match = IsValid(Aura) && Aura->IsActive() ? Spots.IndexOfByPredicate([Aura](const FAuraSpot& Spot)
		{
			return Aura->GetAttachParent() == Spot.Parent && Aura->GetAttachSocketName() == Spot.Socket && Aura->GetAsset() == Spot.System;
		}) : INDEX_NONE;
		if (Match != INDEX_NONE)
		{
			ApplyFXColor(Aura, *Spots[Match].Slot);
			Spots.RemoveAt(Match);
			continue;
		}
		if (IsValid(Aura))
		{
			Aura->Deactivate(); // the last wisps fade out, then it destroys itself (auto destroy)
		}
		ActiveAuras.RemoveAt(Index);
	}

	for (const FAuraSpot& Spot : Spots)
	{
		// Not pooled: we keep a pointer to it until the weapon is put away.
		if (UNiagaraComponent* Aura = UNiagaraFunctionLibrary::SpawnSystemAttached(Spot.System, Spot.Parent, Spot.Socket, FVector::ZeroVector,
			FRotator::ZeroRotator, EAttachLocation::SnapToTarget, /*bAutoDestroy*/ true, /*bAutoActivate*/ true, ENCPoolMethod::None))
		{
			ApplyFXColor(Aura, *Spot.Slot);
			ActiveAuras.Add(Aura);
		}
	}
}

void AWeaponBase::StopAuras()
{
	for (const TObjectPtr<UNiagaraComponent>& Aura : ActiveAuras)
	{
		if (IsValid(Aura))
		{
			Aura->Deactivate();
		}
	}
	ActiveAuras.Reset();
}

void AWeaponBase::BeginWeaponTrail(EWeaponHand Hand)
{
	EndWeaponTrail();

	UNiagaraSystem* System = MeleeSlotData.TrailFX.Get();
	if (!System)
	{
		return;
	}

	auto StartTrailOn = [this, System](USceneComponent* Blade)
	{
		if (!Blade)
		{
			return;
		}
		static const FName TrailSocket(TEXT("TrailSocket"));
		static const FName TipSocket(TEXT("BladeTipSocket"));
		const FName Socket = Blade->DoesSocketExist(TrailSocket) ? TrailSocket
			: (Blade->DoesSocketExist(TipSocket) ? TipSocket : NAME_None);

		// Blade trails (NS_Astral_Trail) hang along the effect's +Y, from the tip back toward the hand, "BladeLength" cm wide.
		// Measured here, so the same effect fits a dagger and a greatsword. The limit keeps long handles (scythe) out of it.
		static const FName HiltSocket(TEXT("HiltSocket"));
		static const FName BladeLengthParameter(TEXT("BladeLength"));
		constexpr float MaxTrailLength = 130.f;
		float BladeLength = 0.f;
		FRotator TrailRotation = FRotator::ZeroRotator;
		if (!Socket.IsNone() && Blade->DoesSocketExist(HiltSocket))
		{
			const FTransform TipTransform = Blade->GetSocketTransform(Socket);
			const FVector HiltToTip = TipTransform.GetLocation() - Blade->GetSocketLocation(HiltSocket);
			if (HiltToTip.SizeSquared() > 1.f)
			{
				BladeLength = FMath::Min(static_cast<float>(HiltToTip.Size()), MaxTrailLength);
				TrailRotation = FRotationMatrix::MakeFromY(TipTransform.InverseTransformVectorNoScale(HiltToTip)).Rotator();
			}
		}

		// Not pooled: we keep a pointer to it until the swing ends, and a pooled component could be handed to
		// someone else if it finished on its own first.
		if (UNiagaraComponent* Trail = UNiagaraFunctionLibrary::SpawnSystemAttached(System, Blade, Socket, FVector::ZeroVector, TrailRotation,
			EAttachLocation::KeepRelativeOffset, /*bAutoDestroy*/ true, /*bAutoActivate*/ true, ENCPoolMethod::None))
		{
			ApplyFXColor(Trail, MeleeSlotData);
			if (BladeLength > 0.f)
			{
				Trail->SetVariableFloat(BladeLengthParameter, BladeLength);
			}
			if (!FMath::IsNearlyEqual(MeleeWeaponSize, 1.f))
			{
				// Weapon Size: Blade Length is already measured on the bigger weapon, so the effect must not grow with it a second time.
				Trail->SetUsingAbsoluteScale(true);
				Trail->SetWorldScale3D(FVector::OneVector);
			}
			ActiveTrails.Add(Trail);
		}
	};

	// Fists and kicks: trail on a bone / socket of the character's skeleton.
	USkeletalMeshComponent* Body = GetOwnerBody();
	auto StartTrailOnBody = [this, System, Body](FName Socket)
	{
		if (Body && Body->DoesSocketExist(Socket))
		{
			if (UNiagaraComponent* Trail = UNiagaraFunctionLibrary::SpawnSystemAttached(System, Body, Socket, FVector::ZeroVector, FRotator::ZeroRotator,
				EAttachLocation::SnapToTarget, /*bAutoDestroy*/ true, /*bAutoActivate*/ true, ENCPoolMethod::None))
			{
				ApplyFXColor(Trail, MeleeSlotData);
				ActiveTrails.Add(Trail);
			}
		}
	};

	// Kicks: on the toes, whatever the weapon.
	if (Hand == EWeaponHand::RightFoot || Hand == EWeaponHand::LeftFoot)
	{
		StartTrailOnBody(Hand == EWeaponHand::LeftFoot ? LeftLegEndSocket : RightLegEndSocket);
		return;
	}

	// Fists: on the knuckles (fist End socket).
	if (bUnarmedMelee)
	{
		if (Hand != EWeaponHand::OffHand)
		{
			StartTrailOnBody(RightFistEndSocket);
		}
		if (Hand != EWeaponHand::MainHand)
		{
			StartTrailOnBody(LeftFistEndSocket);
		}
		return;
	}

	if (Hand != EWeaponHand::OffHand)
	{
		StartTrailOn(MeleeMesh.Get());
	}
	if (Hand != EWeaponHand::MainHand)
	{
		StartTrailOn(MeleeOffHandMesh.Get());
	}
}

void AWeaponBase::EndWeaponTrail()
{
	for (const TObjectPtr<UNiagaraComponent>& Trail : ActiveTrails)
	{
		if (Trail)
		{
			// Deactivate (not destroy) so the ribbon already drawn fades out; it destroys itself when done.
			Trail->Deactivate();
		}
	}
	ActiveTrails.Reset();
}

void AWeaponBase::PlayTracerFX(FVector Start, FVector End)
{
	UNiagaraSystem* System = RangedSlotData.TracerFX.Get();
	if (!System)
	{
		return;
	}
	const FVector Delta = End - Start;
	const FRotator Rotation = Delta.IsNearlyZero() ? GetActorRotation() : Delta.Rotation();
	if (UNiagaraComponent* Tracer = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, System, Start, Rotation, FVector(1.f),
		/*bAutoDestroy*/ true, /*bAutoActivate*/ true, ENCPoolMethod::AutoRelease))
	{
		ApplyFXColor(Tracer, RangedSlotData);
		Tracer->SetVariableVec3(TEXT("BeamEnd"), End); // beam effects read User.BeamEnd; streak effects just use the rotation
	}
}

void AWeaponBase::PlayImpactFX(const UObject* WorldContextObject, const FAttackSlot& Slot, bool bIsCritical, const FVector& Location, const FVector& FacingDirection)
{
	// Get(), not LoadSynchronous(): preloaded on equip, so a hit never causes a loading hitch.
	UNiagaraSystem* System = bIsCritical ? Slot.CriticalImpactFX.Get() : nullptr;
	const bool bUseWeaponColor = System != nullptr; // only crits take the weapon's color, normal hits stay white
	if (!System)
	{
		System = Slot.ImpactFX.Get();
	}
	if (!System || !WorldContextObject)
	{
		return;
	}

	const FRotator Rotation = FacingDirection.IsNearlyZero() ? FRotator::ZeroRotator : FacingDirection.Rotation();
	// AutoRelease = taken from Niagara's component pool and handed back when it finishes (cheap for frequent hits).
	UNiagaraComponent* Impact = UNiagaraFunctionLibrary::SpawnSystemAtLocation(WorldContextObject, System, Location, Rotation,
		FVector(Slot.ImpactFXScale), /*bAutoDestroy*/ true, /*bAutoActivate*/ true, ENCPoolMethod::AutoRelease);
	if (bUseWeaponColor)
	{
		ApplyFXColor(Impact, Slot);
	}
}

void AWeaponBase::PlayImpactSound(const UObject* WorldContextObject, const FAttackSlot& Slot, bool bIsCritical, const FVector& Location)
{
	// Get(), not LoadSynchronous(): the weapon preloads these on equip, so a hit never causes a loading hitch.
	USoundBase* Sound = bIsCritical ? Slot.CriticalImpactSound.Get() : nullptr;
	if (!Sound)
	{
		Sound = Slot.ImpactSound.Get();
	}
	if (Sound && WorldContextObject)
	{
		UGameplayStatics::PlaySoundAtLocation(WorldContextObject, Sound, Location);
	}
}

AActor* AWeaponBase::FindStrikeTarget(float Range) const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	UWorld* World = GetWorld();
	if (!Character || !World)
	{
		return nullptr;
	}

	FVector ViewLocation = Character->GetActorLocation();
	FRotator ViewRotation = Character->GetControlRotation();
	if (const APlayerController* PC = Cast<APlayerController>(Character->GetController()))
	{
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	const FVector ViewDirection = ViewRotation.Vector();
	const FVector Origin = Character->GetActorLocation();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(StrikeLockAngle));

	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponStrikeTarget), false);
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActor(Character);
	TArray<AActor*> Attached;
	Character->GetAttachedActors(Attached, true, true);
	Params.AddIgnoredActors(Attached);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Range), Params);

	// What the crosshair is on. The angle check below looks at the middle of an enemy, which can be far from the crosshair
	// when a big one stands close: aiming at its foot has to count too.
	FVector AimStart;
	FVector AimDirection;
	GetAimRay(Character, AimStart, AimDirection);
	FHitResult CrosshairHit;
	World->LineTraceSingleByObjectType(CrosshairHit, AimStart, AimStart + AimDirection * Range, FCollisionObjectQueryParams(ECC_Pawn), Params);
	const AActor* CrosshairActor = CrosshairHit.GetActor();

	AActor* Best = nullptr;
	float BestDot = MinDot;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (!Actor || Actor == Character)
		{
			continue;
		}
		if (const APawn* Pawn = Cast<APawn>(Actor); Pawn && Pawn->IsPlayerControlled())
		{
			continue;
		}
		const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Actor);
		if (!Health || Health->IsDead())
		{
			continue;
		}
		const bool bUnderCrosshair = Actor == CrosshairActor;
		const FVector AimedPart = bUnderCrosshair ? FVector(CrosshairHit.ImpactPoint) : Actor->GetActorLocation();
		const float Dot = bUnderCrosshair ? 1.f : FVector::DotProduct(ViewDirection, (AimedPart - ViewLocation).GetSafeNormal());
		if (Dot < BestDot)
		{
			continue;
		}
		// Must be visible from the Paladin (no striking enemies behind walls).
		FHitResult Block;
		FCollisionQueryParams SightParams(Params);
		SightParams.AddIgnoredActor(Actor);
		if (World->LineTraceSingleByChannel(Block, Origin, AimedPart, ECC_Visibility, SightParams))
		{
			continue;
		}
		BestDot = Dot;
		Best = Actor;
	}
	return Best;
}

void AWeaponBase::PerformStrike(bool bMelee)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const FAttackSlot& Slot = bMelee ? MeleeSlotData : RangedSlotData;
	const float Range = Slot.TraceRange > 0.f ? Slot.TraceRange : DefaultStrikeRange;
	const float Radius = FMath::Max(Slot.BurstRadius, 1.f);

	// Locked enemy: strike under its feet. Re-check now (the marker updates on a timer), so the strike always hits the
	// freshest lockable enemy. None left since the click: the enemy that click was for, or the spot where it was.
	AActor* Target = FindStrikeTarget(Range);
	SetStrikeTarget(Target);
	FVector Location;
	if (Target)
	{
		Location = Target->GetActorLocation();
	}
	else if (!bMelee && bHasStrikeShot)
	{
		const AActor* ShotTarget = StrikeShotTarget.Get();
		Location = ShotTarget ? ShotTarget->GetActorLocation() : StrikeShotLocation;
	}
	else
	{
		Location = GetCrosshairAimPoint(Range); // called without a left click (a Blueprint, a melee slot)
	}
	FHitResult Ground;
	FCollisionQueryParams GroundParams(SCENE_QUERY_STAT(WeaponStrikeGround), false);
	GroundParams.AddIgnoredActor(this);
	GroundParams.AddIgnoredActor(GetOwner());
	if (Target)
	{
		GroundParams.AddIgnoredActor(Target);
	}
	else if (const AActor* ShotTarget = StrikeShotTarget.Get())
	{
		GroundParams.AddIgnoredActor(ShotTarget);
	}
	if (World->LineTraceSingleByChannel(Ground, Location + FVector(0.f, 0.f, 50.f), Location - FVector(0.f, 0.f, 1000.f), ECC_Visibility, GroundParams))
	{
		Location = Ground.ImpactPoint;
	}

	OnStrikeTelegraph(Location, Radius, StrikeDelay, Target);

	if (StrikeDelay <= 0.f)
	{
		ResolveStrike(Location, bMelee);
		return;
	}
	// Its own timer per strike, so fast fire rates can have several in the air.
	FTimerHandle StrikeTimer;
	World->GetTimerManager().SetTimer(StrikeTimer, FTimerDelegate::CreateUObject(this, &AWeaponBase::ResolveStrike, Location, bMelee),
		StrikeDelay, false);
}

void AWeaponBase::UpdateStrikeTarget()
{
	// Only for weapons whose M1 is a Strike (Paladin), and optionally only while drawn.
	const bool bActive = RangedSlotData.Delivery == EAttackDelivery::Strike && (!bStrikeMarkerOnlyWhenDrawn || bIsDrawn);
	if (!bActive)
	{
		SetStrikeTarget(nullptr);
		return;
	}
	SetStrikeTarget(FindStrikeTarget(GetRangedStrikeRange()));
}

void AWeaponBase::SetStrikeTarget(AActor* NewTarget)
{
	AActor* OldTarget = CurrentStrikeTarget.Get();
	if (NewTarget == OldTarget)
	{
		return;
	}
	CurrentStrikeTarget = NewTarget;

	// Marker actor: spawned once, then moved between targets.
	if (StrikeTargetMarkerClass)
	{
		if (!IsValid(StrikeMarker) && NewTarget)
		{
			if (UWorld* World = GetWorld())
			{
				FActorSpawnParameters Params;
				Params.Owner = this;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				StrikeMarker = World->SpawnActor<AActor>(StrikeTargetMarkerClass, NewTarget->GetActorTransform(), Params);
				if (StrikeMarker)
				{
					StrikeMarker->SetActorEnableCollision(false);
				}
			}
		}
		if (IsValid(StrikeMarker))
		{
			if (NewTarget)
			{
				// Body center (actor root = capsule center), or the feet for a ground ring, plus the offset.
				FVector Spot = NewTarget->GetActorLocation();
				if (bStrikeMarkerAtFeet)
				{
					if (const ACharacter* TargetCharacter = Cast<ACharacter>(NewTarget))
					{
						if (const UCapsuleComponent* Capsule = TargetCharacter->GetCapsuleComponent())
						{
							Spot.Z -= Capsule->GetScaledCapsuleHalfHeight();
						}
					}
				}
				StrikeMarker->AttachToActor(NewTarget, FAttachmentTransformRules::KeepWorldTransform);
				StrikeMarker->SetActorLocationAndRotation(Spot + StrikeMarkerOffset, FRotator::ZeroRotator);
				StrikeMarker->SetActorHiddenInGame(false);
			}
			else
			{
				StrikeMarker->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
				StrikeMarker->SetActorHiddenInGame(true);
			}
		}
	}

	OnStrikeTargetChanged(NewTarget, OldTarget);
}

void AWeaponBase::ResolveStrike(FVector Location, bool bMelee)
{
	UWorld* World = GetWorld();
	AActor* OwnerActor = GetOwner();
	if (!World || !OwnerActor)
	{
		return;
	}
	const FAttackSlot& Slot = bMelee ? MeleeSlotData : RangedSlotData;
	const float Radius = FMath::Max(Slot.BurstRadius, 1.f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponStrike), false);
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActor(OwnerActor);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Location, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Radius), Params);

	TSet<AActor*> Done;
	int32 Hits = 0;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target || Target == OwnerActor || Done.Contains(Target))
		{
			continue;
		}
		Done.Add(Target);
		if (const APawn* TargetPawn = Cast<APawn>(Target); TargetPawn && TargetPawn->IsPlayerControlled())
		{
			continue;
		}
		float FinalDamage = 0.f;
		bool bCrit = false;
		if (ApplyWeaponHit(Target, bMelee, FinalDamage, bCrit))
		{
			++Hits;
		}
	}

	if (bDebugAreaBurst)
	{
		DrawDebugCircle(World, Location + FVector(0.f, 0.f, 5.f), Radius, 32, FColor::Yellow, false, 1.5f, 0, 3.f, FVector(1, 0, 0), FVector(0, 1, 0), false);
		DrawDebugLine(World, Location + FVector(0.f, 0.f, 1500.f), Location, FColor::Yellow, false, 0.5f, 0, 4.f);
	}

	OnStrike(Location, Radius, Hits);
}

int32 AWeaponBase::PerformAreaBurst(bool bMelee)
{
	UWorld* World = GetWorld();
	AActor* OwnerActor = GetOwner();
	if (!World || !OwnerActor)
	{
		return 0;
	}

	const FAttackSlot& Slot = bMelee ? MeleeSlotData : RangedSlotData;
	const float Radius = Slot.BurstRadius * (bMelee ? GetMeleeRangeMultiplier() : 1.f);
	if (Radius <= 0.f)
	{
		UE_LOG(LogWeaponBase, Warning, TEXT("%s: Weapon Burst fired but the %s slot's Burst Radius is 0."), *GetName(), bMelee ? TEXT("Melee") : TEXT("Ranged"));
		return 0;
	}

	// Cone in front of the character (melee magnetism has already turned it toward the target).
	const FVector Origin = OwnerActor->GetActorLocation();
	const FVector Forward = OwnerActor->GetActorForwardVector().GetSafeNormal2D();
	const bool bFullCircle = Slot.BurstAngle <= 0.f || Slot.BurstAngle >= 360.f;
	const float MinDot = bFullCircle ? -1.f : FMath::Cos(FMath::DegreesToRadians(Slot.BurstAngle * 0.5f));

	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponAreaBurst), false);
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActor(OwnerActor);
	TArray<AActor*> Attached;
	OwnerActor->GetAttachedActors(Attached, true, true);
	Params.AddIgnoredActors(Attached);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Radius), Params);

	TSet<AActor*> Done;
	int32 Hits = 0;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target || Target == OwnerActor || Done.Contains(Target))
		{
			continue;
		}
		Done.Add(Target);
		if (const APawn* TargetPawn = Cast<APawn>(Target); TargetPawn && TargetPawn->IsPlayerControlled())
		{
			continue;
		}

		// Inside the cone (flat, so height differences don't matter).
		const FVector ToTarget = (Target->GetActorLocation() - Origin).GetSafeNormal2D();
		if (!bFullCircle && !ToTarget.IsNearlyZero() && FVector::DotProduct(Forward, ToTarget) < MinDot)
		{
			continue;
		}

		// No hitting through walls.
		FHitResult Block;
		FCollisionQueryParams SightParams(SCENE_QUERY_STAT(WeaponAreaBurstSight), false);
		SightParams.AddIgnoredActor(this);
		SightParams.AddIgnoredActor(OwnerActor);
		SightParams.AddIgnoredActors(Attached);
		SightParams.AddIgnoredActor(Target);
		if (World->LineTraceSingleByChannel(Block, Origin, Target->GetActorLocation(), ECC_Visibility, SightParams))
		{
			continue;
		}

		float FinalDamage = 0.f;
		bool bCrit = false;
		if (ApplyWeaponHit(Target, bMelee, FinalDamage, bCrit))
		{
			++Hits;
		}
	}

	if (bDebugAreaBurst)
	{
		if (bFullCircle)
		{
			DrawDebugCircle(World, Origin, Radius, 32, FColor::Purple, false, 2.f, 0, 3.f, FVector(1, 0, 0), FVector(0, 1, 0), false);
		}
		else
		{
			const float HalfAngle = FMath::DegreesToRadians(Slot.BurstAngle * 0.5f);
			DrawDebugCone(World, Origin, Forward, Radius, HalfAngle, 0.f, 16, FColor::Purple, false, 2.f, 0, 2.f);
		}
	}

	OnAreaBurst(Origin, Forward, Radius, bFullCircle ? 360.f : Slot.BurstAngle, bMelee, Hits);
	return Hits;
}

void AWeaponBase::BeginMeleeHitWindow(float DamageMultiplier, float KnockbackMultiplier)
{
	bSlamFired = false;
	MeleeHitActorsThisWindow.Reset(); // every hit window can hit each enemy once
	LastMeleeSegments.Reset();        // the blade wasn't "live" before this window
	MeleeHitWindowMultiplier = FMath::Max(0.f, DamageMultiplier);
	MeleeHitWindowKnockback = FMath::Max(0.f, KnockbackMultiplier);
}

// ----------------------------------------------------------------------
// Weapon Size (the "Weapon Size" notify)
// ----------------------------------------------------------------------

void AWeaponBase::SetMeleeWeaponSize(float Size, float BlendTime)
{
	UWorld* World = GetWorld();
	if (!World || !MeleeMesh)
	{
		return;
	}
	WeaponSizeFrom = MeleeWeaponSize;
	WeaponSizeTarget = FMath::Max(0.1f, Size);
	WeaponSizeStartTime = World->GetTimeSeconds();
	WeaponSizeBlendTime = BlendTime / FMath::Max(0.1f, GetAttackPlayRate(true)); // the montage plays at attack speed, so this does too

	if (WeaponSizeBlendTime <= 0.f)
	{
		World->GetTimerManager().ClearTimer(WeaponSizeTimer);
		ApplyMeleeWeaponSize(WeaponSizeTarget);
		return;
	}
	World->GetTimerManager().SetTimer(WeaponSizeTimer, this, &AWeaponBase::TickMeleeWeaponSize, 0.008f, true);
}

void AWeaponBase::TickMeleeWeaponSize()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const float Alpha = FMath::Clamp(static_cast<float>(World->GetTimeSeconds() - WeaponSizeStartTime) / WeaponSizeBlendTime, 0.f, 1.f);
	ApplyMeleeWeaponSize(FMath::InterpEaseInOut(WeaponSizeFrom, WeaponSizeTarget, Alpha, 2.f));
	if (Alpha >= 1.f)
	{
		World->GetTimerManager().ClearTimer(WeaponSizeTimer);
	}
}

void AWeaponBase::ApplyMeleeWeaponSize(float Size)
{
	// Relative to the size it has now, so a Blueprint that scales its mesh component keeps its own scale.
	const float Change = Size / MeleeWeaponSize;
	MeleeWeaponSize = Size;
	MeleeMesh->SetRelativeScale3D(MeleeMesh->GetRelativeScale3D() * Change);
	if (MeleeOffHandMesh && MeleeOffHandMesh != MeleeMesh)
	{
		MeleeOffHandMesh->SetRelativeScale3D(MeleeOffHandMesh->GetRelativeScale3D() * Change);
	}
}

int32 AWeaponBase::MeleeTraceAndDamage(float TraceRadius, EWeaponHand Hand)
{
	int32 NewHits = 0;

	// Kicks: the character's leg, whatever the weapon. First, so a foot never also counts as a fist or blade below.
	if (Hand == EWeaponHand::RightFoot || Hand == EWeaponHand::LeftFoot)
	{
		return TraceLegAndDamage(Hand == EWeaponHand::LeftFoot, TraceRadius);
	}

	// Fists: trace along the character's own bones (Main Hand = right fist, Off Hand = left fist).
	if (bUnarmedMelee)
	{
		if (Hand != EWeaponHand::OffHand)
		{
			NewHits += TraceFistAndDamage(/*bLeft*/ false, TraceRadius);
		}
		if (Hand != EWeaponHand::MainHand)
		{
			NewHits += TraceFistAndDamage(/*bLeft*/ true, TraceRadius);
		}
		return NewHits;
	}
	if (Hand != EWeaponHand::OffHand)
	{
		NewHits += TraceBladeAndDamage(MeleeMesh.Get(), TraceRadius);
	}
	if (Hand != EWeaponHand::MainHand)
	{
		if (!MeleeOffHandMesh)
		{
			UE_LOG(LogWeaponBase, Warning, TEXT("%s: a hit window asks for the Off Hand, but this weapon has no melee off-hand mesh (Set Off Hand Meshes)."), *GetName());
		}
		NewHits += TraceBladeAndDamage(MeleeOffHandMesh.Get(), TraceRadius);
	}
	return NewHits;
}

int32 AWeaponBase::TraceBladeAndDamage(const USceneComponent* Blade, float TraceRadius)
{
	UWorld* World = GetWorld();
	AActor* OwnerActor = GetOwner();
	if (!World || !OwnerActor || !Blade)
	{
		return 0;
	}

	static const FName HiltSocket(TEXT("HiltSocket"));
	static const FName TipSocket(TEXT("BladeTipSocket"));
	if (!Blade->DoesSocketExist(HiltSocket) || !Blade->DoesSocketExist(TipSocket))
	{
		UE_LOG(LogWeaponBase, Warning, TEXT("%s: the melee mesh needs HiltSocket and BladeTipSocket for Melee Trace And Damage."), *GetName());
		return 0;
	}

	// Reach x Melee Range Multiplier (Enlightenment): the trace extends past the tip along the blade.
	const float Reach = GetMeleeRangeMultiplier();
	const FVector Start = Blade->GetSocketLocation(HiltSocket);
	const FVector Tip = Blade->GetSocketLocation(TipSocket);
	const FVector End = Start + (Tip - Start) * Reach;
	const int32 SegmentId = Blade == MeleeOffHandMesh.Get() ? 2 : 0; // 0 / 1 = main blade / hook, 2 / 3 = off hand, 4 / 5 = fists, 6 / 7 = legs
	int32 NewHits = SweepSegmentAndDamage(SegmentId, Start, End, TraceRadius);

	// Hooked weapons (scythes): the blade leaves the handle at an angle, so one straight line can't cover both.
	// A mesh with a HookTipSocket gets a second line from the head (Blade Tip Socket) to the blade's point.
	// Both lines share the hit window's list, so an enemy is still hit once per window.
	static const FName HookSocket(TEXT("HookTipSocket"));
	if (Blade->DoesSocketExist(HookSocket))
	{
		const FVector Hook = Blade->GetSocketLocation(HookSocket);
		NewHits += SweepSegmentAndDamage(SegmentId + 1, End, End + (Hook - Tip) * Reach, TraceRadius);
	}
	return NewHits;
}

USkeletalMeshComponent* AWeaponBase::GetOwnerBody() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	return Character ? Character->GetMesh() : nullptr;
}

int32 AWeaponBase::TraceFistAndDamage(bool bLeft, float TraceRadius)
{
	return TraceLimbAndDamage(bLeft ? 5 : 4, bLeft ? LeftFistStartSocket : RightFistStartSocket,
		bLeft ? LeftFistEndSocket : RightFistEndSocket, TraceRadius);
}

int32 AWeaponBase::TraceLegAndDamage(bool bLeft, float TraceRadius)
{
	return TraceLimbAndDamage(bLeft ? 7 : 6, bLeft ? LeftLegStartSocket : RightLegStartSocket,
		bLeft ? LeftLegEndSocket : RightLegEndSocket, TraceRadius);
}

int32 AWeaponBase::TraceLimbAndDamage(int32 SegmentId, FName StartSocket, FName EndSocket, float TraceRadius)
{
	const USkeletalMeshComponent* Body = GetOwnerBody();
	if (!Body)
	{
		return 0;
	}
	if (!Body->DoesSocketExist(StartSocket) || !Body->DoesSocketExist(EndSocket))
	{
		UE_LOG(LogWeaponBase, Warning, TEXT("%s: fist / leg sockets '%s' / '%s' don't exist on %s (Class Defaults -> Weapon|Unarmed or Weapon|Kicks)."),
			*GetName(), *StartSocket.ToString(), *EndSocket.ToString(), *GetNameSafe(Body->GetSkeletalMeshAsset()));
		return 0;
	}

	// A fist or leg is a short line, so reach (Enlightenment) grows the sphere as well as the line.
	const float Reach = GetMeleeRangeMultiplier();
	const FVector Start = Body->GetSocketLocation(StartSocket);
	const FVector Tip = Body->GetSocketLocation(EndSocket);
	const FVector End = Start + (Tip - Start) * Reach;
	return SweepSegmentAndDamage(SegmentId, Start, End, TraceRadius * Reach);
}

int32 AWeaponBase::SweepSegmentAndDamage(int32 SegmentId, const FVector& Start, const FVector& End, float TraceRadius)
{
	int32 NewHits = 0;

	// Only from the frame right before this one: a gap means a new hit window, and the blade wasn't "live" in between.
	const FMeleeSegmentSample* Last = LastMeleeSegments.Find(SegmentId);
	if (Last && Last->Frame + 1 == GFrameCounter)
	{
		const FVector LastStart = Last->Start;
		const FVector LastEnd = Last->End;
		const float Moved = FMath::Max(FVector::Dist(LastStart, Start), FVector::Dist(LastEnd, End));

		// In-between copies close enough together that no enemy (capsule radius about 35) fits in a gap.
		// A huge jump is a teleport (blink, dash), not a swing.
		constexpr float MaxSwingMove = 600.f;
		constexpr int32 MaxSteps = 12;
		if (Moved < MaxSwingMove)
		{
			const int32 Steps = FMath::Clamp(FMath::CeilToInt32(Moved / (FMath::Max(1.f, TraceRadius) + 25.f)), 1, MaxSteps);
			for (int32 Step = 1; Step < Steps; ++Step)
			{
				const float Alpha = static_cast<float>(Step) / Steps;
				NewHits += TraceSegmentAndDamage(FMath::Lerp(LastStart, Start, Alpha), FMath::Lerp(LastEnd, End, Alpha), TraceRadius);
			}
		}
	}

	FMeleeSegmentSample Sample;
	Sample.Start = Start;
	Sample.End = End;
	Sample.Frame = GFrameCounter;
	LastMeleeSegments.Add(SegmentId, Sample);

	return NewHits + TraceSegmentAndDamage(Start, End, TraceRadius);
}

int32 AWeaponBase::TraceSegmentAndDamage(const FVector& Start, const FVector& End, float TraceRadius)
{
	UWorld* World = GetWorld();
	AActor* OwnerActor = GetOwner();
	if (!World || !OwnerActor)
	{
		return 0;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponMeleeTrace), false);
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActor(OwnerActor);
	TArray<AActor*> Attached;
	OwnerActor->GetAttachedActors(Attached, true, true);
	Params.AddIgnoredActors(Attached);

	TArray<FHitResult> Hits;
	World->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(FMath::Max(1.f, TraceRadius)), Params);

	int32 NewHits = 0;
	for (const FHitResult& Hit : Hits)
	{
		AActor* Target = Hit.GetActor();
		if (!Target || Target == OwnerActor
			|| MeleeHitActorsThisWindow.ContainsByPredicate([Target](const TWeakObjectPtr<AActor>& A) { return A.Get() == Target; }))
		{
			continue;
		}
		if (const APawn* TargetPawn = Cast<APawn>(Target); TargetPawn && TargetPawn->IsPlayerControlled())
		{
			continue;
		}
		MeleeHitActorsThisWindow.Add(Target);

		float FinalDamage = 0.f;
		bool bCrit = false;
		if (ApplyWeaponHit(Target, /*bMelee*/ true, FinalDamage, bCrit, MeleeHitWindowMultiplier, MeleeHitWindowKnockback))
		{
			++NewHits;
		}
	}

	// Pathfinder.DebugDamage 1: show the swept shape for a second (red = nothing new hit, green = hit).
	if (PathfinderDamageDebug::IsEnabled())
	{
		const float Radius = FMath::Max(1.f, TraceRadius);
		const FVector Axis = (End - Start).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		DrawDebugCapsule(World, (Start + End) * 0.5f, FVector::Dist(Start, End) * 0.5f + Radius, Radius,
			FRotationMatrix::MakeFromZ(Axis).ToQuat(), NewHits > 0 ? FColor::Green : FColor::Red, false, 1.f);
	}
	return NewHits;
}

void UAnimNotifyState_GroundSlam::NotifyTick(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation,
	float Delta, const FAnimNotifyEventReference& Ref)
{
	Super::NotifyTick(Mesh, Animation, Delta, Ref);
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(Mesh ? Mesh->GetOwner() : nullptr))
		Weapon->UpdateGroundSlam(*this, false);
}

void UAnimNotifyState_GroundSlam::NotifyEnd(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& Ref)
{
	Super::NotifyEnd(Mesh, Animation, Ref);
	if (!UAnimNotifyLibrary::NotifyStateReachedEnd(Ref)) return;
	if (AWeaponBase* Weapon = AWeaponBase::FindWeaponOn(Mesh ? Mesh->GetOwner() : nullptr))
		Weapon->UpdateGroundSlam(*this, true);
}

void AWeaponBase::UpdateGroundSlam(const UAnimNotifyState_GroundSlam& Slam, bool bEnding)
{
	AActor* Hero = GetOwner();
	UWorld* World = GetWorld();
	if (!bMeleeBusy || bSlamFired || !Hero || !World || Slam.GetOuter() != CurrentMeleeMontage.Get()) return;
	if (!MeleeMesh || !MeleeMesh->DoesSocketExist(Slam.ImpactSocket))
	{
		if (bEnding) UE_LOG(LogWeaponBase, Warning, TEXT("%s: Ground Slam missing socket %s."),
			*GetName(), *Slam.ImpactSocket.ToString());
		return;
	}
	const ACharacter* Character = Cast<ACharacter>(Hero);
	const UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	const FVector Tip = MeleeMesh->GetSocketLocation(Slam.ImpactSocket);
	const float HalfHeight = Hero->GetSimpleCollisionHalfHeight();
	const double FeetZ = Hero->GetActorLocation().Z - HalfHeight;
	const float FloorBand = Move ? Move->MaxStepHeight + Slam.TraceDistance : Slam.TraceDistance;
	// Keep the socket XY. A fast downswing can cross the entire tip probe between animation samples.
	FVector Top = Tip;
	FVector Bottom = Tip;
	Top.Z = FeetZ + FMath::Max(HalfHeight, FloorBand);
	Bottom.Z = FeetZ - FloorBand;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(GroundSlam), false);
	Query.AddIgnoredActor(this);
	Query.AddIgnoredActor(Hero);
	TArray<AActor*> Attached;
	Hero->GetAttachedActors(Attached, true, true);
	Query.AddIgnoredActors(Attached);
	FCollisionObjectQueryParams Geometry(ECC_WorldStatic);
	Geometry.AddObjectTypesToQuery(ECC_WorldDynamic);
	// Ignore decorative overlaps. Use the surfaces that support the character.
	TArray<FHitResult> Surfaces;
	World->LineTraceMultiByObjectType(Surfaces, Top, Bottom, Geometry, Query);
	const FHitResult* Contact = nullptr;
	for (const FHitResult& Surface : Surfaces)
	{
		const UPrimitiveComponent* Component = Surface.GetComponent();
		if (!Component || Component->GetCollisionResponseToChannel(ECC_Pawn) != ECR_Block
			|| Surface.bStartPenetrating || Cast<APawn>(Surface.GetActor())
			|| FMath::Abs(Surface.ImpactPoint.Z - FeetZ) > FloorBand
			|| (Move ? !Move->IsWalkable(Surface) : Surface.ImpactNormal.Z < 0.65f)) continue;
		Contact = &Surface;
		break;
	}
	if (!Contact)
	{
		if (bEnding) UE_LOG(LogWeaponBase, Warning, TEXT("%s: Ground Slam has no walkable floor under %s."),
			*GetName(), *Slam.ImpactSocket.ToString());
		return;
	}
	const FHitResult& Floor = *Contact;
	// On a normal finish only, accept the floor below a grounded swing whose mesh stops short.
	const double Gap = Tip.Z - Floor.ImpactPoint.Z;
	if (Gap > Slam.TraceDistance && !(bEnding && Move && Move->IsMovingOnGround())) return;

	bSlamFired = true;
	MarkMeleeHitFrame();
	const FVector Center = Floor.ImpactPoint;
	const FVector Above = Center + Floor.ImpactNormal * 12.f;
	TArray<FOverlapResult> Targets;
	World->OverlapMultiByObjectType(Targets, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Slam.Radius), Query);
	int32 Count = 0;
	for (const FOverlapResult& Overlap : Targets)
	{
		APawn* Enemy = Cast<APawn>(Overlap.GetActor());
		if (!Enemy || Enemy->IsPlayerControlled() || MeleeHitActorsThisWindow.ContainsByPredicate(
			[Enemy](const TWeakObjectPtr<AActor>& Actor){ return Actor.Get() == Enemy; })) continue;
		if (World->LineTraceTestByObjectType(Above, Enemy->GetActorLocation(), Geometry, Query)) continue;
		MeleeHitActorsThisWindow.Add(Enemy);
		float Damage = 0.f;
		bool bCrit = false;
		if (ApplyWeaponHit(Enemy, true, Damage, bCrit, Slam.DamageMultiplier, Slam.KnockbackMultiplier)) ++Count;
	}
	if (Slam.EffectRow.DataTable && !Slam.EffectRow.RowName.IsNone())
	{
		if (const FCombatFXRow* Row = Slam.EffectRow.GetRow<FCombatFXRow>(TEXT("Ground Slam FX")))
			Row->Impact.Play(Cast<ACharacter>(Hero), Center, FRotationMatrix::MakeFromZ(Floor.ImpactNormal).Rotator());
	}
	else if (Slam.ImpactFX)
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Slam.ImpactFX, Center,
			FRotationMatrix::MakeFromZ(Floor.ImpactNormal).Rotator());
	if (bDebugAreaBurst || PathfinderDamageDebug::IsEnabled())
		DrawDebugSphere(World, Center, Slam.Radius, 32, FColor::Orange, false, 1.f);
	OnAreaBurst(Center, Hero->GetActorForwardVector(), Slam.Radius, 360.f, true, Count);
}
