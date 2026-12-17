#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

// The boss health bar: a thin strip at the bottom of the screen.
class SEyesoreBossBar : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEyesoreBossBar) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetHealth(float InPercent) { HealthPercent = FMath::Clamp(InPercent, 0.f, 1.f); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	float HealthPercent = 1.f;
};
