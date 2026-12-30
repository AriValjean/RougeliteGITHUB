// HealthShard.cpp

#include "Loot/HealthShard.h"

#include "Combat/HealthComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/OutlineSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Loot/RoomRewardSettings.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogHealthShard, Log, All);

#define LOCTEXT_NAMESPACE "HealthShard"

AHealthShard::AHealthShard()
{
	PrimaryActorTick.bCanEverTick = true;

	Range = CreateDefaultSubobject<USphereComponent>(TEXT("Range"));
	Range->InitSphereRadius(200.f);
	Range->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Range->SetCollisionResponseToAllChannels(ECR_Ignore);
	Range->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Range->SetCanEverAffectNavigation(false);
	SetRootComponent(Range);

	Crystal = CreateDefaultSubobject<USceneComponent>(TEXT("Crystal"));
	Crystal->SetupAttachment(Range);
	Crystal->SetRelativeLocation(FVector(0.f, 0.f, 60.f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Plain(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	auto MakePart = [this](const TCHAR* Name, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Crystal);
		Part->SetStaticMesh(Mesh);
		Part->SetMaterial(0, Plain.Object);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		return Part;
	};
	TopMesh = MakePart(TEXT("TopMesh"), Cone.Object);
	TopMesh->SetRelativeTransform(FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, 25.f), FVector(0.3f, 0.3f, 0.5f)));
	BottomMesh = MakePart(TEXT("BottomMesh"), Cone.Object);
	BottomMesh->SetRelativeTransform(FTransform(FRotator(180.f, 0.f, 0.f), FVector(0.f, 0.f, -12.5f), FVector(0.3f, 0.3f, 0.25f)));

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Crystal);
	Glow->SetLightColor(FLinearColor::White);
	Glow->SetIntensity(2500.f);
	Glow->SetAttenuationRadius(250.f);
	Glow->SetCastShadows(false);
}

void AHealthShard::BeginPlay()
{
	Super::BeginPlay();
	UOutlineSubsystem::MarkActor(this, EOutlineKind::Loot);
	const FRoomRewardRow Rewards = UPathfinderRoomRewardSettings::GetRoomRewards(this);
	HealPart = bLarge ? Rewards.LargeShardHeal : Rewards.SmallShardHeal;
	Crystal->SetRelativeScale3D(FVector(bLarge ? 1.7f : 1.f));

	// Placeholder only: white, because green would disappear into the forest. A Blueprint with its own model keeps its materials.
	for (UStaticMeshComponent* Part : { TopMesh.Get(), BottomMesh.Get() })
	{
		const UMaterialInterface* Material = Part->GetMaterial(0);
		if (Material && Material->GetName() == TEXT("BasicShapeMaterial"))
		{
			Part->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 1.f, 1.f));
		}
	}
}

void AHealthShard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Crystal->AddLocalRotation(FRotator(0.f, 60.f * DeltaSeconds, 0.f));
}

FInteractionOption AHealthShard::GetInteractionOption_Implementation(AActor* Interactor)
{
	FInteractionOption Option; // no hold time: one press
	const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Interactor);
	Option.bIsAvailable = !bUsed && Health && !Health->IsDead();
	if (Option.bIsAvailable)
	{
		Option.Prompt = Health->GetHealthPercent() >= 1.f ? LOCTEXT("Full", "health is full")
			: FText::Format(LOCTEXT("Heal", "restore {0} health"), FMath::RoundToInt(Health->GetMaxHealth() * HealPart * Health->GetHealingMultiplier()));
	}
	return Option;
}

FVector AHealthShard::GetInteractionLocation_Implementation()
{
	return GetActorLocation() + FVector(0.f, 0.f, 130.f);
}

void AHealthShard::Interact_Implementation(AActor* Interactor)
{
	UHealthComponent* Health = UHealthComponent::FindHealthComponent(Interactor);
	if (bUsed || !Health || Health->IsDead() || Health->GetHealthPercent() >= 1.f)
	{
		return;
	}
	bUsed = true;

	const float Before = Health->GetCurrentHealth();
	const float Gained = Health->Heal(Health->GetMaxHealth() * HealPart) - Before;
	UE_LOG(LogHealthShard, Log, TEXT("%s: healed %.0f."), *GetName(), Gained);

	if (USoundBase* Sound = UPathfinderRoomRewardSettings::Get()->ShardUsedSound.LoadSynchronous())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
	}
	OnUsed(Interactor, Gained);
	Destroy();
}

#undef LOCTEXT_NAMESPACE
