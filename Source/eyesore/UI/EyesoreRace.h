#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

// Pseudo-3D race seen from behind, painted straight into the UI: the
// road is a stack of horizontal bands that narrow to a horizon, traffic
// is boxes that grow as they close in, the player's car sits at the
// bottom. The controller owns the simulation and pushes the state in.
class SEyesoreRace : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEyesoreRace) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetState(float InSpeed, float InCarX, const TArray<FVector2D>& InTraffic);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	float Speed = 0.f;
	float CarX = 0.f;
	TArray<FVector2D> Traffic;
};
