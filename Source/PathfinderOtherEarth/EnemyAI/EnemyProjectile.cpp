// EnemyProjectile.cpp

#include "EnemyAI/EnemyProjectile.h"
#include "Combat/HealthComponent.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogEnemyProjectile, Log, All);

AEnemyProjectile::AEnemyProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(18.f);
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
	Mesh->SetCastShadow(false);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->ProjectileGravityScale = 0.f;
	Movement->bRotationFollowsVelocity = true;
	Movement->bAutoActivate = false; // launched in Begin Play
}

void AEnemyProjectile::InitShot(const FDamageInfo& Hit, const FVector& Direction)
{
	HitInfo = Hit;
	ShotDirection = Direction.GetSafeNormal();
	if (ShotDirection.IsNearlyZero())
	{
		ShotDirection = GetActorForwardVector();
	}
	bInitialized = true;
}

void AEnemyProjectile::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	Collision->OnComponentBeginOverlap.AddDynamic(this, &AEnemyProjectile::HandleOverlap);
	Movement->OnProjectileStop.AddDynamic(this, &AEnemyProjectile::HandleStop);
}

void AEnemyProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (!bInitialized)
	{
		UE_LOG(LogEnemyProjectile, Warning, TEXT("%s wasn't fired by an enemy attack. Destroying it."), *GetName());
		Destroy();
		return;
	}

	Collision->SetSphereRadius(HitRadius);

	// Weapons and props that characters carry must not stop the shot.
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		TArray<AActor*> Attached;
		It->GetAttachedActors(Attached, true, true);
		for (AActor* Actor : Attached)
		{
			Collision->IgnoreActorWhenMoving(Actor, true);
		}
	}

	const float SafeSpeed = FMath::Max(1.f, Speed);
	SetLifeSpan(FMath::Max(0.1f, MaxDistance / SafeSpeed));
	SetActorRotation(ShotDirection.Rotation());
	Movement->InitialSpeed = SafeSpeed;
	Movement->MaxSpeed = SafeSpeed;
	Movement->Velocity = ShotDirection * SafeSpeed;
	Movement->Activate(true);
}

void AEnemyProjectile::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Same rule as melee swings: anything with health that isn't an enemy.
	if (!bInitialized || bFinished || !OtherActor || OtherActor->IsA<AEnemyCharacterBase>())
	{
		return;
	}
	UHealthComponent* Health = UHealthComponent::FindHealthComponent(OtherActor);
	if (!Health || Health->IsDead())
	{
		return;
	}

	// Dodging through a shot (i-frames) lets it fly on instead of eating it.
	float FinalDamage = 0.f;
	if (Health->TakeDamage(HitInfo, FinalDamage))
	{
		Finish(OtherActor);
	}
}

void AEnemyProjectile::HandleStop(const FHitResult& ImpactResult)
{
	Finish(nullptr);
}

void AEnemyProjectile::Finish(AActor* HitActor)
{
	if (bFinished)
	{
		return;
	}
	bFinished = true;
	OnImpact(GetActorLocation(), HitActor);
	Destroy();
}
