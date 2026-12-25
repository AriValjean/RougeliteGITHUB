// BossPatternPicker.h
// The rules of a pattern fight: which pattern comes next, and how the pressure meter fills. Plain C++ with no world or
// assets, so the rules can be tested on their own (Tests/BossTests.cpp).
//
// Which pattern (the first that fits):
//   Pressure  the meter is full: the push that answers button mashing
//   Close     the player is within Close Range
//   Far       the player was beyond Far Range for Far Time, or out of Close Range for Chase Time
//   nothing   in between: the boss walks up to the player
// The same pattern doesn't come twice in a row if another one fits.

#pragma once

#include "CoreMinimal.h"
#include "EnemyAI/BossTypes.h"

struct FBossPatternOption
{
	FName Id;
	EBossTrigger Trigger = EBossTrigger::Close;
	int32 Phase = 1;
	float Weight = 1.f;
	/** False while its cooldown runs. */
	bool bReady = true;
};

struct FBossSituation
{
	/** Edge to edge, cm. */
	float Distance = 0.f;
	int32 Phase = 1;
	/** Seconds the player has been beyond Far Range / out of Close Range without a break. */
	float SecondsFar = 0.f;
	float SecondsNotClose = 0.f;
	bool bPressureFull = false;
	FName LastPattern;
};

namespace BossPatternPicker
{
	/** Row name of the next pattern, or None to keep walking up to the player. */
	PATHFINDEROTHEREARTH_API FName Pick(const TArray<FBossPatternOption>& Options, const FBossRow& Boss, const FBossSituation& Situation,
		FRandomStream& Stream);

	/** The meter (0 to 1) after DeltaSeconds. It stands still while the boss is open, so attacking then is always safe. */
	PATHFINDEROTHEREARTH_API float UpdatePressure(float Pressure, float DeltaSeconds, const FBossRow& Boss, int32 Phase, float Distance,
		bool bPlayerIsHitting, bool bOpening);
}
