// WeaponProjectile.cpp
// Drop into: Source/PathfinderOtherEarth/Items/WeaponProjectile.cpp

#include "Items/WeaponProjectile.h"

#include "Items/WeaponBase.h"
#include "Combat/HealthComponent.h"
#include "Combat/StatusEffectComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogWeaponProjectile, Log, All);

AWeaponProjectile::AWeaponProjectile()
{
	// Only ticks when it has a Target Radius or a Chain FX (turned on in Begin Play).
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// Blocked by level geometry (static AND movable: floors / walls placed inside Blueprints are often
	// WorldDynamic), overlaps characters (so we can pick enemies and ignore the shooter).
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(12.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);
	RootComponent = Collision;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->ProjectileGravityScale = 0.f;   // straight line
	Movement->bRotationFollowsVelocity = true;
	Movement->bShouldBounce = false;
	Movement->bAutoActivate = false;          // launched in Begin Play once the weapon has set it up
}

void AWeaponProjectile::InitFromWeapon(AWeaponBase* InWeapon, const FAttackSlot& InSlot, const FVector& InDirection, bool bInFromMeleeSlot)
{
	Weapon = InWeapon;
	SlotData = InSlot;
	bFromMeleeSlot = bInFromMeleeSlot;
	Direction = InDirection.GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		Direction = GetActorForwardVector();
	}
	bInitialized = true;
}

void AWeaponProjectile::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Bound here (before Begin Play) so an enemy standing right at the muzzle still gets hit.
	Collision->OnComponentBeginOverlap.AddDynamic(this, &AWeaponProjectile::HandleOverlap);
	Movement->OnProjectileStop.AddDynamic(this, &AWeaponProjectile::HandleStop);
}

void AWeaponProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (!bInitialized)
	{
		UE_LOG(LogWeaponProjectile, Warning, TEXT("%s was spawned without a weapon (use Spawn Attack Projectile). Destroying it."), *GetName());
		Destroy();
		return;
	}

	Collision->SetSphereRadius(HitRadius);

	// Only the Collision sphere may collide. Any mesh / FX component added on the Blueprint is visual only,
	// otherwise it can bump the player or block the shot (an added Static Mesh defaults to Block All Dynamic).
	TArray<UPrimitiveComponent*> Primitives;
	GetComponents<UPrimitiveComponent>(Primitives);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (Primitive && Primitive != Collision)
		{
			Primitive->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	// Never collide with the shooter, the weapon that fired it, or anything attached to the shooter
	// (their weapons sit right at the muzzle).
	if (AWeaponBase* SourceWeapon = Weapon.Get())
	{
		Collision->IgnoreActorWhenMoving(SourceWeapon, true);
	}
	if (AActor* Shooter = GetOwner())
	{
		Collision->IgnoreActorWhenMoving(Shooter, true);
		TArray<AActor*> Attached;
		Shooter->GetAttachedActors(Attached, true, true);
		for (AActor* Actor : Attached)
		{
			Collision->IgnoreActorWhenMoving(Actor, true);
		}
	}

	const float SafeSpeed = FMath::Max(1.f, Speed);
	const float Range = SlotData.TraceRange > 0.f ? SlotData.TraceRange : DefaultRange;

	// Despawn once it has travelled its range (On Expired fires first). Set before launching, so a
	// projectile can never be left behind in the world.
	SetLifeSpan(FMath::Max(0.05f, Range / SafeSpeed));

	SetActorRotation(Direction.Rotation());
	Movement->InitialSpeed = SafeSpeed;
	Movement->MaxSpeed = SafeSpeed;
	Movement->Velocity = Direction * SafeSpeed;
	Movement->Activate(true);

	StartLocation = LastSweepLocation = GetActorLocation();
	if (TargetRadius > HitRadius || ChainFX)
	{
		AddTickPrerequisiteComponent(Movement); // look for enemies along the path we just flew
		SetActorTickEnabled(true);
	}

	// One chain, one throw: the next shot waits while this one is out (longer if it catches something, see Hook Into).
	if (bPullTarget)
	{
		if (AWeaponBase* SourceWeapon = Weapon.Get())
		{
			SourceWeapon->DelayNextShot(Range / SafeSpeed);
		}
	}

	if (ChainFX)
	{
		ChainComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ChainFX, GetActorLocation(), FRotator::ZeroRotator,
			FVector(1.f), /*bAutoDestroy*/ true, /*bAutoActivate*/ false, ENCPoolMethod::None);
		if (ChainComponent)
		{
			AWeaponBase::ApplyFXColor(ChainComponent, SlotData);
			UpdateChainFX();
			ChainComponent->Activate(true);
		}
	}

	// Trail: spawned in the world (not as our component) and attached to us, so when we're destroyed it can
	// detach and fade out where we landed instead of vanishing. Not pooled: it outlives this actor.
	if (UNiagaraSystem* TrailSystem = SlotData.TrailFX.Get())
	{
		TrailComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, TrailSystem, GetActorLocation(), GetActorRotation(),
			FVector(1.f), /*bAutoDestroy*/ true, /*bAutoActivate*/ true, ENCPoolMethod::None);
		if (TrailComponent)
		{
			AWeaponBase::ApplyFXColor(TrailComponent, SlotData);
			TrailComponent->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
		}
	}
}

