// StorySettings.h
// Project Settings → Game → Story. Points the dialogue and lore systems at their tables, screen and fonts.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "StorySettings.generated.h"

class UDataTable;
class UPathfinderDialogueWidget;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Story"))
class PATHFINDEROTHEREARTH_API UPathfinderStorySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }
	static const UPathfinderStorySettings* Get() { return GetDefault<UPathfinderStorySettings>(); }

	/** DT_DialogueCPP (row struct: DialogueConversationRow). */
	UPROPERTY(Config, EditAnywhere, Category = "Tables", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.DialogueConversationRow"))
	TSoftObjectPtr<UDataTable> ConversationTable;

	/** DT_DialogueSpeakersCPP (row struct: DialogueSpeakerRow). */
	UPROPERTY(Config, EditAnywhere, Category = "Tables", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.DialogueSpeakerRow"))
	TSoftObjectPtr<UDataTable> SpeakerTable;

	/** DT_LoreItemsCPP (row struct: LoreItemRow). */
	UPROPERTY(Config, EditAnywhere, Category = "Tables", meta = (RequiredAssetDataTags = "RowStructure=/Script/PathfinderOtherEarth.LoreItemRow"))
	TSoftObjectPtr<UDataTable> LoreTable;

	/** Optional Widget Blueprint (child of PathfinderDialogueWidget) with your own layout. Empty = the built-in look. */
	UPROPERTY(Config, EditAnywhere, Category = "Dialogue Screen")
	TSoftClassPtr<UPathfinderDialogueWidget> DialogueWidgetClass;

	/** Font of names (built-in look only). */
	UPROPERTY(Config, EditAnywhere, Category = "Dialogue Screen", meta = (AllowedClasses = "/Script/Engine.Font"))
	FSoftObjectPath NameFont;

	/** Font of the spoken text (built-in look only). */
	UPROPERTY(Config, EditAnywhere, Category = "Dialogue Screen", meta = (AllowedClasses = "/Script/Engine.Font"))
	FSoftObjectPath TextFont;

	/** How fast text appears. 0 = all at once. */
	UPROPERTY(Config, EditAnywhere, Category = "Dialogue Screen", meta = (ClampMin = "0.0"))
	float CharactersPerSecond = 50.f;
};
