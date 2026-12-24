// ExitSymbol.cpp

#include "Guidance/ExitSymbol.h"

#include "Blueprint/WidgetTree.h"
#include "Components/ArrowComponent.h"
#include "Components/Image.h"
#include "Components/PointLightComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Guidance/GuidanceSettings.h"
#include "Kismet/GameplayStatics.h"
#include "RoomFlow/RoomFlowSubsystem.h"
#include "RoomFlow/RoomPortal.h"
#include "Story/StorySettings.h"
#include "UI/PathfinderCodeLook.h"

DEFINE_LOG_CATEGORY_STATIC(LogExitSymbol, Log, All);

// ---------------------------------------------------------------- Widget

TSharedRef<SWidget> UExitSymbolWidget::RebuildWidget()
{
	Build();
	return Super::RebuildWidget();
}

void UExitSymbolWidget::Build()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
		WidgetTree->RootWidget = Column;

		IconImage = WidgetTree->ConstructWidget<UImage>();
		Column->AddChildToVerticalBox(IconImage)->SetHorizontalAlignment(HAlign_Center);

		NameText = WidgetTree->ConstructWidget<UTextBlock>();
		NameText->SetFont(PathfinderCodeLook::Font(UPathfinderStorySettings::Get()->NameFont, 40.f, TEXT("Bold")));
		NameText->SetJustification(ETextJustify::Center);
		NameText->SetShadowOffset(FVector2D(2.f, 2.f));
		NameText->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
		NameText->SetVisibility(ESlateVisibility::Hidden);
		Column->AddChildToVerticalBox(NameText)->SetHorizontalAlignment(HAlign_Center);
	}
}

void UExitSymbolWidget::SetSymbol(UTexture2D* InIcon, const FText& Name, const FLinearColor& Color)
{
	Build(); // the actor sets the symbol before the widget is drawn for the first time
	if (!IconImage || !NameText)
	{
		return;
	}
	// The size goes into the brush: SetDesiredSizeOverride is lost when the widget hasn't been drawn yet, and a symbol that
	// is lit at the start of the level (the merchant's) would then show at the default 32 pixels.
	FSlateBrush Brush = IconImage->GetBrush();
	Brush.SetResourceObject(InIcon);
	Brush.ImageSize = FVector2D(IconPixels);
	IconImage->SetBrush(Brush);
	IconImage->SetColorAndOpacity(Color);
	IconImage->SetVisibility(InIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	NameText->SetText(Name);
	NameText->SetColorAndOpacity(Color);
}

void UExitSymbolWidget::SetNameVisible(bool bVisible)
{
	if (NameText)
	{
		NameText->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
}

// ---------------------------------------------------------------- Actor

AExitSymbol::AExitSymbol()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Board = CreateDefaultSubobject<UWidgetComponent>(TEXT("Board"));
	Board->SetupAttachment(Root);
	Board->SetWidgetSpace(EWidgetSpace::World);
	Board->SetWidgetClass(UExitSymbolWidget::StaticClass());
	Board->SetDrawSize(FVector2D(UExitSymbolWidget::WidthPixels, UExitSymbolWidget::HeightPixels));
	// The middle of the picture, not of the whole widget, sits on the actor.
	Board->SetPivot(FVector2D(0.5, 0.5 * UExitSymbolWidget::IconPixels / UExitSymbolWidget::HeightPixels));
	Board->SetBlendMode(EWidgetBlendMode::Transparent);
	Board->SetWindowFocusable(false);
	Board->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Board->SetCastShadow(false);
	Board->SetCanEverAffectNavigation(false);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetCastShadows(false);

#if WITH_EDITORONLY_DATA
	Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (Arrow)
	{
		Arrow->SetupAttachment(Root);
		Arrow->ArrowColor = FColor::Cyan;
		Arrow->ArrowSize = 3.f;
	}
#endif
}

void AExitSymbol::BeginPlay()
{
	Super::BeginPlay();
	Numbers = UPathfinderGuidanceSettings::GetNumbers();
	SetActorHiddenInGame(true);

	if (FixedSymbol != EGuideSymbol::None)
	{
		Light(FixedSymbol, UPathfinderGuidanceSettings::LoadSymbol(FixedSymbol), FixedName);
		return;
	}

	for (TActorIterator<ARoomPortal> It(GetWorld()); It; ++It)
	{
		if (It->GetLevel() == GetLevel() && !It->StartsRun() && It->GetPortalIndex() == PortalIndex)
		{
			Portal = *It;
			break;
		}
	}

	if (URoomFlowSubsystem* RoomFlow = GetGameInstance()->GetSubsystem<URoomFlowSubsystem>())
	{
		RoomFlow->OnPortalsReady.AddUniqueDynamic(this, &AExitSymbol::HandlePortalsReady);
		if (RoomFlow->IsCurrentRoomCleared())
		{
			HandlePortalsReady(RoomFlow->GetPortalOptions());
		}
	}
}

void AExitSymbol::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The subsystem outlives this level.
	const UGameInstance* GI = GetGameInstance();
	if (URoomFlowSubsystem* RoomFlow = GI ? GI->GetSubsystem<URoomFlowSubsystem>() : nullptr)
	{
		RoomFlow->OnPortalsReady.RemoveDynamic(this, &AExitSymbol::HandlePortalsReady);
	}
	Super::EndPlay(EndPlayReason);
}