void AWeaponProjectile::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UNiagaraComponent* Trail = TrailComponent.Get())
	{
		Trail->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Trail->Deactivate(); // fades out, then destroys itself (auto destroy)
	}
	TrailComponent = nullptr;
	if (UNiagaraComponent* Chain = ChainComponent.Get())
	{
		Chain->Deactivate();
	}
	ChainComponent = nullptr;
	Super::EndPlay(EndPlayReason);
}

void AWeaponProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bFinished)
	{
		SweepForTargets(GetActorLocation());
	}
	if (!IsActorBeingDestroyed())
	{
		UpdateChainFX();
	}
}

void AWeaponProjectile::UpdateChainFX()
{
	UNiagaraComponent* Chain = ChainComponent.Get();
	if (!Chain)
	{
		return;
	}
	const AWeaponBase* SourceWeapon = Weapon.Get();
	Chain->SetVariableVec3(TEXT("BeamStart"), SourceWeapon ? SourceWeapon->GetRangedHandLocation() : StartLocation);
	Chain->SetVariableVec3(TEXT("BeamEnd"), GetActorLocation());
}

void AWeaponProjectile::LifeSpanExpired()
{
	if (!bFinished)
	{
		bFinished = true;
		OnExpired();
	}
	Super::LifeSpanExpired();
}

bool AWeaponProjectile::IsValidTarget(const AActor* Actor) const
{
	if (!Actor || Actor == GetOwner() || Actor == GetInstigator())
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

void AWeaponProjectile::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bInitialized || bFinished || !IsValidTarget(OtherActor) || HitActors.Contains(OtherActor))
	{
		return;
	}
	HitTarget(OtherActor);
}

void AWeaponProjectile::HitTarget(AActor* Target)
{
	HitActors.Add(Target);
	DamageTarget(Target);

	// Not piercing, or pierced as many enemies as it may (Max Pierce Targets): stop here.
	const bool bPierceUsedUp = bPierceTargets && MaxPierceTargets > 0 && HitActors.Num() >= MaxPierceTargets;
	if (bPierceTargets && !bPierceUsedUp)
	{
		return;
	}
	bFinished = true;
	OnImpact(GetActorLocation(), Target);

	// Reaping Chain: stay in the enemy and drag it in, instead of ending here. A killing hit has nothing to pull.
	if (bPullTarget && IsValidTarget(Target))
	{
		HookInto(Target);
		return;
	}
	Destroy();
}

void AWeaponProjectile::SweepForTargets(const FVector& End)
{
	const FVector Start = LastSweepLocation;
	LastSweepLocation = End;
	UWorld* World = GetWorld();
	if (!World || !bInitialized || TargetRadius <= HitRadius)
	{
		return; // the Collision sphere's own overlap is enough
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponProjectileTargets), false, this);
	Params.AddIgnoredActor(GetOwner());
	TArray<FHitResult> Hits;
	World->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(TargetRadius), Params);

	for (const FHitResult& Hit : Hits) // nearest first
	{
		AActor* Enemy = Hit.GetActor();
		if (!IsValidTarget(Enemy) || HitActors.Contains(Enemy))
		{
			continue;
		}

		// The big sphere starts around the hand: don't catch someone standing behind the throw.
		const FVector EnemyLocation = Enemy->GetActorLocation();
		if (FVector::DotProduct(EnemyLocation - StartLocation, Direction) <= 0.f)
		{
			continue;
		}

		// Nor someone on the other side of a wall we fly past. Another enemy in between doesn't count as cover.
		FHitResult CoverHit;
		AActor* EnemyInBetween = nullptr;
		if (AWeaponBase::TraceShot(GetOwner(), Hit.Location, EnemyLocation, /*bSkipStartOverlaps*/ true, CoverHit, EnemyInBetween) && !EnemyInBetween)
		{
			continue;
		}

		// A fast shot has already flown past it this frame: go back to the enemy's front, where the hit belongs.
		if (!bPierceTargets)
		{
			const float ToFront = FVector::DotProduct(EnemyLocation - StartLocation, Direction) - Enemy->GetSimpleCollisionRadius();
			Collision->SetGenerateOverlapEvents(false);
			SetActorLocation(StartLocation + Direction * FMath::Max(0.f, ToFront));
		}

		HitTarget(Enemy);
		if (bFinished)
		{
			return;
		}
	}
}

