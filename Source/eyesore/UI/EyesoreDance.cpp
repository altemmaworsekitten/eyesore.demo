#include "EyesoreDance.h"

#include "Fonts/SlateFontInfo.h"
#include "Rendering/DrawElementTypes.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"

namespace
{
	const FSlateBrush* SolidBrush()
	{
		return FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	}
}

namespace
{
	const int32 LaneCount = 4;
	const float ApproachSeconds = 2.0f;   // a note appears this early

	FLinearColor LookBackground(int32 Round)
	{
		switch (Round % 3)
		{
		case 1: return FLinearColor(0.10f, 0.04f, 0.10f);
		case 2: return FLinearColor(0.04f, 0.09f, 0.11f);
		default: return FLinearColor(0.06f, 0.05f, 0.12f);
		}
	}

	void DrawArrow(FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FGeometry& Geometry, float X, float Y, float Cell, int32 Dir,
		const FLinearColor& Color)
	{
		const float Pad = Cell * 0.18f;
		const float Mid = Y + Cell * 0.5f;
		const float Right = X + Cell - Pad;
		const float Left = X + Pad;
		const float Top = Y + Pad;
		const float Bottom = Y + Cell - Pad;
		const float Tip = X + Cell * 0.34f;

		TArray<FVector2D> Shaft, Head;
		switch (Dir)
		{
		case 0:   // left
			Shaft = { FVector2D(Right, Mid), FVector2D(Left + Cell * 0.2f, Mid) };
			Head = { FVector2D(Tip, Top), FVector2D(Left, Mid), FVector2D(Tip, Bottom) };
			break;
		case 1:   // down
			Shaft = { FVector2D(X + Cell * 0.5f, Top), FVector2D(X + Cell * 0.5f, Bottom - Cell * 0.2f) };
			Head = { FVector2D(X + Pad, Tip), FVector2D(X + Cell * 0.5f, Bottom), FVector2D(Right, Tip) };
			break;
		case 2:   // up
			Shaft = { FVector2D(X + Cell * 0.5f, Bottom), FVector2D(X + Cell * 0.5f, Top + Cell * 0.2f) };
			Head = { FVector2D(X + Pad, Bottom - Cell * 0.34f), FVector2D(X + Cell * 0.5f, Top), FVector2D(Right, Bottom - Cell * 0.34f) };
			break;
		default:  // right
			Shaft = { FVector2D(Left, Mid), FVector2D(Right - Cell * 0.2f, Mid) };
			Head = { FVector2D(Right - Cell * 0.34f, Top), FVector2D(Right, Mid), FVector2D(Right - Cell * 0.34f, Bottom) };
			break;
		}

		const FPaintGeometry Geo = Geometry.ToPaintGeometry();
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, Geo, Shaft,
			ESlateDrawEffect::None, Color, false, 3.f);
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, Geo, Head,
			ESlateDrawEffect::None, Color, false, 3.f);
	}
}

void SEyesoreDance::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::Visible);
}

void SEyesoreDance::SetState(const TArray<FDanceNote>& InNotes, float InNow, int32 InRound, int32 InScore, const FString& InLook)
{
	Notes = InNotes;
	Now = InNow;
	Round = InRound;
	Score = InScore;
	Look = InLook;
}

int32 SEyesoreDance::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const float W = Size.X;
	const float H = Size.Y;
	const FPaintGeometry Geo = AllottedGeometry.ToPaintGeometry();

	FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Geo,
		SolidBrush(), ESlateDrawEffect::None, LookBackground(Round));

	const float LaneW = W * 0.12f;
	const float LaneX0 = W * 0.5f - LaneW * 2.f;
	const float LaneTop = H * 0.10f;
	const float LaneH = H * 0.82f;

	for (int32 i = 0; i < LaneCount; ++i)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId,
			AllottedGeometry.ToPaintGeometry(FVector2D(LaneX0 + i * LaneW, LaneTop),
				FVector2D(LaneW * 0.92f, LaneH)),
			SolidBrush(), ESlateDrawEffect::None, FLinearColor(0.08f, 0.09f, 0.15f));
	}

	// target row
	const float TargetY = H * 0.20f;
	for (int32 i = 0; i < LaneCount; ++i)
	{
		DrawArrow(OutDrawElements, LayerId, AllottedGeometry,
			LaneX0 + i * LaneW + LaneW * 0.04f, TargetY, LaneW * 0.92f, i,
			FLinearColor(0.25f, 0.85f, 0.90f));
	}

	// notes scroll down to the target
	const float Speed = LaneH / ApproachSeconds;
	for (const FDanceNote& Note : Notes)
	{
		const float y = TargetY + (Note.Time - Now) * Speed;
		if (y < -LaneW || y > H + LaneW)
		{
			continue;
		}
		const FLinearColor Col = (Note.Time - Now < 0.f)
			? FLinearColor(0.45f, 0.35f, 0.45f)
			: FLinearColor(1.00f, 0.40f, 0.70f);
		DrawArrow(OutDrawElements, LayerId, AllottedGeometry,
			LaneX0 + Note.Dir * LaneW + LaneW * 0.04f, y, LaneW * 0.92f, Note.Dir, Col);
	}

	// score line
	FSlateDrawElement::MakeText(OutDrawElements, LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2D(24.f, H - 56.f), FVector2D(W - 48.f, 40.f)),
		FString::Printf(TEXT("ROUND %d / 3   SCORE %d   LOOK: %s"), Round + 1, Score, *Look),
		FSlateFontInfo(FCoreStyle::GetDefaultFont(), 22, TEXT("Bold")),
		ESlateDrawEffect::None, FLinearColor(0.85f, 0.88f, 0.95f));

	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}
