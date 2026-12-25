// BossPatternPicker.cpp

#include "EnemyAI/BossPatternPicker.h"

namespace
{
	FName PickForTrigger(const TArray<FBossPatternOption>& Options, EBossTrigger Trigger, const FBossSituation& Situation, FRandomStream& Stream)
	{
		TArray<const FBossPatternOption*> Fitting;
		for (const FBossPatternOption& Option : Options)
		{
			if (Option.Trigger == Trigger && Option.Phase == Situation.Phase && Option.bReady && Option.Weight > 0.f)
			{
				Fitting.Add(&Option);
			}
		}
		if (Fitting.Num() > 1)
		{
			Fitting.RemoveAll([&Situation](const FBossPatternOption* Option) { return Option->Id == Situation.LastPattern; });
		}
		if (Fitting.Num() == 0)
		{
			return NAME_None;
		}

		float Total = 0.f;
		for (const FBossPatternOption* Option : Fitting)
		{
			Total += Option->Weight;
		}
		float Roll = Stream.FRandRange(0.f, Total);
		for (const FBossPatternOption* Option : Fitting)
		{
			Roll -= Option->Weight;
			if (Roll <= 0.f)
			{
				return Option->Id;
			}
		}
		return Fitting.Last()->Id;
	}
}

FName BossPatternPicker::Pick(const TArray<FBossPatternOption>& Options, const FBossRow& Boss, const FBossSituation& Situation, FRandomStream& Stream)
{
	if (Situation.bPressureFull)
	{
		const FName Push = PickForTrigger(Options, EBossTrigger::Pressure, Situation, Stream);
		if (!Push.IsNone())
		{
			return Push;
		}
	}
	if (Situation.Distance <= Boss.CloseRange)
	{
		return PickForTrigger(Options, EBossTrigger::Close, Situation, Stream);
	}
	if (Situation.SecondsFar >= Boss.FarTime || Situation.SecondsNotClose >= Boss.ChaseTime)
	{
		return PickForTrigger(Options, EBossTrigger::Far, Situation, Stream);
	}
	return NAME_None;
}

float BossPatternPicker::UpdatePressure(float Pressure, float DeltaSeconds, const FBossRow& Boss, int32 Phase, float Distance,
	bool bPlayerIsHitting, bool bOpening)
{
	if (bOpening)
	{
		return Pressure;
	}
	const float FillTime = FMath::Max(0.1f, Phase >= 2 ? Boss.PressureTimePhase2 : Boss.PressureTimePhase1);
	const float Rate = Distance > Boss.PressureRange ? -Boss.PressureDrainRate : (bPlayerIsHitting ? 1.f : Boss.PressureIdleRate);
	return FMath::Clamp(Pressure + Rate * DeltaSeconds / FillTime, 0.f, 1.f);
}
