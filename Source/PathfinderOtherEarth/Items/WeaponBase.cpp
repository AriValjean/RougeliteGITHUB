// WeaponBase.cpp
// Drop into: Source/PathfinderOtherEarth/Items/WeaponBase.cpp

#include "WeaponBase.h"

#include "Stats/StatsManagerComponent.h"
#include "Skills/SkillComponent.h"
#include "Combat/DamageDebug.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Items/WeaponProjectile.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Balance/WeaponBalance.h"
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
		World->GetTimerManager().ClearTimer(AutoHolsterTimer);
	}
	if (UWorld* LungeWorld = GetWorld())
	{
		LungeWorld->GetTimerManager().ClearTimer(LungeOrientTimer);
		LungeWorld->GetTimerManager().ClearTimer(LungeTickTimer);
	}
	RestoreOrientAfterLunge();
	EndWeaponTrail();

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
	if (bHolsterPending)
	{
		bHolsterPending = false;
		// Stop the put-away if it is still playing (an attack usually replaces it anyway).
		UAnimInstance* Anim = GetOwnerAnimInstance();
		if (Anim && HolsterMontage && Anim->Montage_IsPlaying(HolsterMontage))
		{
			Anim->Montage_Stop(0.1f, HolsterMontage);
		}
	}
}

void AWeaponBase::PutAwayWeapon()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoHolsterTimer); // no second put-away later
	}
	TryAutoHolster();
}

void AWeaponBase::TryAutoHolster()
{
	if (!bIsDrawn || bHolsterPending)
	{
		return;
	}
	UWorld* World = GetWorld();
	UAnimInstance* Anim = GetOwnerAnimInstance();

	// Never cut into another montage (attack, dodge, skill): try again shortly.
	if (bMeleeBusy || (Anim && Anim->IsAnyMontagePlaying()))
	{
		if (World)
		{
			World->GetTimerManager().SetTimer(AutoHolsterTimer, this, &AWeaponBase::TryAutoHolster, 0.5f, false);
		}
		return;
	}

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!HolsterMontage || !Character || !Anim || Character->PlayAnimMontage(HolsterMontage) <= 0.f)
	{
		Holster(); // no put-away animation: holster instantly
		return;
	}

	bHolsterPending = true;
	FOnMontageBlendingOutStarted BlendingOut;
	BlendingOut.BindUObject(this, &AWeaponBase::OnHolsterMontageBlendingOut);
	Anim->Montage_SetBlendingOutDelegate(BlendingOut, HolsterMontage);
}

void AWeaponBase::NotifyHolsterPoint()
{
	if (bHolsterPending)
	{
		bHolsterPending = false;
		Holster();
	}
}

void AWeaponBase::OnHolsterMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage != HolsterMontage || !bHolsterPending)
	{
		return;
	}
	bHolsterPending = false;
	// Finished without a Holster Weapon notify: put the weapon away now. Interrupted (attack): keep it drawn.
	if (!bInterrupted)
	{
		Holster();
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

	// Soft references -> loaded assets, once per equip (not per attack). Empty soft refs are skipped.
	RangedProjectileClass = InRangedSlot.ProjectileClass.LoadSynchronous();
	MeleeProjectileClass = InMeleeSlot.ProjectileClass.LoadSynchronous();

	// Row meshes (None = keep the Blueprint's mesh). Applied now if the mesh components are already known,
	// otherwise when the Blueprint calls Set Weapon Meshes.
	RangedRowMesh = InRangedSlot.WeaponMesh.LoadSynchronous();
	MeleeRowMesh = InMeleeSlot.WeaponMesh.LoadSynchronous();
	ApplyRowMeshes();

	LoadedSlotAssets.Reset();
	PreloadSlotAssets(InRangedSlot, RangedMontages);
	PreloadSlotAssets(InMeleeSlot, MeleeMontages);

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
	const UWorld* World = GetWorld();
	if (!OwnerActor || !World)
	{
		return GetActorLocation() + GetActorForwardVector() * Range;
	}

	// Start at the camera (player), or the owner's eyes (anything else).
	FVector ViewLocation;
	FRotator ViewRotation;
	OwnerActor->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	if (const APawn* Pawn = Cast<APawn>(OwnerActor))
	{
		if (const APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
		{
			PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		}
	}
	const FVector End = ViewLocation + ViewRotation.Vector() * Range;

	// Ignore the player and everything attached to them (this weapon included).
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponCrosshairAim), false);
	Params.AddIgnoredActor(OwnerActor);
	TArray<AActor*> Attached;
	OwnerActor->GetAttachedActors(Attached, true, true);
	Params.AddIgnoredActors(Attached);

	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, ViewLocation, End, ECC_Visibility, Params))
	{
		return Hit.ImpactPoint;
	}
	return End;
}

