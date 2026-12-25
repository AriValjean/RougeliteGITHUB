// BossStrike.cpp

#include "EnemyAI/BossStrike.h"
#include "Combat/HealthComponent.h"
#include "Combat/KnockdownComponent.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "Components/DecalComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

ABossStrike::ABossStrike()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// Pointing straight down: the decal's Z is the strike's forward, its Y the strike's right.
	Mark = CreateDefaultSubobject<UDecalComponent>(TEXT("Mark"));
	Mark->SetupAttachment(RootComponent);
	Mark->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));

	Link = CreateDefaultSubobject<UDecalComponent>(TEXT("Link"));
	Link->SetupAttachment(RootComponent);
	Link->SetVisibility(false);
}

void ABossStrike::InitStrike(const FBossMoveRow& InMove, const FDamageInfo& InHit, const FVector* LinkFrom)
{
	Move = InMove;
	HitInfo = InHit;
	bHasLink = LinkFrom != nullptr;
	LinkStart = LinkFrom ? *LinkFrom : FVector::ZeroVector;
}

void ABossStrike::BeginPlay()
{
	Super::BeginPlay();

	const bool bVisible = Move.bShowMark && Move.Shape != EBossStrikeShape::Arc && MarkMaterial;
	Mark->SetVisibility(bVisible);
	if (bVisible)
	{
		MarkMID = UMaterialInstanceDynamic::Create(MarkMaterial, this);
		// A growing ring looks like a filled circle: the outline shows its full reach, the fill grows with the edge that hits.
		const EBossStrikeShape Look = Move.Shape == EBossStrikeShape::Ring ? EBossStrikeShape::Circle : Move.Shape;
		MarkMID->SetScalarParameterValue(TEXT("Shape"), static_cast<float>(Look));
		MarkMID->SetScalarParameterValue(TEXT("Progress"), 0.f);
		Mark->SetDecalMaterial(MarkMID);
		if (Move.Shape == EBossStrikeShape::Line)
		{
			Mark->DecalSize = FVector(HitHeight, Move.Width * 0.5f, Move.Reach * 0.5f);
			Mark->SetRelativeLocation(FVector(Move.Reach * 0.5f, 0.f, 0.f));
		}
		else
		{
			Mark->DecalSize = FVector(HitHeight, Move.Reach, Move.Reach);
		}
		Mark->MarkRenderStateDirty();
	}

	const FVector ToHere = GetActorLocation() - LinkStart;
	const float LinkLength = ToHere.Size2D();
	if (bVisible && bHasLink && LinkLength > 50.f)
	{
		UMaterialInstanceDynamic* LinkMID = UMaterialInstanceDynamic::Create(MarkMaterial, this);
		LinkMID->SetScalarParameterValue(TEXT("Shape"), static_cast<float>(EBossStrikeShape::Line));
		LinkMID->SetScalarParameterValue(TEXT("Progress"), 1.f);
		Link->SetDecalMaterial(LinkMID);
		Link->DecalSize = FVector(HitHeight, 12.f, LinkLength * 0.5f);
		Link->SetWorldLocationAndRotation(LinkStart + ToHere * 0.5f, FRotator(-90.f, ToHere.Rotation().Yaw, 0.f));
		Link->SetVisibility(true);
		Link->MarkRenderStateDirty();
	}

	OnWarningStarted(Move.Shape, Move.Reach, Move.Warning);
}

void ABossStrike::SizeRing(float Radius)
{
	if (MarkMID)
	{
		MarkMID->SetScalarParameterValue(TEXT("Progress"), FMath::Clamp(Radius / FMath::Max(Move.Reach, 1.f), 0.f, 1.f));
	}
}

void ABossStrike::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bFinished)
	{
		return;
	}

	// A dead boss doesn't hit anyone anymore.
	const AEnemyCharacterBase* Boss = Cast<AEnemyCharacterBase>(GetOwner());
	if (!Boss || Boss->IsDead())
	{
		Destroy();
		return;
	}

	const float Before = Elapsed;
	Elapsed += DeltaSeconds;
	const bool bRing = Move.Shape == EBossStrikeShape::Ring;
	if (MarkMID && !bRing) // a ring only starts to fill when it starts to grow
	{
		MarkMID->SetScalarParameterValue(TEXT("Progress"), FMath::Clamp(Elapsed / FMath::Max(0.05f, Move.Warning), 0.f, 1.f));
	}
	if (Elapsed < Move.Warning)
	{
		return;
	}

	if (!bResolved)
	{
		if (!bRing)
		{
			bPlayerHit = HitPlayer(0.f, 0.f);
		}
		bResolved = true;
		OnHitMoment(Move.Shape, Move.Reach);
		// Last use of anything the boss may change: it can start its next move from here.
		FOnBossStrikeResolved Resolved = OnResolved;
		Resolved.ExecuteIfBound(bPlayerHit);
		if (!bRing)
		{
			Finish();
			return;
		}
	}

	// The ring: everything it passed since the last frame counts, so a slow frame can't make it skip the player.
	const float Speed = Move.Reach / FMath::Max(0.1f, Move.GrowTime);
	const float From = FMath::Max(0.f, Before - Move.Warning) * Speed;
	const float To = FMath::Min((Elapsed - Move.Warning) * Speed, Move.Reach);
	SizeRing(To);
	if (!bPlayerHit)
	{
		bPlayerHit = HitPlayer(From, To);
	}
	if (To >= Move.Reach)
	{
		Finish();
	}
}

