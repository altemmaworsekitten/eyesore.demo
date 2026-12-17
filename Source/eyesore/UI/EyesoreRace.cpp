#include "EyesoreRace.h"

#include "Rendering/DrawElementTypes.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"

namespace
{
	// A white 1x1 brush tinted per call: the cheap way to fill a rect.
	const FSlateBrush* SolidBrush()
	{
		return FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	}
}

namespace
{
	const float HorizonRatio = 0.34f;   // where the road vanishes
	const int32 RoadBands = 28;
}

void SEyesoreRace::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::Visible);
}

void SEyesoreRace::SetState(float InSpeed, float InCarX, const TArray<FVector2D>& InTraffic)
{
	Speed = InSpeed;
	CarX = InCarX;
	Traffic = InTraffic;
}

int32 SEyesoreRace::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const float W = Size.X;
	const float H = Size.Y;
	const float Horizon = H * HorizonRatio;

	// night sky and the ground beyond the road
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2D(0.f, 0.f), FVector2D(W, Horizon)),
		SolidBrush(), ESlateDrawEffect::None, FLinearColor(0.03f, 0.03f, 0.09f));
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2D(0.f, Horizon), FVector2D(W, H - Horizon)),
		SolidBrush(), ESlateDrawEffect::None, FLinearColor(0.05f, 0.06f, 0.11f));

	// The road leans with the player: it is a stack of bands whose
	// width follows the perspective curve, and the whole stack shifts.
	const float RoadW = W * 0.64f;
	const float CenterX = W * 0.5f - CarX * W * 0.22f;

	for (int32 i = 0; i < RoadBands; ++i)
	{
		const float t0 = (float)i / RoadBands;
		const float t1 = (float)(i + 1) / RoadBands;
		const float y0 = FMath::Lerp(Horizon, H, FMath::Square(t0));
		const float y1 = FMath::Lerp(Horizon, H, FMath::Square(t1));
		const float w = FMath::Lerp(RoadW * 0.10f, RoadW, (t0 + t1) * 0.5f);

		const bool bLine = (i % 4) == 2;   // dashed centre line
		const FLinearColor Col = bLine
			? FLinearColor(0.90f, 0.70f, 0.25f)
			: ((i % 2) ? FLinearColor(0.09f, 0.10f, 0.16f) : FLinearColor(0.12f, 0.14f, 0.21f));

		FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(FVector2D(CenterX - w * 0.5f, y0),
				FVector2D(w, y1 - y0 + 1.f)),
			SolidBrush(), ESlateDrawEffect::None, Col);
	}

	// Traffic: z in 0..1 (0 = at the player, 1 = at the horizon).
	for (const FVector2D& Car : Traffic)
	{
		const float z = FMath::Clamp(Car.Y, 0.f, 1.f);
		const float y = FMath::Lerp(H * 0.96f, Horizon, FMath::Square(z));
		const float t = 1.f - z;
		const float w = FMath::Lerp(RoadW * 0.10f, RoadW, t);
		const float cw = FMath::Lerp(150.f, 8.f, FMath::Square(z));
		const float ch = cw * 0.5f;
		const float x = CenterX + Car.X * w * 0.42f - cw * 0.5f;

		FLinearColor Col = (Car.X > 0.f)
			? FLinearColor(0.85f, 0.25f, 0.35f)
			: FLinearColor(0.20f, 0.55f, 0.85f);

		FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(FVector2D(x, y - ch), FVector2D(cw, ch)),
			SolidBrush(), ESlateDrawEffect::None, Col);
	}

	// The player's car, bottom centre.
	const float CarW = 150.f;
	const float CarH = 84.f;
	const float CarY = H - CarH - 24.f;
	const float CarXpx = W * 0.5f + CarX * W * 0.22f - CarW * 0.5f;

	FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2D(CarXpx, CarY), FVector2D(CarW, CarH)),
		SolidBrush(), ESlateDrawEffect::None, FLinearColor(0.95f, 0.35f, 0.60f));
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2D(CarXpx + 18.f, CarY + 16.f), FVector2D(CarW - 36.f, 28.f)),
		SolidBrush(), ESlateDrawEffect::None, FLinearColor(0.20f, 0.90f, 0.95f));
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2D(CarXpx + 8.f, CarY + CarH - 12.f), FVector2D(26.f, 12.f)),
		SolidBrush(), ESlateDrawEffect::None, FLinearColor(0.25f, 0.28f, 0.38f));
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2D(CarXpx + CarW - 34.f, CarY + CarH - 12.f), FVector2D(26.f, 12.f)),
		SolidBrush(), ESlateDrawEffect::None, FLinearColor(0.25f, 0.28f, 0.38f));

	// Speed lines when flat out.
	if (Speed > 0.75f)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(FVector2D(0.f, CarY - 40.f), FVector2D(W, 2.f)),
			SolidBrush(), ESlateDrawEffect::None, FLinearColor(0.20f, 0.90f, 0.95f, 0.5f));
	}

	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}
