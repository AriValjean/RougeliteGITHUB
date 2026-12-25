// BossDebugText.h
// Development only: shows in the top left corner what every boss and elite is casting, when it hits and whether it hit the
// player. The same lines go to the log (LogBossText), so a playtest can be read back afterwards.
//
//     Boss.DebugText 1   (on, the default)
//     Boss.DebugText 0   (off)
//
// Needs no setup: enemies with the tier Elite or Boss (Enemy Info component) report here by themselves.
//   Boss Fight component    moves with a countdown and their result, openings, phase change, health and push meter.
//   Attacks list only       the attack's name and warning time.
// It only shows things and never changes the fight.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BossDebugText.generated.h"

class AEnemyCharacterBase;
class APlayerController;
class UCanvas;
class UHealthComponent;
struct FBossMoveRow;
struct FDamageInfo;

UCLASS()
class PATHFINDEROTHEREARTH_API UBossDebugTextSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Null in the finished game (Shipping builds) and outside a running game. */
	static UBossDebugTextSubsystem* Get(const UObject* WorldContext);

	// ---------- Reports from bosses and elites ----------

	/** A move of a pattern began. Number = its place in the pattern (from 1), Count = moves in the pattern. */
	void ReportMove(const AEnemyCharacterBase* Enemy, FName Move, const FBossMoveRow& Row, int32 Number, int32 Count);

	/** An attack from the enemy's Attacks list began. Its result isn't followed. */
	void ReportAttack(const AEnemyCharacterBase* Enemy, FName Attack, float Warning);

	/** The running move was cut short (stun, stagger, player in stealth, phase change). */
	void ReportCutShort(const AEnemyCharacterBase* Enemy);

	/** Anything else worth a line: the start, an opening, a phase change. */
	void ReportNote(const AEnemyCharacterBase* Enemy, const FString& Text);

	/** The lines as they are on screen now, newest first. */
	TArray<FString> GetLines(const AEnemyCharacterBase* Enemy) const;

	/** Gororan_StarfallSlam -> Starfall Slam. */
	static FString MakeReadable(FName Name);

	// USubsystem / UTickableWorldSubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FLine
	{
		FString Text;
		double Start = 0.0;

		/** Moves only: when the first hit lands, how many there are, and when the result is certain. */
		double FirstHit = 0.0;
		float Interval = 0.f;
		int32 HitCount = 1;
		double Certain = 0.0;

		FString Place;
		int32 PlayerHits = 0;
		bool bMove = false;
		bool bFollowed = false;
		bool bCutShort = false;
		bool bLogged = false;
	};

	struct FEnemyLog
	{
		TWeakObjectPtr<const AEnemyCharacterBase> Enemy;
		double FightStart = 0.0;
		TArray<FLine> Lines; // newest first
	};

	UFUNCTION()
	void HandlePlayerDamaged(const FDamageInfo& DamageInfo, float FinalDamage);

	double Now() const;
	FEnemyLog& FindOrAddLog(const AEnemyCharacterBase* Enemy);
	void AddLine(FEnemyLog& Log, FLine&& Line);
	void LogLine(const FEnemyLog& Log, FLine& Line) const;
	FString GetTime(const FEnemyLog& Log, const FLine& Line) const;
	FString GetResult(const FLine& Line) const;
	FString GetHeader(const FEnemyLog& Log) const;
	FString GetCurrent(const FEnemyLog& Log) const;
	void Draw(UCanvas* Canvas, APlayerController* PlayerController);

	TArray<FEnemyLog> Logs;
	TWeakObjectPtr<UHealthComponent> PlayerHealth;
	FDelegateHandle DrawHandle;
};
