// Shared UI types: layer tags for the primary layout and the input mode a menu asks for.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "PathfinderUITypes.generated.h"

// Layers of the primary layout, bottom to top. Push a widget to a layer by its tag.
namespace PathfinderUITags
{
	PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Layer_Game);     // HUD root (gameplay input)
	PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Layer_GameMenu); // in-run menus (pause)
	PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Layer_Menu);     // full menus (main menu, options, run summary)
	PATHFINDEROTHEREARTH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Layer_Modal);    // confirm popups
}

// What input a menu wants while it is the active (top) widget.
UENUM(BlueprintType)
enum class EPathfinderWidgetInputMode : uint8
{
	Default     UMETA(ToolTip = "Leave the input mode as it is"),
	GameAndMenu UMETA(DisplayName = "Game and Menu", ToolTip = "Gameplay input and UI input both work"),
	Game        UMETA(ToolTip = "Gameplay input only, no cursor"),
	Menu        UMETA(ToolTip = "UI input only, cursor shown, gameplay input blocked")
};
