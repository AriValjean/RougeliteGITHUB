// GuidanceTypes.cpp

#include "Guidance/GuidanceTypes.h"

float FGuidanceMath::CompassPosition(float ViewYaw, float TargetYaw, float HalfAngle)
{
	return FMath::Clamp(FMath::FindDeltaAngleDegrees(ViewYaw, TargetYaw) / FMath::Max(1.f, HalfAngle), -1.f, 1.f);
}

float FGuidanceMath::DistanceScale(float Distance, const FGuidanceRow& Row)
{
	return FMath::GetMappedRangeValueClamped(FVector2f(Row.NearDistance, FMath::Max(Row.FarDistance, Row.NearDistance + 1.f)),
		FVector2f(Row.NearScale, 1.f), Distance);
}

FVector2D FGuidanceMath::EdgePoint(float AngleDegrees, const FVector2D& ScreenSize, float Margin)
{
	const double Radians = FMath::DegreesToRadians(static_cast<double>(AngleDegrees));
	const FVector2D Direction(FMath::Sin(Radians), -FMath::Cos(Radians));
	const FVector2D Half(FMath::Max(1.0, ScreenSize.X * 0.5 - Margin), FMath::Max(1.0, ScreenSize.Y * 0.5 - Margin));

	// From the middle, go in that direction until the first edge.
	const double ToSide = Half.X / FMath::Max(UE_DOUBLE_SMALL_NUMBER, FMath::Abs(Direction.X));
	const double ToTop = Half.Y / FMath::Max(UE_DOUBLE_SMALL_NUMBER, FMath::Abs(Direction.Y));
	return ScreenSize * 0.5 + Direction * FMath::Min(ToSide, ToTop);
}

bool FGuidanceMath::IsInPassage(const FVector& Player, const FVector& Doorway, const FVector& Outward, const FVector& Portal)
{
	// Behind the doorway, and not further from the portal than the doorway is (another exit can be on the same side).
	constexpr double Slack = 500.0;
	return FVector::DotProduct((Player - Doorway).GetSafeNormal2D(), Outward.GetSafeNormal2D()) > 0.0
		&& FVector::Dist2D(Player, Portal) <= FVector::Dist2D(Doorway, Portal) + Slack;
}
