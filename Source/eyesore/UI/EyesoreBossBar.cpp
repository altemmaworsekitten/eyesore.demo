#include "EyesoreBossBar.h"

#include "Fonts/SlateFontInfo.h"
#include "Rendering/SlateDrawElement.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"

namespace
{
	const FSlateBrush* SolidBrush()
	{
		return FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	}
}

void SEyesoreBossBar::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::Visible);
}

int32 SEyesoreBossBar::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const float W = Size.X;
	const float H = Size.Y;

	const float BarW = W * 0.5f;
	const float BarH = 18.f;
	const float BarX = (W - BarW) * 0.5f;
	const float BarY = H - 64.f;

	FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2D(BarX, BarY), FVector2D(BarW, BarH)),
		SolidBrush(), ESlateDrawEffect::None, FLinearColor(0.12f, 0.05f, 0.10f));

	const FLinearColor Fill = (HealthPercent > 0.33f)
		? FLinearColor(0.95f, 0.35f, 0.60f)
		: FLinearColor(0.95f, 0.15f, 0.20f);
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2D(BarX, BarY), FVector2D(BarW * HealthPercent, BarH)),
		SolidBrush(), ESlateDrawEffect::None, Fill);

	FSlateDrawElement::MakeText(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2D(BarX, BarY - 34.f), FVector2D(BarW, 24.f)),
		TEXT("THE THING AT THE END"),
		FSlateFontInfo(FCoreStyle::GetDefaultFont(), 20, TEXT("Bold")),
		ESlateDrawEffect::None, FLinearColor(0.90f, 0.75f, 0.85f));

	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}