void AWeaponProjectile::HandleStop(const FHitResult& ImpactResult)
{
	if (bFinished)
	{
		return;
	}

	// Enemies right in front of the wall: the last bit of the flight hasn't been swept yet.
	SweepForTargets(ImpactResult.Location);
	if (bFinished)
	{
		return;
	}

	// Blocked by something solid. If it belongs to an enemy (e.g. the sword or shield an enemy holds,
	// attached to it), count it as hitting that enemy. Otherwise it's a wall / floor / prop.
	AActor* Blocker = ImpactResult.GetActor();
	AActor* Target = nullptr;
	for (AActor* Candidate : { Blocker, Blocker ? Blocker->GetAttachParentActor() : nullptr, Blocker ? Blocker->GetOwner() : nullptr })
	{
		if (IsValidTarget(Candidate))
		{
			Target = Candidate;
			break;
		}
	}

	if (Target && !HitActors.Contains(Target) && bPullTarget)
	{
		HitTarget(Target); // hooked by its shield: pull it in like any other hit
		return;
	}
	bFinished = true;

	if (Target && !HitActors.Contains(Target))
	{
		HitActors.Add(Target);
		DamageTarget(Target);
	}
	else
	{
		UE_LOG(LogWeaponProjectile, Log, TEXT("%s stopped by %s (%s)."), *GetName(),
			*GetNameSafe(Blocker), *GetNameSafe(ImpactResult.GetComponent()));
	}

	OnImpact(ImpactResult.ImpactPoint, Target);
	Destroy();
}

void AWeaponProjectile::DamageTarget(AActor* Target)
{
	UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target);
	if (!Health)
	{
		return;
	}

	// Weapon damage rules (Attack Damage stat + slot crit). If the weapon is gone (class switched
	// mid-flight), the hit still lands with the slot's base damage and no crit.
	bool bIsCritical = false;
	float Amount = SlotData.Damage;
	if (AWeaponBase* SourceWeapon = Weapon.Get())
	{
		Amount = SourceWeapon->ComputeHitDamage(SlotData.Damage, SlotData.CritRate, SlotData.CritDamageModifier, bIsCritical);
	}

	FDamageInfo Info;
	Info.Amount = Amount;
	Info.bIsCritical = bIsCritical;
	Info.PoiseDamage = SlotData.StaggerPower;
	Info.HitstopDuration = SlotData.Hitstop;   // ranged: only the target freezes, and only if the slot sets it
	Info.bHitstopInstigator = false;
	Info.bBlockableShot = !bPierceTargets;
	Info.Source = bFromMeleeSlot ? EHitSource::WeaponMelee : EHitSource::WeaponRanged;
	Info.Instigator = GetOwner();

	float FinalDamage = 0.f;
	const bool bDamaged = Health->TakeDamage(Info, FinalDamage);
	OnHitTarget(Target, FinalDamage, bIsCritical);

	// The slot's hit sound + effect, where the projectile struck (effect faces back along its flight).
	if (bDamaged)
	{
		AWeaponBase::PlayImpactSound(this, SlotData, bIsCritical, GetActorLocation());
		AWeaponBase::PlayImpactFX(this, SlotData, bIsCritical, GetActorLocation(), -GetVelocity().GetSafeNormal());
	}

	// Shared on-hit rules (Armor Break from Enlightenment, On Weapon Hit / On Weapon Kill).
	if (bDamaged)
	{
		if (AWeaponBase* SourceWeapon = Weapon.Get())
		{
			SourceWeapon->HandleHitLanded(Target, FinalDamage, bIsCritical, bFromMeleeSlot);
		}
	}

	// Reaping Chain: the enemy is dragged in (Hook Into) instead of knocked back.
	if (bPullTarget)
	{
		return;
	}

	// Optional knockback along the projectile's travel direction (elites / bosses resist on their own).
	if (SlotData.Knockback > 0.f)
	{
		if (UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target))
		{
			const FVector PushFrom = Target->GetActorLocation() - Direction * 100.f;
			Status->ApplyKnockback(PushFrom, SlotData.Knockback, KnockbackLift);
		}
	}
}

