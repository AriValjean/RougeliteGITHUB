// EnemyAttackLimitSubsystem.cpp

#include "EnemyAI/EnemyAttackLimitSubsystem.h"
#include "EnemyAI/EnemyCharacterBase.h"
#include "EnemyAI/EnemyCombatSettings.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

UEnemyAttackLimitSubsystem* UEnemyAttackLimitSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UEnemyAttackLimitSubsystem>() : nullptr;
}

bool UEnemyAttackLimitSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

int32 UEnemyAttackLimitSubsystem::GetLimit(EEnemyAttackKind Kind)
{
	const UPathfinderEnemyCombatSettings* Settings = UPathfinderEnemyCombatSettings::Get();
	switch (Kind)
	{
	case EEnemyAttackKind::Melee:      return Settings->MaxMeleeAttackers;
	case EEnemyAttackKind::Projectile: return Settings->MaxRangedAttackers;
	default:                           return 0; // ground marks warn for long enough on their own
	}
}

int32 UEnemyAttackLimitSubsystem::GetActiveAttackers(EEnemyAttackKind Kind) const
{
	int32 Count = 0;
	for (const FActiveAttack& Attack : Active)
	{
		// Destroyed or dead enemies never keep a turn, even if they forgot to give it back.
		const AEnemyCharacterBase* Enemy = Attack.Enemy.Get();
		if (Attack.Kind == Kind && Enemy && !Enemy->IsDead())
		{
			++Count;
		}
	}
	return Count;
}

bool UEnemyAttackLimitSubsystem::CanAttack(const AEnemyCharacterBase* Enemy, EEnemyAttackKind Kind) const
{
	const int32 Limit = GetLimit(Kind);
	return !Enemy || Limit <= 0 || Enemy->IgnoresAttackLimits() || GetActiveAttackers(Kind) < Limit;
}

bool UEnemyAttackLimitSubsystem::TryBeginAttack(AEnemyCharacterBase* Enemy, EEnemyAttackKind Kind)
{
	if (!Enemy || !CanAttack(Enemy, Kind))
	{
		return false;
	}
	EndAttack(Enemy); // never two turns for one enemy
	if (!Enemy->IgnoresAttackLimits())
	{
		Active.Add({ Enemy, Kind });
	}
	return true;
}

void UEnemyAttackLimitSubsystem::EndAttack(const AEnemyCharacterBase* Enemy)
{
	Active.RemoveAll([Enemy](const FActiveAttack& Attack)
	{
		return !Attack.Enemy.IsValid() || Attack.Enemy.Get() == Enemy;
	});
}
