// EnemyAttackTypes.h
// Small types shared by the enemy attack code.

#pragma once

#include "CoreMinimal.h"
#include "EnemyAttackTypes.generated.h"

/** How an enemy attack reaches the player. New values are only ever added at the END. */
UENUM(BlueprintType)
enum class EEnemyAttackKind : uint8
{
	Melee      UMETA(DisplayName = "Melee"),       // swept from a socket during the Enemy Hit Window
	Projectile UMETA(DisplayName = "Projectile"),  // a visible shot the player can dodge
	GroundMark UMETA(DisplayName = "Ground Mark")  // marks a circle on the ground, then hits it
};