void AWeaponProjectile::HookInto(AActor* Target)
{
	static const FName PullSource(TEXT("ReapingChain"));
	HookedTarget = Target;

	// Stick to the enemy. The flight is over, so its time limit is too.
	SetLifeSpan(0.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Movement->StopMovementImmediately();
	Movement->Deactivate();
	AttachToActor(Target, FAttachmentTransformRules::KeepWorldTransform);

	// The yank plays at the character's attack speed, so the pull keeps the same pace.
	AWeaponBase* SourceWeapon = Weapon.Get();
	const float Rate = SourceWeapon ? FMath::Max(0.1f, SourceWeapon->GetAttackPlayRate(false)) : 1.f;
	const float Delay = PullDelay / Rate;
	HookedPullDuration = FMath::Max(0.05f, PullDuration / Rate);

	if (SourceWeapon)
	{
		SourceWeapon->DelayNextShot(Delay + HookedPullDuration);
		SourceWeapon->PlayShotFollowUp(CatchMontage);
	}

	// Held from the catch until a beat after the drag, so the enemy lands helpless in scythe range.
	UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target);
	if (Status && PullStaggerDuration > 0.f)
	{
		const bool bImmune = Status->bImmuneToDisplacement; // elites / bosses can't be moved: stagger only
		Status->ApplyStagger(PullSource, Delay + PullStaggerDuration + (bImmune ? 0.f : HookedPullDuration));
	}

	if (Delay > 0.f)
	{
		GetWorldTimerManager().SetTimer(PullTimer, this, &AWeaponProjectile::PullHookedTarget, Delay, false);
	}
	else
	{
		PullHookedTarget();
	}
}

void AWeaponProjectile::PullHookedTarget()
{
	AActor* Target = HookedTarget.Get();
	const AActor* Puller = GetOwner();
	if (!Puller || !IsValidTarget(Target))
	{
		ReleaseHook(); // it died on the hook
		return;
	}

	// Destination: straight in front of the character, at the enemy's own height.
	const FVector Forward = Puller->GetActorForwardVector().GetSafeNormal2D();
	FVector Destination = Puller->GetActorLocation() + Forward * PullStopDistance;
	const FVector EnemyLocation = Target->GetActorLocation();
	Destination.Z = EnemyLocation.Z;

	const UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target);
	const bool bImmune = Status && Status->bImmuneToDisplacement;
	ACharacter* Enemy = Cast<ACharacter>(Target);
	UCharacterMovementComponent* EnemyMovement = Enemy ? Enemy->GetCharacterMovement() : nullptr;
	const bool bAlreadyClose = FVector::Dist2D(EnemyLocation, Destination) < 50.f;
	const bool bPulled = !bImmune && EnemyMovement && !bAlreadyClose;

	if (bPulled)
	{
		// Root Motion Source (same as Collapse): smooth, collision-aware, overrides the AI's own movement for the drag.
		TSharedPtr<FRootMotionSource_MoveToForce> Pull = MakeShared<FRootMotionSource_MoveToForce>();
		Pull->InstanceName = TEXT("ReapingChainPull");
		Pull->AccumulateMode = ERootMotionAccumulateMode::Override;
		Pull->Priority = 10;
		Pull->StartLocation = EnemyLocation;
		Pull->TargetLocation = Destination;
		Pull->Duration = HookedPullDuration;
		Pull->bRestrictSpeedToExpected = false;
		Pull->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
		Pull->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
		EnemyMovement->ApplyRootMotionSource(Pull);
	}
	OnPullTarget(Target, bPulled ? Destination : EnemyLocation, bPulled);

	// The chain stays until the enemy has arrived (or, for one that can't be moved, for the length of the yank).
	GetWorldTimerManager().SetTimer(PullTimer, this, &AWeaponProjectile::ReleaseHook, HookedPullDuration, false);
}

void AWeaponProjectile::ReleaseHook()
{
	HookedTarget.Reset();
	Destroy();
}
