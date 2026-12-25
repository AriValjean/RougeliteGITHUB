// BossDebugText.cpp

#include "EnemyAI/BossDebugText.h"
#include "Combat/HealthComponent.h"
#include "Enemies/EnemyInfoComponent.h"
#include "EnemyAI/BossFightComponent.h"
#include "EnemyAI/BossTypes.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "CanvasItem.h"
#include "Debug/DebugDrawService.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogBossText, Log, All);

static TAutoConsoleVariable<int32> CVarBossDebugText(
	TEXT("Boss.DebugText"),
	1,
	TEXT("1 = show in the top left corner what every boss and elite is casting and whether it hit. 0 = hide it."),
	ECVF_Cheat);

namespace
{
	constexpr int32 MaxLines = 6;

	/** A hit that lands on the last frame still counts. */
	constexpr double ResultDelay = 0.1;

	const FLinearColor HeaderColor(1.f, 1.f, 1.f);
	const FLinearColor CurrentColor(1.f, 0.85f, 0.2f);
	const FLinearColor NoteColor(0.75f, 0.65f, 1.f);
	const FLinearColor HitColor(1.f, 0.35f, 0.3f);
	const FLinearColor MissColor(0.45f, 1.f, 0.5f);
	const FLinearColor PlainColor(0.8f, 0.8f, 0.8f);
}

// ======================================================================
// Setup
// ======================================================================

UBossDebugTextSubsystem* UBossDebugTextSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBossDebugTextSubsystem>() : nullptr;
}

bool UBossDebugTextSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
#if UE_BUILD_SHIPPING
	return false;
#else
	return Super::ShouldCreateSubsystem(Outer);
#endif
}

bool UBossDebugTextSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBossDebugTextSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	DrawHandle = UDebugDrawService::Register(TEXT("Game"), FDebugDrawDelegate::CreateUObject(this, &UBossDebugTextSubsystem::Draw));
}

void UBossDebugTextSubsystem::Deinitialize()
{
	UDebugDrawService::Unregister(DrawHandle);
	DrawHandle.Reset();
	Super::Deinitialize();
}

TStatId UBossDebugTextSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBossDebugTextSubsystem, STATGROUP_Tickables);
}

double UBossDebugTextSubsystem::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

// ======================================================================
// Reports
// ======================================================================

UBossDebugTextSubsystem::FEnemyLog& UBossDebugTextSubsystem::FindOrAddLog(const AEnemyCharacterBase* Enemy)
{
	if (FEnemyLog* Found = Logs.FindByPredicate([Enemy](const FEnemyLog& Log) { return Log.Enemy == Enemy; }))
	{
		return *Found;
	}
	FEnemyLog& Log = Logs.AddDefaulted_GetRef();
	Log.Enemy = Enemy;
	Log.FightStart = Now();
	return Log;
}

void UBossDebugTextSubsystem::AddLine(FEnemyLog& Log, FLine&& Line)
{
	// A new line pushes the older ones down, so their results are written to the log first.
	if (Log.Lines.Num() >= MaxLines)
	{
		LogLine(Log, Log.Lines.Last());
		Log.Lines.Pop();
	}
	Line.Start = Now();
	Log.Lines.Insert(MoveTemp(Line), 0);
}

void UBossDebugTextSubsystem::ReportMove(const AEnemyCharacterBase* Enemy, FName Move, const FBossMoveRow& Row, int32 Number, int32 Count)
{
	if (!Enemy)
	{
		return;
	}
	FLine Line;
	Line.Text = MakeReadable(Move);
	Line.Place = Count > 1 ? FString::Printf(TEXT(" (%d of %d)"), Number, Count) : FString();
	Line.FirstHit = Now() + Row.Warning;
	Line.Interval = Row.Interval;
	Line.HitCount = FMath::Max(1, Row.Count);
	// A ring can still hit while it grows.
	Line.Certain = Line.FirstHit + (Line.HitCount - 1) * Row.Interval + (Row.Shape == EBossStrikeShape::Ring ? Row.GrowTime : 0.f) + ResultDelay;
	Line.bMove = true;
	Line.bFollowed = true;
	AddLine(FindOrAddLog(Enemy), MoveTemp(Line));
}

void UBossDebugTextSubsystem::ReportAttack(const AEnemyCharacterBase* Enemy, FName Attack, float Warning)
{
	if (!Enemy)
	{
		return;
	}
	FLine Line;
	Line.Text = MakeReadable(Attack);
	Line.FirstHit = Now() + Warning;
	Line.Certain = Line.FirstHit;
	Line.bMove = true;
	AddLine(FindOrAddLog(Enemy), MoveTemp(Line));
}

void UBossDebugTextSubsystem::ReportCutShort(const AEnemyCharacterBase* Enemy)
{
	FEnemyLog* Log = Logs.FindByPredicate([Enemy](const FEnemyLog& Other) { return Other.Enemy == Enemy; });
	if (!Log)
	{
		return;
	}
	if (FLine* Line = Log->Lines.FindByPredicate([](const FLine& Other) { return Other.bMove; }); Line && Now() < Line->Certain)
	{
		Line->bCutShort = true;
		Line->Certain = Now();
	}
}

