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

DEFINE_LOG_CATEGORY_STATIC(LogWeaponProjectile, Log, All);

AWeaponProjectile::AWeaponProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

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
	Super::EndPlay(EndPlayReason);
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
	HitActors.Add(OtherActor);

	DamageTarget(OtherActor);

	// Not piercing, or pierced as many enemies as it may (Max Pierce Targets): stop here.
	const bool bPierceUsedUp = bPierceTargets && MaxPierceTargets > 0 && HitActors.Num() >= MaxPierceTargets;
	if (!bPierceTargets || bPierceUsedUp)
	{
		bFinished = true;
		OnImpact(GetActorLocation(), OtherActor);
		Destroy();
	}
}

void AWeaponProjectile::HandleStop(const FHitResult& ImpactResult)
{
	if (bFinished)
	{
		return;
	}
	bFinished = true;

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

	// Reaping Chain: drag the enemy in instead of knocking it back.
	if (bPullTarget)
	{
		if (!Health->IsDead())
		{
			PullTarget(Target);
		}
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

void AWeaponProjectile::PullTarget(AActor* Target)
{
	static const FName PullSource(TEXT("ReapingChain"));
	const AActor* Puller = GetOwner();
	UStatusEffectComponent* Status = UStatusEffectComponent::FindStatusEffects(Target);
	if (!Puller || !Target)
	{
		return;
	}

	// Destination: straight in front of the character, at the enemy's own height.
	const FVector Forward = Puller->GetActorForwardVector().GetSafeNormal2D();
	FVector Destination = Puller->GetActorLocation() + Forward * PullStopDistance;
	const FVector EnemyLocation = Target->GetActorLocation();
	Destination.Z = EnemyLocation.Z;

	// Elites / bosses can't be moved: stagger only.
	const bool bImmune = Status && Status->bImmuneToDisplacement;
	ACharacter* Enemy = Cast<ACharacter>(Target);
	UCharacterMovementComponent* EnemyMovement = Enemy ? Enemy->GetCharacterMovement() : nullptr;
	const bool bAlreadyClose = FVector::Dist2D(EnemyLocation, Destination) < 50.f;
	if (bImmune || !EnemyMovement || bAlreadyClose)
	{
		if (Status && PullStaggerDuration > 0.f)
		{
			Status->ApplyStagger(PullSource, PullStaggerDuration);
		}
		OnPullTarget(Target, EnemyLocation, false);
		return;
	}

	// Root Motion Source (same as Collapse): smooth, collision-aware, overrides the AI's own movement for the drag.
	TSharedPtr<FRootMotionSource_MoveToForce> Pull = MakeShared<FRootMotionSource_MoveToForce>();
	Pull->InstanceName = TEXT("ReapingChainPull");
	Pull->AccumulateMode = ERootMotionAccumulateMode::Override;
	Pull->Priority = 10;
	Pull->StartLocation = EnemyLocation;
	Pull->TargetLocation = Destination;
	Pull->Duration = PullDuration;
	Pull->bRestrictSpeedToExpected = false;
	Pull->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	Pull->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	EnemyMovement->ApplyRootMotionSource(Pull);

	// Stagger covers the drag plus a beat after it, so the enemy lands helpless in scythe range.
	if (Status && PullStaggerDuration > 0.f)
	{
		Status->ApplyStagger(PullSource, PullDuration + PullStaggerDuration);
	}
	OnPullTarget(Target, Destination, true);
}