AActor* AWeaponBase::SpawnAttackProjectile(bool bMelee)
{
	UWorld* World = GetWorld();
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

	if (!World || !ProjectileClass)
	{
		return nullptr;
	}

	// Muzzle: the slot mesh's "Muzzle" socket if it has one, else the mesh, else this actor.
	static const FName MuzzleSocket(TEXT("Muzzle"));
	const USceneComponent* SlotMesh = bMelee ? MeleeMesh.Get() : RangedMesh.Get();
	FVector Muzzle = GetActorLocation();
	if (SlotMesh)
	{
		Muzzle = SlotMesh->DoesSocketExist(MuzzleSocket) ? SlotMesh->GetSocketLocation(MuzzleSocket) : SlotMesh->GetComponentLocation();
	}

	// Aim at whatever is under the crosshair, so shots land where the player points even though they
	// leave from the weapon. If the aim point is behind / on top of the muzzle, fly along the camera instead.
	const float Range = Slot.TraceRange > 0.f ? Slot.TraceRange : 10000.f;
	const FVector AimPoint = GetCrosshairAimPoint(Range);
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
		Projectile->InitFromWeapon(this, Slot, Direction, bMelee);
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

void AWeaponBase::ApplyRowMeshes()
{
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
			MeshComponent->SetRelativeScale3D(FVector::OneVector);
		}
	};

	// One weapon for both slots (staff, greatsword): the melee slot's mesh wins, ranged as fallback.
	if (RangedMesh && RangedMesh == MeleeMesh)
	{
		ApplyOne(MeleeMesh, MeleeRowMesh ? MeleeRowMesh.Get() : RangedRowMesh.Get(), TEXT("shared"));
		return;
	}
	ApplyOne(RangedMesh, RangedRowMesh, TEXT("ranged"));
	ApplyOne(MeleeMesh, MeleeRowMesh, TEXT("melee"));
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
		AttachOne(MeleeMesh, MeleeDrawSocket.IsNone() ? RangedDrawSocket : MeleeDrawSocket);
		return;
	}

	// Used weapon in the hand, the other one holstered.
	AttachOne(bMelee ? MeleeMesh.Get() : RangedMesh.Get(), bMelee ? MeleeDrawSocket : RangedDrawSocket);
	const FName OtherHolster = bMelee ? RangedHolsterSocket : MeleeHolsterSocket;
	if (!OtherHolster.IsNone())
	{
		AttachOne(bMelee ? RangedMesh.Get() : MeleeMesh.Get(), OtherHolster);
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
	bIsDrawn = bToHands;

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
		return;
	}
	AttachOne(RangedMesh, RangedSocket);
	AttachOne(MeleeMesh, MeleeSocket);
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

