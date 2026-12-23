// PathfinderCodeLook.h
// Colors, fonts and boxes from the UI style guide, for the screens whose placeholder look is built in C++
// (dialogue, Choice chest). Widget Blueprints don't use this.

#pragma once

#include "CoreMinimal.h"
#include "Components/TextBlock.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"

namespace PathfinderCodeLook
{
	// UI style guide (hex codes are sRGB).
	inline FLinearColor Panel()  { return FLinearColor(FColor::FromHex(TEXT("313531"))); }
	inline FLinearColor Raised() { return FLinearColor(FColor::FromHex(TEXT("393E41"))); }
	inline FLinearColor Border() { return FLinearColor(FColor::FromHex(TEXT("565E5C"))); }
	inline FLinearColor Linen()  { return FLinearColor(FColor::FromHex(TEXT("F7E9DE"))); }
	inline FLinearColor Muted()  { return FLinearColor(FColor::FromHex(TEXT("9EACB0"))); }
	inline FLinearColor Neon()   { return FLinearColor(FColor::FromHex(TEXT("0AFFEB"))); }

	inline FSlateFontInfo Font(const FSoftObjectPath& Path, float Size, FName Weight = TEXT("Regular"))
	{
		FSlateFontInfo Info = UTextBlock::StaticClass()->GetDefaultObject<UTextBlock>()->GetFont();
		if (const UObject* FontAsset = Path.TryLoad())
		{
			Info.FontObject = FontAsset;
			Info.TypefaceFontName = Weight;
		}
		Info.Size = Size;
		return Info;
	}

	inline FSlateBrush Box(const FLinearColor& Fill, float Radius, float Outline = 0.f, const FLinearColor& OutlineColor = Border())
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = Fill;
		Brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(Radius, Radius, Radius, Radius), OutlineColor, Outline);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		return Brush;
	}
}
