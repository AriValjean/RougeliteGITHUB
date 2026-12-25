// BossTypes.h
// Data table rows for bosses and elites that fight in patterns (Boss Fight component).
//
//   DT_BossesCPP       one row per boss: phases, distances, pauses, the pressure meter
//   DT_BossMovesCPP    one row per move: shape, warning, reach, damage, push
//   DT_BossPatternsCPP one row per pattern: when it is used, its moves in order, the opening after it
//
// What each boss does and why is written down in the Claude Doc "Bosses and elites".

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "BossTypes.generated.h"

class UAnimMontage;

/** What a move hits. New values are only ever added at the END. */
UENUM(BlueprintType)
enum class EBossStrikeShape : uint8
{
	Circle UMETA(DisplayName = "Circle"),        // everything within Reach
	Line   UMETA(DisplayName = "Line"),          // Reach long, Width wide, starting at the boss
	Ring   UMETA(DisplayName = "Growing Ring"),  // after the warning, a ring Width thick grows out to Reach
	Arc    UMETA(DisplayName = "Arc")            // a slice of a circle in front of the boss: weapon swings
};

/** Where a move hits. New values are only ever added at the END. */
UENUM(BlueprintType)
enum class EBossAim : uint8
{
	Boss   UMETA(DisplayName = "At The Boss"),
	Player UMETA(DisplayName = "At The Player")
};

/** What the boss does with its body during the warning. New values are only ever added at the END. */
UENUM(BlueprintType)
enum class EBossMovement : uint8
{
	None UMETA(DisplayName = "Stand"),
	Step UMETA(DisplayName = "Step Toward Player"),
	Leap UMETA(DisplayName = "Leap To The Mark")
};

/** When a pattern is used. New values are only ever added at the END. */
UENUM(BlueprintType)
enum class EBossTrigger : uint8
{
	Close    UMETA(DisplayName = "Player Is Close"),
	Far      UMETA(DisplayName = "Player Is Far"),
	Pressure UMETA(DisplayName = "Pressure Meter Is Full")
};

/** Row of DT_BossMovesCPP. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FBossMoveRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	EBossStrikeShape Shape = EBossStrikeShape::Circle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	EBossAim Aim = EBossAim::Boss;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	EBossMovement Movement = EBossMovement::None;

	/** Seconds between the start of the warning and the hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.1", Units = "s"))
	float Warning = 1.f;

	/** Circle, Ring and Arc: radius. Line: length. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "10.0", Units = "cm"))
	float Reach = 400.f;

	/** Line: how wide. Ring: how thick. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "10.0", Units = "cm"))
	float Width = 300.f;

	/** Arc only: how wide the slice is (180 = everything in front of the boss). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "10.0", ClampMax = "360.0"))
	float ArcAngle = 180.f;

	/** Ring only: seconds the ring needs to reach its full size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.1", Units = "s"))
	float GrowTime = 1.f;

	/** Damage = Attack Damage stat x this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.f;

	/** How far a hit throws the player away. 0 = no push. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.0", Units = "cm"))
	float PushDistance = 0.f;

	/** How many times it hits (three falling stars = 3). Moves aimed at the player aim again for every hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "1"))
	int32 Count = 1;

	/** Seconds between two hits of the same move. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.05", Units = "s"))
	float Interval = 0.5f;

	/** Draw a thin line between the marks, like a constellation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	bool bLinkMarks = false;

	/** Red shape on the ground. Leave it on for everything that reaches farther than the weapon. Off = the boss glows instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	bool bShowMark = true;

	/** Step Toward Player only: the farthest it steps during the warning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.0", Units = "cm"))
	float StepDistance = 0.f;

	/** Seconds after the last hit before the next move of the pattern starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move", meta = (ClampMin = "0.0", Units = "s"))
	float AfterHit = 0.1f;

	/** Optional, visual only. If it has an Enemy Hit Window, its speed is matched so the window opens when the move hits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move")
	TObjectPtr<UAnimMontage> Montage = nullptr;
};

/** Row of DT_BossPatternsCPP. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FBossPatternRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Row name in DT_BossesCPP. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern")
	FName Boss;

	/** 1 or 2. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "1", ClampMax = "2"))
	int32 Phase = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern")
	EBossTrigger Trigger = EBossTrigger::Close;

	/** Row names in DT_BossMovesCPP, in order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern")
	TArray<FName> Moves;

	/** Seconds the boss stands open after the last move. This is the player's turn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0", Units = "s"))
	float Opening = 1.5f;

	/** The first move decides: avoided = the pattern stops there and the opening starts; hit = the other moves follow, without an opening. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern")
	bool bOpeningOnlyIfAvoided = false;

	/** Seconds before this pattern can be used again, counted from when it starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0", Units = "s"))
	float Cooldown = 0.f;

	/** Chance compared with other patterns that fit the same moment. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pattern", meta = (ClampMin = "0.0"))
	float Weight = 1.f;
};

/** Row of DT_BossesCPP. */
USTRUCT(BlueprintType)
struct PATHFINDEROTHEREARTH_API FBossRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Seconds between the fight starting (the way back closes) and the boss moving. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss", meta = (ClampMin = "0.0", Units = "s"))
	float StartDelay = 1.5f;

	/** The player counts as close within this distance (edge to edge). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distances", meta = (ClampMin = "0.0", Units = "cm"))
	float CloseRange = 600.f;

	/** The player counts as far beyond this distance... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distances", meta = (ClampMin = "0.0", Units = "cm"))
	float FarRange = 1200.f;

	/** ...for this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distances", meta = (ClampMin = "0.0", Units = "s"))
	float FarTime = 2.f;

	/** Also counts as far after staying out of Close Range this long, so running circles around the boss doesn't work. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distances", meta = (ClampMin = "0.0", Units = "s"))
	float ChaseTime = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = "0.0", Units = "s"))
	float PausePhase1 = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = "0.0", Units = "s"))
	float PausePhase2 = 0.8f;

	/** The pressure meter fills while the player is within this distance (edge to edge). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.0", Units = "cm"))
	float PressureRange = 400.f;

	/** Seconds of close attacking that fill the meter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.1", Units = "s"))
	float PressureTimePhase1 = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.1", Units = "s"))
	float PressureTimePhase2 = 4.f;

	/** How fast it fills while the player is close but not landing hits (1 = as fast as when attacking). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PressureIdleRate = 0.4f;

	/** How fast it empties while the player keeps away, compared with how fast it fills. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.0"))
	float PressureDrainRate = 2.f;

	/** Phase 2 starts at this share of max health. 0 = the boss has one phase. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase 2", meta = (ClampMin = "0.0", ClampMax = "0.99"))
	float Phase2Health = 0.5f;

	/** Seconds the change takes. The boss can't be hurt and doesn't attack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase 2", meta = (ClampMin = "0.0", Units = "s"))
	float PhaseChangeTime = 3.f;

	/** The change throws a player within Phase Change Range this far, without damage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase 2", meta = (ClampMin = "0.0", Units = "cm"))
	float PhaseChangePush = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phase 2", meta = (ClampMin = "0.0", Units = "cm"))
	float PhaseChangeRange = 1000.f;
};