bool AWeaponBase::TryFire()
{
	UWorld* World = GetWorld();
	if (!World || AreAttacksBlocked())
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
	LastRangedFireTime = Now;

	RestartAutoHolsterTimer(); // back in combat: put-away happens Auto Holster Delay after the last attack

	if (bOneWeaponInHand)
	{
		DrawSlot(false); // ranged weapon to the hand, melee weapon to its holster
	}
	PlayMuzzleFX();
	Fire();
	NotifySkillsOfAttack(false);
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
	MeleeComboIndex = bContinueCombo ? (MeleeComboIndex + 1) % MeleeComboCount : 0;
	MeleeHitActorsThisSwing.Reset(); // every swing can hit each enemy once
	bSwingQueued = false;
	bComboWindowOpen = false;
	bWindowSeenThisSwing = false;
	bMeleeBusy = true;
	BindAnimEvents();
	RestartAutoHolsterTimer();

	if (bOneWeaponInHand)
	{
		DrawSlot(true); // melee weapon to the hand, ranged weapon to its holster
	}

	// The Blueprint plays the montage inside Swing. The previous swing's montage blending out because of
	// it is expected, so ignore that event while starting.
	// Soft lock: face the best enemy in front and lunge toward it before the swing plays.
	ApplyMeleeMagnetism();

	bStartingSwing = true;
	Swing();
	bStartingSwing = false;

	UAnimInstance* Anim = GetOwnerAnimInstance();
	CurrentMeleeMontage = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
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
		World->GetTimerManager().SetTimerForNextTick([WeakThis, bContinueCombo]()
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
	if (bStartingSwing || !Montage || Montage != CurrentMeleeMontage.Get())
	{
		return;
	}

	EndWeaponTrail(); // safety: the swing ended / was cut off before its Weapon Trail notify closed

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

bool AWeaponBase::ApplyWeaponHit(AActor* Target, bool bMelee, float& FinalDamage, bool& bIsCritical)
{
	FinalDamage = 0.f;
	bIsCritical = false;

	UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
	if (!Health || Health->IsDead())
	{
		return false;
	}

	const FAttackSlot& Slot = bMelee ? MeleeSlotData : RangedSlotData;
	float BaseDamage = GetSlotDamage(bMelee);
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
	// Hitstop: melee freezes both sides (default when the slot leaves it at 0), ranged only the target.
	Info.HitstopDuration = Slot.Hitstop > 0.f ? Slot.Hitstop : (bMelee ? DefaultMeleeHitstop : 0.f);
	Info.bHitstopInstigator = bMelee;
	Info.bIsMelee = bMelee;
	Info.Instigator = GetOwner();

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
	if (Slot.Knockback > 0.f && !Health->IsDead())
	{
		if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target))
		{
			const AActor* OwnerActor = GetOwner();
			FVector Away = OwnerActor ? (Target->GetActorLocation() - OwnerActor->GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
			if (Away.IsNearlyZero())
			{
				Away = GetActorForwardVector().GetSafeNormal2D();
			}
			Status->ApplyKnockback(Target->GetActorLocation() - Away * 100.f, Slot.Knockback, Slot.Knockback * 0.25f);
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
			FMath::Max(LungeDuration, 0.05f) + 0.15f, false);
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
	static const FName MuzzleSocket(TEXT("Muzzle"));
	if (const USceneComponent* Gun = RangedMesh.Get())
	{
		return Gun->DoesSocketExist(MuzzleSocket) ? Gun->GetSocketLocation(MuzzleSocket) : Gun->GetComponentLocation();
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

	// From the camera through the crosshair (the owner's eyes for non-players), out to the slot's Trace Range.
	FVector ViewLocation;
	FRotator ViewRotation;
	OwnerActor->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	if (const APawn* Pawn = Cast<APawn>(OwnerActor))
	{
		if (const APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
		{
			PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		}
	}
	const float Range = RangedSlotData.TraceRange > 0.f ? RangedSlotData.TraceRange : 10000.f;
	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * Range;

	// Stops at the first wall, prop or pawn, so shots no longer pass through walls.
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	Objects.AddObjectTypesToQuery(ECC_Pawn);

	// Never the shooter or anything attached to them (this weapon included).
	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponHitscan), false);
	Params.AddIgnoredActor(OwnerActor);
	TArray<AActor*> Attached;
	OwnerActor->GetAttachedActors(Attached, true, true);
	Params.AddIgnoredActors(Attached);

	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByObjectType(Hit, ViewLocation, TraceEnd, Objects, Params);

	// The tracer leaves from the gun and ends where the shot landed (or flies out to full range on a miss).
	PlayTracerFX(GetMuzzleLocation(), bHit ? FVector(Hit.ImpactPoint) : TraceEnd);

	AActor* HitActor = bHit ? Hit.GetActor() : nullptr;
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
	USceneComponent* Gun = RangedMesh.Get();
	if (!System || !Gun)
	{
		return;
	}
	static const FName MuzzleSocket(TEXT("Muzzle"));
	const FName Socket = Gun->DoesSocketExist(MuzzleSocket) ? MuzzleSocket : NAME_None;
	// Attached, so the flash stays on the gun while it moves; pooled because it plays every shot.
	UNiagaraFunctionLibrary::SpawnSystemAttached(System, Gun, Socket, RangedSlotData.MuzzleOffset, FRotator::ZeroRotator,
		EAttachLocation::KeepRelativeOffset, /*bAutoDestroy*/ true, /*bAutoActivate*/ true, ENCPoolMethod::AutoRelease);
}

void AWeaponBase::BeginWeaponTrail()
{
	EndWeaponTrail();

	UNiagaraSystem* System = MeleeSlotData.TrailFX.Get();
	USceneComponent* Blade = MeleeMesh.Get();
	if (!System || !Blade)
	{
		return;
	}
	static const FName TrailSocket(TEXT("TrailSocket"));
	static const FName TipSocket(TEXT("BladeTipSocket"));
	const FName Socket = Blade->DoesSocketExist(TrailSocket) ? TrailSocket
		: (Blade->DoesSocketExist(TipSocket) ? TipSocket : NAME_None);

	// Not pooled: we keep a pointer to it until the swing ends, and a pooled component could be handed to
	// someone else if it finished on its own first.
	ActiveTrail = UNiagaraFunctionLibrary::SpawnSystemAttached(System, Blade, Socket, FVector::ZeroVector, FRotator::ZeroRotator,
		EAttachLocation::SnapToTarget, /*bAutoDestroy*/ true, /*bAutoActivate*/ true, ENCPoolMethod::None);
}

void AWeaponBase::EndWeaponTrail()
{
	if (UNiagaraComponent* Trail = ActiveTrail.Get())
	{
		// Deactivate (not destroy) so the ribbon already drawn fades out; it destroys itself when done.
		Trail->Deactivate();
	}
	ActiveTrail = nullptr;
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
		Tracer->SetVariableVec3(TEXT("BeamEnd"), End); // beam effects read User.BeamEnd; streak effects just use the rotation
	}
}

void AWeaponBase::PlayImpactFX(const UObject* WorldContextObject, const FAttackSlot& Slot, bool bIsCritical, const FVector& Location, const FVector& FacingDirection)
{
	// Get(), not LoadSynchronous(): preloaded on equip, so a hit never causes a loading hitch.
	UNiagaraSystem* System = bIsCritical ? Slot.CriticalImpactFX.Get() : nullptr;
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
	UNiagaraFunctionLibrary::SpawnSystemAtLocation(WorldContextObject, System, Location, Rotation,
		FVector(Slot.ImpactFXScale), /*bAutoDestroy*/ true, /*bAutoActivate*/ true, ENCPoolMethod::AutoRelease);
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

int32 AWeaponBase::MeleeTraceAndDamage(float TraceRadius)
{
	UWorld* World = GetWorld();
	AActor* OwnerActor = GetOwner();
	const USceneComponent* Blade = MeleeMesh.Get();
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
	const FVector Start = Blade->GetSocketLocation(HiltSocket);
	const FVector Tip = Blade->GetSocketLocation(TipSocket);
	const FVector End = Start + (Tip - Start) * GetMeleeRangeMultiplier();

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
			|| MeleeHitActorsThisSwing.ContainsByPredicate([Target](const TWeakObjectPtr<AActor>& A) { return A.Get() == Target; }))
		{
			continue;
		}
		if (const APawn* TargetPawn = Cast<APawn>(Target); TargetPawn && TargetPawn->IsPlayerControlled())
		{
			continue;
		}
		MeleeHitActorsThisSwing.Add(Target);

		float FinalDamage = 0.f;
		bool bCrit = false;
		if (ApplyWeaponHit(Target, /*bMelee*/ true, FinalDamage, bCrit))
		{
			++NewHits;
		}
	}
	return NewHits;
}
