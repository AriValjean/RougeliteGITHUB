#include "UI/PathfinderUITypes.h"

namespace PathfinderUITags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Layer_Game,     "UI.Layer.Game",     "HUD root and always-on gameplay widgets");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Layer_GameMenu, "UI.Layer.GameMenu", "In-run menus such as the pause menu");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Layer_Menu,     "UI.Layer.Menu",     "Full-screen menus: main menu, options, run summary");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Layer_Modal,    "UI.Layer.Modal",    "Confirm popups that sit above everything");
}
