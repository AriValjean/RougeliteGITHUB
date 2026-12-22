// ArenaTrigger.cpp

#include "RoomFlow/ArenaTrigger.h"
#include "RoomFlow/RoomDirector.h"
#include "Components/BoxComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogArenaTrigger, Log, All);

AArenaTrigger::AArenaTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->InitBoxExtent(FVector(200.f, 1000.f, 600.f));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision); // must never stop a shot, a step or the camera
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	Box->ShapeColor = FColor::Red;
	RootComponent = Box;
}

void AArenaTrigger::BeginPlay()
{
	Super::BeginPlay();
	GetWorldTimerManager().SetTimer(CheckTimer, this, &AArenaTrigger::CheckPlayer, 0.1f, true);
}

void AArenaTrigger::CheckPlayer()
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		bHasLastLocation = false;
		return;
	}

	const FVector Location = Player->GetActorLocation();
	const FVector From = bHasLastLocation ? LastPlayerLocation : Location;
	LastPlayerLocation = Location;
	bHasLastLocation = true;

	if (CrossesBox(Box->GetComponentTransform(), Box->GetUnscaledBoxExtent(), From, Location))
	{
		Enter();
	}
}

bool AArenaTrigger::CrossesBox(const FTransform& BoxTransform, const FVector& Extent, const FVector& From, const FVector& To)
{
	// Work in the box's own space, so a rotated or scaled trigger is just a box around zero.
	const FVector Start = BoxTransform.InverseTransformPosition(From);
	const FVector End = BoxTransform.InverseTransformPosition(To);
	const FBox Bounds(-Extent, Extent);
	return Bounds.IsInsideOrOn(End) || (!Start.Equals(End) && FMath::LineBoxIntersection(Bounds, Start, End, End - Start));
}

void AArenaTrigger::Enter()
{
	if (bEntered)
	{
		return;
	}
	bEntered = true;
	GetWorldTimerManager().ClearTimer(CheckTimer);

	// The director in the same level, so this keeps working once rooms are streamed in next to each other.
	for (TActorIterator<ARoomDirector> It(GetWorld()); It; ++It)
	{
		if (It->GetLevel() == GetLevel())
		{
			UE_LOG(LogArenaTrigger, Log, TEXT("%s: player entered the arena."), *GetName());
			It->NotifyArenaEntered();
			OnArenaEntered();
			return;
		}
	}
	UE_LOG(LogArenaTrigger, Warning, TEXT("%s: no Room Director in this level, so nothing starts."), *GetName());
}
