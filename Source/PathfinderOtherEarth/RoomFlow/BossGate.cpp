// BossGate.cpp

#include "RoomFlow/BossGate.h"
#include "RoomFlow/RoomDirector.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogBossGate, Log, All);

ABossGate::ABossGate()
{
	PrimaryActorTick.bCanEverTick = false;

	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->InitBoxExtent(FVector(50.f, 400.f, 600.f));
	// World Static, so dashes, blinks and enemy paths treat it like any wall.
	Blocker->SetCollisionObjectType(ECC_WorldStatic);
	Blocker->SetCollisionResponseToAllChannels(ECR_Ignore);
	Blocker->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Blocker->SetGenerateOverlapEvents(false);
	Blocker->SetCanEverAffectNavigation(false);
	RootComponent = Blocker;

	Wall = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Wall"));
	Wall->SetupAttachment(Blocker);
	Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Wall->SetCanEverAffectNavigation(false);
	Wall->SetCastShadow(false);
}

void ABossGate::BeginPlay()
{
	Super::BeginPlay();
	Apply();

	for (TActorIterator<ARoomDirector> It(GetWorld()); It; ++It)
	{
		if (It->GetLevel() == GetLevel())
		{
			It->OnArenaEntered.AddUniqueDynamic(this, &ABossGate::HandleArenaEntered);
			It->OnRoomCleared.AddUniqueDynamic(this, &ABossGate::HandleRoomCleared);
			return;
		}
	}
	UE_LOG(LogBossGate, Warning, TEXT("%s: no Room Director in this level, so it never closes."), *GetName());
}

void ABossGate::HandleArenaEntered()
{
	SetClosed(true);
}

void ABossGate::HandleRoomCleared()
{
	SetClosed(false);
}

void ABossGate::SetClosed(bool bNewClosed)
{
	if (bClosed == bNewClosed)
	{
		return;
	}
	bClosed = bNewClosed;
	Apply();
	if (bClosed)
	{
		OnGateClosed();
	}
	else
	{
		OnGateOpened();
	}
}

void ABossGate::Apply()
{
	Blocker->SetCollisionEnabled(bClosed ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Wall->SetVisibility(bClosed, true);
}
