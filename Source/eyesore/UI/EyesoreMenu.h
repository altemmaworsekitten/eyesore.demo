#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

// Title menu drawn in Slate: no UMG asset needed. START and QUIT are
// handed back to the controller through delegates.
class SEyesoreMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEyesoreMenu) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetOnStart(FSimpleDelegate Delegate) { OnStart = Delegate; }
	void SetOnQuit(FSimpleDelegate Delegate) { OnQuit = Delegate; }

private:
	FReply StartClicked();
	FReply QuitClicked();

	FSimpleDelegate OnStart;
	FSimpleDelegate OnQuit;
};
