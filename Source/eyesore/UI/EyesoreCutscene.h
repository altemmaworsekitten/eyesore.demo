#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SEyesoreCutscene : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEyesoreCutscene) {}
		SLATE_ARGUMENT(FText, Line)
		SLATE_ARGUMENT(FText, ButtonLabel)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetOnDone(FSimpleDelegate Delegate) { OnDone = Delegate; }

private:
	FReply NextClicked();

	FSimpleDelegate OnDone;
};
