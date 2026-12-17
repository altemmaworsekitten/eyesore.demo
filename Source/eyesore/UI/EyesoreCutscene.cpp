#include "EyesoreCutscene.h"

#include "Fonts/SlateFontInfo.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

void SEyesoreCutscene::Construct(const FArguments& InArgs)
{
	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
		.BorderBackgroundColor(FLinearColor(0.025f, 0.02f, 0.06f, 0.95f))
		.Padding(24.f)
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.HAlign(HAlign_Center)
			.Padding(FMargin(0.f, 0.f, 0.f, 40.f))
			[
				SNew(STextBlock)
				.Text(InArgs._Line)
				.Font(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 28, TEXT("Regular")))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.88f, 0.95f)))
				.WrapTextAt(560.f)
			]

			+ SVerticalBox::Slot()
			.HAlign(HAlign_Center)
			[
				SNew(SButton)
				.OnClicked(this, &SEyesoreCutscene::NextClicked)
				[
					SNew(STextBlock)
					.Text(InArgs._ButtonLabel)
					.Font(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 24, TEXT("Bold")))
					.ColorAndOpacity(FSlateColor(FLinearColor(0.20f, 0.90f, 0.95f)))
				]
			]
		]
	];
}

FReply SEyesoreCutscene::NextClicked()
{
	if (OnDone.IsBound())
	{
		OnDone.Execute();
	}
	return FReply::Handled();
}
