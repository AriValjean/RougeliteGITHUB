// OutlineSettings.cpp

#include "Core/OutlineSettings.h"

#include "Materials/MaterialInterface.h"

UPathfinderOutlineSettings::UPathfinderOutlineSettings()
{
	CategoryName = TEXT("Game");
	SectionName = TEXT("Outlines");
	OutlineMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Materials/PostProcess/MI_PP_Outline_Thin.MI_PP_Outline_Thin")));
}

int32 UPathfinderOutlineSettings::GetStencil(EOutlineKind Kind) const
{
	switch (Kind)
	{
	case EOutlineKind::Enemy: return EnemyStencil;
	case EOutlineKind::Loot:  return LootStencil;
	default:                  return HeroStencil;
	}
}
