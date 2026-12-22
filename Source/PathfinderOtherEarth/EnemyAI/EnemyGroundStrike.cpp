// EnemyGroundStrike.cpp

#include "EnemyAI/EnemyGroundStrike.h"
#include "Combat/HealthComponent.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "Components/DecalComponent.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

AEnemyGroundStrike::AEnemyGroundStrike()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Mark = CreateDefaultSubobject<UDecalComponent>(TEXT("Mark"));
	Mark->SetupAttachment(RootComponent);
	Mark->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f)); // projects straight down
}

void AEnemyGroundStrike::InitStrike(const FDamageInfo& Hit, float InRadius, float InDelay)
{
	HitInfo = Hit;
	Radius = FMath::Max(10.f, InRadius);
	Delay = FMath::Max(0.05f, InDelay);
}

void AEnemyGroundStrike::BeginPlay()
{
	Super::BeginPlay();

	Mark->DecalSize = FVector(HitHeight, Radius, Radius);
	Mark->MarkRenderStateDirty();
	if (MarkMaterial)
	{
		MarkMID = UMaterialInstanceDynamic::Create(MarkMaterial, this);
		Mark->SetDecalMaterial(MarkMID);
	}
	Mark->SetVisibility(MarkMaterial != nullptr);

	OnMarked(Radius, Delay);
#if ENABLE_DRAW_DEBUG
	if (bDrawDebugMark)
	{
		DrawDebugCircle(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, 8.f), Radius, 48, FColor::Red, false, Delay, 0, 8.f,
			FVector::ForwardVector, FVector::RightVector, false);
	}
#endif
	GetWorldTimerManager().SetTimer(StrikeTimer, this, &AEnemyGroundStrike::Strike, Delay, false);
}

void AEnemyGroundStrike::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	if (MarkMID)
	{
		MarkMID->SetScalarParameterValue(TEXT("Progress"), FMath::Clamp(Elapsed / Delay, 0.f, 1.f));
	}
}

bool AEnemyGroundStrike::IsInsideMark(const FVector& Center, float MarkRadius, float MaxHeight, const FVector& Location, float BodyRadius)
{
	return FMath::Abs(Location.Z - Center.Z) <= MaxHeight && FVector::Dist2D(Center, Location) <= MarkRadius + BodyRadius * 0.5f;
}

void AEnemyGroundStrike::Strike()
{
	const FVector Center = GetActorLocation();

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyGroundStrike), false, this);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Radius + HitHeight), Params);

	TArray<AActor*> AlreadyHit;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target || Target->IsA<AEnemyCharacterBase>() || AlreadyHit.Contains(Target)
			|| !IsInsideMark(Center, Radius, HitHeight, Target->GetActorLocation(), Target->GetSimpleCollisionRadius()))
		{
			continue;
		}
		AlreadyHit.Add(Target);
		if (UHealthComponent* Health = UHealthComponent::FindHealthComponent(Target))
		{
			float FinalDamage = 0.f;
			Health->TakeDamage(HitInfo, FinalDamage);
		}
	}

	Mark->SetVisibility(false);
	OnStrike(Radius);
	SetLifeSpan(FMath::Max(0.05f, LingerTime));
}
