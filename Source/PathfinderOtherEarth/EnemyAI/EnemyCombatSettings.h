// EnemyCombatSettings.h
// Project Settings → Game → Enemy Combat. Rules shared by every enemy (saved to DefaultGame.ini):
//   - how many enemies may attack at the same time (Level design decisions, section 5)
//   - what turning an enemy into a Champion does

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EnemyCombatSettings.generated.h"

class UMaterialInterface;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Enemy Combat"))
class PATHFINDEROTHEREARTH_API UPathfinderEnemyCombatSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPathfinderEnemyCombatSettings()
	{
		CategoryName = TEXT("Game");
		SectionName = TEXT("Enemy Combat");
	}

	static const UPathfinderEnemyCombatSettings* Get() { return GetDefault<UPathfinderEnemyCombatSettings>(); }

	// ---------- Attack limits ----------

	/** Most standard enemies swinging a melee attack at the same time. The others keep moving in. 0 = no limit. */
	UPROPERTY(Config, EditAnywhere, Category = "Attack Limits", meta = (ClampMin = "0"))
	int32 MaxMeleeAttackers = 3;

	/** Most standard enemies firing a projectile attack at the same time. 0 = no limit. */
	UPROPERTY(Config, EditAnywhere, Category = "Attack Limits", meta = (ClampMin = "0"))
	int32 MaxRangedAttackers = 2;

	// ---------- Champions ----------

	/** Champion max health compared with the normal enemy (2.5 = two and a half times). */
	UPROPERTY(Config, EditAnywhere, Category = "Champions", meta = (ClampMin = "1.0"))
	float ChampionHealthMultiplier = 2.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Champions", meta = (ClampMin = "1.0"))
	float ChampionDamageMultiplier = 1.25f;

	/** Champion size compared with the normal enemy. */
	UPROPERTY(Config, EditAnywhere, Category = "Champions", meta = (ClampMin = "1.0", ClampMax = "2.0"))
	float ChampionScale = 1.3f;

	/** Gold a champion always gives on top of its normal drop (grows with the stage like other gold). */
	UPROPERTY(Config, EditAnywhere, Category = "Champions", meta = (ClampMin = "0"))
	int32 ChampionBonusGold = 125;

	/** See-through material laid over the whole enemy so a champion glows. Optional. */
	UPROPERTY(Config, EditAnywhere, Category = "Champions")
	TSoftObjectPtr<UMaterialInterface> ChampionOverlayMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Characters/Enemies/Forest/Materials/M_ChampionOverlay.M_ChampionOverlay")));
};
