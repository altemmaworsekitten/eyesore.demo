#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

// One note: direction 0..3 (left, down, up, right) and the beat it must be
// hit on, in seconds from the start of the round.
struct FDanceNote
{
	int32 Dir = 0;
	float Time = 0.f;
};

// DDR-style battle: notes scroll up four lanes to a target row; the
// player presses the matching arrow in time. The controller owns the
// beat map and the score, the widget paints it.
class SEyesoreDance : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEyesoreDance) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetState(const TArray<FDanceNote>& InNotes, float InNow, int32 InRound, int32 InScore, const FString& InLook);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	TArray<FDanceNote> Notes;
	float Now = 0.f;
	int32 Round = 0;
	int32 Score = 0;
	FString Look;
};