EGuideSymbol AExitSymbol::GetSymbolFor(const FPortalOption& Option)
{
	if (Option.bEndsRun)
	{
		return EGuideSymbol::Camp;
	}
	if (Option.bAdvancesStage)
	{
		return EGuideSymbol::NextStage;
	}
	if (Option.bEntersCave)
	{
		return EGuideSymbol::Cave;
	}
	switch (Option.RoomType)
	{
	case ERoomType::Shop:	return EGuideSymbol::Shop;
	case ERoomType::Boss:	return EGuideSymbol::Boss;
	case ERoomType::Elite:	return EGuideSymbol::Elite;
	case ERoomType::NPC:	return EGuideSymbol::Encounter;
	default:				return EGuideSymbol::Combat;
	}
}

void AExitSymbol::HandlePortalsReady(const TArray<FPortalOption>& Options)
{
	const FPortalOption* Mine = FPortalOption::Find(Options, PortalIndex);
	if (bLit || !Mine)
	{
		return; // the run doesn't offer this exit: it stays dark
	}
	if (!Portal.IsValid())
	{
		UE_LOG(LogExitSymbol, Warning, TEXT("%s: no portal with Portal Index %d in this level, so it stays dark."), *GetName(), PortalIndex);
		return;
	}

	const FPortalOption& Option = *Mine;
	const EGuideSymbol NewSymbol = GetSymbolFor(Option);
	UTexture2D* OwnIcon = Option.EncounterIcon.LoadSynchronous(); // elites and bosses can have their own
	Light(NewSymbol, OwnIcon ? OwnIcon : UPathfinderGuidanceSettings::LoadSymbol(NewSymbol), ARoomPortal::GetOptionName(Option));
}

void AExitSymbol::Light(EGuideSymbol NewSymbol, UTexture2D* NewIcon, const FText& Name)
{
	bLit = true;
	Symbol = NewSymbol;
	Icon = NewIcon;
	if (!Icon)
	{
		UE_LOG(LogExitSymbol, Warning, TEXT("%s: no picture for symbol '%s'. Set it in Project Settings, Game, Guidance."), *GetName(), *UEnum::GetValueAsString(Symbol));
	}

	const FLinearColor Color = UPathfinderGuidanceSettings::Get()->ExitColor;
	if (UExitSymbolWidget* Widget = Cast<UExitSymbolWidget>(Board->GetUserWidgetObject()))
	{
		Widget->SetSymbol(Icon, Name, Color);
	}
	Board->SetRelativeScale3D(FVector(Numbers.SymbolSize / UExitSymbolWidget::IconPixels));
	Board->SetTintColorAndOpacity(FLinearColor(Numbers.SymbolBrightness, Numbers.SymbolBrightness, Numbers.SymbolBrightness, 1.f));

	Glow->SetLightColor(Color);
	Glow->SetIntensity(Numbers.LightIntensity);
	Glow->SetAttenuationRadius(Numbers.LightRadius);
	Glow->SetVisibility(Numbers.LightIntensity > 0.f);

	SetActorHiddenInGame(false);
	SetActorTickEnabled(true);
	OnLit(Symbol);
}

FVector AExitSymbol::GetGuideLocation(const FVector& PlayerLocation) const
{
	const ARoomPortal* Target = Portal.Get();
	return Target && FGuidanceMath::IsInPassage(PlayerLocation, GetActorLocation(), GetActorForwardVector(), Target->GetActorLocation())
		? Target->GetActorLocation() : GetActorLocation();
}

void AExitSymbol::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		Board->SetWorldRotation((Camera->GetCameraLocation() - Board->GetComponentLocation()).Rotation());
	}

	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const bool bClose = Player && FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) <= Numbers.NameDistance;
	if (bClose != bNameVisible)
	{
		bNameVisible = bClose;
		if (UExitSymbolWidget* Widget = Cast<UExitSymbolWidget>(Board->GetUserWidgetObject()))
		{
			Widget->SetNameVisible(bClose);
		}
	}
}
