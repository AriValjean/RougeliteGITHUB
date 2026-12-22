// DialogueComponent.cpp

#include "Story/DialogueComponent.h"

#include "Components/WidgetComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Story/DialogueSubsystem.h"
#include "Story/DialogueWidget.h"
#include "Story/StorySettings.h"
#include "TimerManager.h"

void UDialogueComponent::BeginPlay()
{
	Super::BeginPlay();

	UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this);
	if (!bShowMarker || !Dialogue || !GetOwner()->GetRootComponent())
	{
		return;
	}

	Marker = NewObject<UWidgetComponent>(GetOwner(), TEXT("DialogueMarker"));
	Marker->SetWidgetSpace(EWidgetSpace::Screen);
	Marker->SetDrawAtDesiredSize(true);
	Marker->SetWidgetClass(UPathfinderDialogueMarker::StaticClass());
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetupAttachment(GetOwner()->GetRootComponent());
	Marker->SetUsingAbsoluteRotation(true);
	Marker->SetUsingAbsoluteScale(true);
	Marker->RegisterComponent();
	Marker->SetWorldLocation(GetOwner()->GetActorLocation() + FVector(0.f, 0.f, MarkerHeight));
	Marker->SetVisibility(false);

	Dialogue->OnConversationStarted.AddDynamic(this, &ThisClass::HandleDialogueEvent);
	Dialogue->OnConversationEnded.AddDynamic(this, &ThisClass::HandleDialogueEvent);

	// What an NPC can say also depends on things that change without an event (class, lore, runs), so look twice a second.
	GetWorld()->GetTimerManager().SetTimer(RefreshTimer, this, &ThisClass::RefreshMarker, 0.5f, true, 0.1f);
}

void UDialogueComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RefreshTimer);
	}
	if (UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this))
	{
		Dialogue->OnConversationStarted.RemoveAll(this);
		Dialogue->OnConversationEnded.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

void UDialogueComponent::HandleDialogueEvent(FName, FName)
{
	RefreshMarker();
}

void UDialogueComponent::RefreshMarker()
{
	const UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	const bool bNear = Pawn && FVector::DistSquared(Pawn->GetActorLocation(), GetOwner()->GetActorLocation()) < FMath::Square(MarkerDistance);
	if (Marker)
	{
		Marker->SetVisibility(bNear && Dialogue && !Dialogue->IsTalking() && Dialogue->HasNewConversation(Speaker));
	}
}

bool UDialogueComponent::HasSomethingNew() const
{
	const UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this);
	return Dialogue && Dialogue->HasNewConversation(Speaker);
}

bool UDialogueComponent::TryTalk(AActor* Interactor, FSimpleDelegate OnDone)
{
	UDialogueSubsystem* Dialogue = UDialogueSubsystem::Get(this);
	const APawn* Pawn = Cast<APawn>(Interactor);
	APlayerController* Player = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!Dialogue || !Player || Speaker.IsNone())
	{
		return false;
	}
	const FName Conversation = Dialogue->FindConversation(Speaker, bSmallTalkWhenNothingNew);
	return !Conversation.IsNone() && Dialogue->StartConversation(Conversation, Player, MoveTemp(OnDone));
}

TArray<FName> UDialogueComponent::GetSpeakerOptions()
{
	const UDataTable* Table = UPathfinderStorySettings::Get()->SpeakerTable.LoadSynchronous();
	return Table ? Table->GetRowNames() : TArray<FName>();
}
