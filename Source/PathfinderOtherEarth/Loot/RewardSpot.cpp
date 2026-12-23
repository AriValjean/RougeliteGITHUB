// RewardSpot.cpp

#include "Loot/RewardSpot.h"
#include "Components/ArrowComponent.h"
#include "Components/BillboardComponent.h"
#include "Engine/World.h"

ARewardSpot::ARewardSpot()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

#if WITH_EDITORONLY_DATA
	Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (Sprite)
	{
		Sprite->SetupAttachment(Root);
	}
	Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (Arrow)
	{
		Arrow->SetupAttachment(Root);
	}
#endif
}

void ARewardSpot::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
#if WITH_EDITORONLY_DATA
	if (Arrow)
	{
		// Same colors as in the game: gold = chest, white = health shard.
		Arrow->SetArrowColor(SpotType == ERewardSpotType::Chest ? FColor(255, 190, 40) : FColor::White);
	}
#endif
}

FTransform ARewardSpot::GetRewardTransform() const
{
	FVector Location = GetActorLocation();
	FHitResult Hit;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(RewardSpot), false, this);
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Location + FVector(0.f, 0.f, 100.f), Location - FVector(0.f, 0.f, 500.f),
		FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		Location = Hit.ImpactPoint;
	}
	return FTransform(FRotator(0.f, GetActorRotation().Yaw, 0.f), Location);
}