void ABossStrike::Finish()
{
	bFinished = true;
	Mark->SetVisibility(false);
	Link->SetVisibility(false);
	SetLifeSpan(FMath::Max(0.05f, LingerTime));
}

void ABossStrike::GetOrigin(FVector& OutOrigin, FVector& OutDirection) const
{
	const bool bFollow = Move.Shape == EBossStrikeShape::Arc && GetOwner();
	OutOrigin = bFollow ? GetOwner()->GetActorLocation() : GetActorLocation();
	OutDirection = bFollow ? GetOwner()->GetActorForwardVector() : GetActorForwardVector();
}

bool ABossStrike::HitPlayer(float RingFrom, float RingTo)
{
	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	UHealthComponent* Health = UHealthComponent::FindHealthComponent(Player);
	FVector Origin, Direction;
	GetOrigin(Origin, Direction);
	if (!Health || FMath::Abs(Player->GetActorLocation().Z - Origin.Z) > HitHeight
		|| !IsInsideShape(Move, Origin, Direction, Player->GetActorLocation(), Player->GetSimpleCollisionRadius(), RingFrom, RingTo))
	{
		return false;
	}

	// Dashing through it: Take Damage says no, so there is no push either.
	float FinalDamage = 0.f;
	if (!Health->TakeDamage(HitInfo, FinalDamage))
	{
		return false;
	}
	if (Move.KnockdownTime > 0.f && !Health->IsDead())
	{
		if (UKnockdownComponent* Knockdown = UKnockdownComponent::FindKnockdown(Player))
		{
			Knockdown->KnockDown(Move.KnockdownTime); // before the push: it stops their movement, the push then throws them
		}
	}
	if (Move.PushDistance > 0.f && !Health->IsDead())
	{
		Push(Player, GetOwner() && Move.Aim == EBossAim::Boss ? GetOwner()->GetActorLocation() : Origin, Move.PushDistance, Move.PushLift);
	}
	OnPlayerHit.ExecuteIfBound();
	return true;
}

bool ABossStrike::IsInsideShape(const FBossMoveRow& Move, const FVector& Origin, const FVector& Direction, const FVector& Location, float BodyRadius,
	float RingFrom, float RingTo)
{
	// Half the body has to be inside, so grazing the edge of a mark is safe.
	const float Body = BodyRadius * 0.5f;
	const FVector Offset = FVector(Location.X - Origin.X, Location.Y - Origin.Y, 0.0);
	const float Distance = Offset.Size();
	const FVector Forward = Direction.GetSafeNormal2D();

	switch (Move.Shape)
	{
	case EBossStrikeShape::Line:
	{
		const float Along = FVector::DotProduct(Offset, Forward);
		const float Side = FMath::Abs(FVector::DotProduct(Offset, FVector(-Forward.Y, Forward.X, 0.0)));
		return Along >= -Body && Along <= Move.Reach + Body && Side <= Move.Width * 0.5f + Body;
	}
	case EBossStrikeShape::Ring:
		return Distance + Body >= RingFrom - Move.Width && Distance - Body <= RingTo;
	case EBossStrikeShape::Arc:
	{
		if (Distance > Move.Reach + Body)
		{
			return false;
		}
		// Right against the boss there is no meaningful angle.
		return Distance <= BodyRadius || FVector::DotProduct(Offset / Distance, Forward) >= FMath::Cos(FMath::DegreesToRadians(Move.ArcAngle * 0.5f));
	}
	default:
		return Distance <= Move.Reach + Body;
	}
}

void ABossStrike::Push(ACharacter* Character, const FVector& From, float Distance, float Lift)
{
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement || Distance <= 0.f)
	{
		return;
	}
	FVector Away = (Character->GetActorLocation() - From).GetSafeNormal2D();
	if (Away.IsNearlyZero())
	{
		Away = -Character->GetActorForwardVector();
	}
	// A low hop: the time in the air decides how fast it has to go to land Distance away.
	Lift = FMath::Max(50.f, Lift);
	const float AirTime = 2.f * Lift / FMath::Max(100.f, FMath::Abs(Movement->GetGravityZ()));
	// Characters slow down in the air: by a fixed amount (Braking) and by a share of their speed (Friction).
	// Same rules as CharacterMovementComponent::ApplyVelocityBraking.
	const double Braking = FMath::Max(0.f, Movement->BrakingDecelerationFalling);
	const double Friction = FMath::Max(0.001, static_cast<double>(FMath::Max(0.f, Movement->BrakingFrictionFactor)
		* (Movement->bUseSeparateBrakingFriction ? Movement->BrakingFriction : Movement->FallingLateralFriction)));
	const auto Travel = [&](double StartSpeed)
	{
		const double StopTime = Braking > 0.0 ? FMath::Loge(1.0 + StartSpeed * Friction / Braking) / Friction : AirTime;
		const double Time = FMath::Min(StopTime, static_cast<double>(AirTime));
		return (StartSpeed + Braking / Friction) / Friction * (1.0 - FMath::Exp(-Friction * Time)) - Braking / Friction * Time;
	};
	// Faster always means farther, so halving the range finds the speed that lands Distance away.
	double Slow = 0.0;
	double Fast = 10000.0;
	for (int32 Try = 0; Try < 20; ++Try)
	{
		const double Middle = (Slow + Fast) * 0.5;
		(Travel(Middle) < Distance ? Slow : Fast) = Middle;
	}
	const double Speed = Fast;
	Character->LaunchCharacter(Away * Speed + FVector(0.f, 0.f, Lift), true, true);
}
