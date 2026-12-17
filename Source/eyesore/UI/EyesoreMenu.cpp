#include "EyesoreMenu.h"

#include "Styling/CoreStyle.h"
#include "Fonts/SlateFontInfo.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	FSlateFontInfo MenuFont(int32 Size)
	{
		return FSlateFontInfo(FCoreStyle::GetDefaultFont(), Size, TEXT("Bold"));
	}
}

void SEyesoreMenu::Construct(const FArguments& InArgs)
{
	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.Padding(FMargin(0.f, 0.f, 0.f, 24.f))
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("EYESORE")))
			.Font(MenuFont(72))
			.ColorAndOpacity(FSlateColor(FLinearColor(1.00f, 0.60f, 0.85f)))
		]

		+ SVerticalBox::Slot()
		.Padding(FMargin(0.f, 0.f, 0.f, 48.f))
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("a deranged android runs out of the simulation")))
			.Font(MenuFont(18))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.60f, 0.65f, 0.80f)))
		]

		+ SVerticalBox::Slot()
		.Padding(FMargin(0.f, 0.f, 0.f, 12.f))
		.HAlign(HAlign_Center)
		[
			SNew(SButton)
			.OnClicked(this, &SEyesoreMenu::StartClicked)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("START")))
				.Font(MenuFont(28))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.20f, 0.90f, 0.95f)))
			]
		]

		+ SVerticalBox::Slot()
		.Padding(FMargin(0.f, 0.f, 0.f, 24.f))
		.HAlign(HAlign_Center)
		[
			SNew(SButton)
			.OnClicked(this, &SEyesoreMenu::QuitClicked)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("QUIT")))
				.Font(MenuFont(28))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.40f, 0.50f)))
			]
		]

		+ SVerticalBox::Slot()
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("move A/D  -  jump W/Space  -  katana J  -  fast fall S")))
			.Font(MenuFont(16))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.70f, 0.75f, 0.85f)))
		]
	];
}

FReply SEyesoreMenu::StartClicked()
{
	if (OnStart.IsBound())
	{
		OnStart.Execute();
	}
	return FReply::Handled();
}

FReply SEyesoreMenu::QuitClicked()
{
	if (OnQuit.IsBound())
	{
		OnQuit.Execute();
	}
	return FReply::Handled();
}