void UBossDebugTextSubsystem::ReportNote(const AEnemyCharacterBase* Enemy, const FString& Text)
{
	if (!Enemy)
	{
		return;
	}
	FLine Line;
	Line.Text = Text;
	AddLine(FindOrAddLog(Enemy), MoveTemp(Line));
}

void UBossDebugTextSubsystem::HandlePlayerDamaged(const FDamageInfo& DamageInfo, float FinalDamage)
{
	const AActor* Attacker = DamageInfo.Instigator;
	FEnemyLog* Log = Attacker ? Logs.FindByPredicate([Attacker](const FEnemyLog& Other) { return Other.Enemy.Get() == Attacker; }) : nullptr;
	if (FLine* Line = Log ? Log->Lines.FindByPredicate([](const FLine& Other) { return Other.bMove; }) : nullptr; Line && Line->bFollowed)
	{
		++Line->PlayerHits;
	}
}

// ======================================================================
// Every frame
// ======================================================================

void UBossDebugTextSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UHealthComponent* Current = UHealthComponent::FindHealthComponent(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Current && PlayerHealth.Get() != Current)
	{
		Current->OnDamaged.AddUniqueDynamic(this, &UBossDebugTextSubsystem::HandlePlayerDamaged);
		PlayerHealth = Current;
	}

	for (int32 Index = Logs.Num() - 1; Index >= 0; --Index)
	{
		FEnemyLog& Log = Logs[Index];
		const bool bGone = !Log.Enemy.IsValid();
		for (int32 LineIndex = Log.Lines.Num() - 1; LineIndex >= 0; --LineIndex) // oldest first
		{
			FLine& Line = Log.Lines[LineIndex];
			if (bGone || !Line.bMove || Now() >= Line.Certain)
			{
				LogLine(Log, Line);
			}
		}
		if (bGone)
		{
			Logs.RemoveAt(Index);
		}
	}
}

// ======================================================================
// Text
// ======================================================================

FString UBossDebugTextSubsystem::MakeReadable(FName Name)
{
	FString Text = Name.ToString();
	int32 Underscore = INDEX_NONE;
	if (Text.FindLastChar(TEXT('_'), Underscore))
	{
		Text.RightChopInline(Underscore + 1);
	}
	return FName::NameToDisplayString(Text, false);
}

FString UBossDebugTextSubsystem::GetTime(const FEnemyLog& Log, const FLine& Line) const
{
	const int32 Seconds = FMath::Max(0, FMath::FloorToInt32(Line.Start - Log.FightStart));
	return FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60);
}

FString UBossDebugTextSubsystem::GetResult(const FLine& Line) const
{
	if (!Line.bMove)
	{
		return FString();
	}
	const FString Hit = Line.PlayerHits > 1 ? FString::Printf(TEXT("HIT YOU x%d"), Line.PlayerHits) : FString(TEXT("HIT YOU"));
	if (Line.bCutShort)
	{
		return Line.PlayerHits > 0 ? Hit + TEXT(", cut short") : FString(TEXT("cut short"));
	}
	if (!Line.bFollowed)
	{
		return FString();
	}
	if (Line.PlayerHits > 0)
	{
		return Hit;
	}
	return Now() < Line.Certain ? FString(TEXT("...")) : FString(TEXT("dodged"));
}

void UBossDebugTextSubsystem::LogLine(const FEnemyLog& Log, FLine& Line) const
{
	if (Line.bLogged)
	{
		return;
	}
	Line.bLogged = true;
	const AEnemyCharacterBase* Enemy = Log.Enemy.Get();
	UE_LOG(LogBossText, Log, TEXT("[%s] %s: %s%s  %s"), *GetTime(Log, Line), Enemy ? *Enemy->GetName() : TEXT("(gone)"), *Line.Text, *Line.Place, *GetResult(Line));
}

FString UBossDebugTextSubsystem::GetHeader(const FEnemyLog& Log) const
{
	const AEnemyCharacterBase* Enemy = Log.Enemy.Get();
	if (!Enemy)
	{
		return FString();
	}
	const UEnemyInfoComponent* Info = Enemy->FindComponentByClass<UEnemyInfoComponent>();
	const FString Name = Info ? Info->GetDisplayName().ToString() : FString();
	FString Text = (Name.IsEmpty() ? Enemy->GetName() : Name).ToUpper();
	const UBossFightComponent* Fight = Enemy->FindComponentByClass<UBossFightComponent>();
	if (Fight)
	{
		Text += FString::Printf(TEXT("   Phase %d"), Fight->GetPhase());
	}
	const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Enemy);
	if (Health && Health->GetMaxHealth() > 0.f)
	{
		Text += FString::Printf(TEXT("   Health %d%%"), FMath::CeilToInt32(100.f * Health->GetCurrentHealth() / Health->GetMaxHealth()));
	}
	if (Fight)
	{
		Text += FString::Printf(TEXT("   Push meter %d%%"), FMath::RoundToInt32(100.f * Fight->GetPressure()));
	}
	return Text;
}

FString UBossDebugTextSubsystem::GetCurrent(const FEnemyLog& Log) const
{
	const AEnemyCharacterBase* Enemy = Log.Enemy.Get();
	const UHealthComponent* Health = UHealthComponent::FindHealthComponent(Enemy);
	if (Health && Health->IsDead())
	{
		return TEXT("NOW: defeated");
	}

	const FLine* Move = Log.Lines.FindByPredicate([](const FLine& Other) { return Other.bMove; });
	if (Move && !Move->bCutShort)
	{
		for (int32 Hit = 0; Hit < Move->HitCount; ++Hit)
		{
			const double Left = Move->FirstHit + Hit * Move->Interval - Now();
			if (Left > 0.0)
			{
				const FString Which = Move->HitCount > 1 ? FString::Printf(TEXT("hit %d of %d"), Hit + 1, Move->HitCount) : FString(TEXT("hits"));
				return FString::Printf(TEXT("NOW: %s%s, %s in %.1f s"), *Move->Text, *Move->Place, *Which, Left);
			}
		}
	}

	const UBossFightComponent* Fight = Enemy ? Enemy->FindComponentByClass<UBossFightComponent>() : nullptr;
	switch (Fight ? Fight->GetState() : EBossState::Ready)
	{
	case EBossState::Starting:    return TEXT("NOW: waking up");
	case EBossState::Opening:     return TEXT("NOW: open, safe to attack");
	case EBossState::PhaseChange: return TEXT("NOW: phase change, can't be hurt");
	case EBossState::Move:        return Move ? FString::Printf(TEXT("NOW: %s%s"), *Move->Text, *Move->Place) : FString(TEXT("NOW: attacking"));
	default:                      return TEXT("NOW: no attack");
	}
}

TArray<FString> UBossDebugTextSubsystem::GetLines(const AEnemyCharacterBase* Enemy) const
{
	TArray<FString> Out;
	if (const FEnemyLog* Log = Logs.FindByPredicate([Enemy](const FEnemyLog& Other) { return Other.Enemy == Enemy; }))
	{
		for (const FLine& Line : Log->Lines)
		{
			Out.Add(FString::Printf(TEXT("%s  %s%s  %s"), *GetTime(*Log, Line), *Line.Text, *Line.Place, *GetResult(Line)).TrimEnd());
		}
	}
	return Out;
}

void UBossDebugTextSubsystem::Draw(UCanvas* Canvas, APlayerController* PlayerController)
{
	// Every play window calls this: only draw in our own world.
	if (!Canvas || !GEngine || Logs.IsEmpty() || CVarBossDebugText.GetValueOnGameThread() == 0
		|| (PlayerController && PlayerController->GetWorld() != GetWorld()))
	{
		return;
	}
	UFont* Font = GEngine->GetMediumFont();
	if (!Font)
	{
		return;
	}

	TArray<TPair<FString, FLinearColor>> Rows;
	for (const FEnemyLog& Log : Logs)
	{
		if (!Log.Enemy.IsValid())
		{
			continue;
		}
		if (!Rows.IsEmpty())
		{
			Rows.Emplace(FString(), PlainColor);
		}
		Rows.Emplace(GetHeader(Log), HeaderColor);
		Rows.Emplace(GetCurrent(Log), CurrentColor);
		for (const FLine& Line : Log.Lines)
		{
			const bool bMissed = Line.bFollowed && !Line.bCutShort && Now() >= Line.Certain;
			Rows.Emplace(FString::Printf(TEXT("%s  %s%s   %s"), *GetTime(Log, Line), *Line.Text, *Line.Place, *GetResult(Line)),
				!Line.bMove ? NoteColor : Line.PlayerHits > 0 ? HitColor : bMissed ? MissColor : PlainColor);
		}
	}

	// The same size on every resolution.
	const float Scale = FMath::Max(0.75f, Canvas->ClipY / 1080.f * 1.5f);
	const float RowHeight = Font->GetMaxCharHeight() * Scale * 1.1f;
	const float Margin = 10.f * Scale;
	float Width = 0.f;
	for (const TPair<FString, FLinearColor>& Row : Rows)
	{
		Width = FMath::Max(Width, Font->GetStringSize(*Row.Key) * Scale);
	}

	FCanvasTileItem Back(FVector2D(Margin, Margin), FVector2D(Width + Margin * 2.f, Rows.Num() * RowHeight + Margin), FLinearColor(0.f, 0.f, 0.f, 0.55f));
	Back.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Back);
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		FCanvasTextItem Item(FVector2D(Margin * 2.f, Margin * 1.5f + Index * RowHeight), FText::FromString(Rows[Index].Key), Font, Rows[Index].Value);
		Item.Scale = FVector2D(Scale, Scale);
		Item.EnableShadow(FLinearColor::Black);
		Canvas->DrawItem(Item);
	}
}
