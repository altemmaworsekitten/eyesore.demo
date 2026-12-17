#include "EyesoreCutscene.h"

#include "Fonts/SlateFontInfo.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

void SEyesoreCutscene::Construct(const FArguments& InArgs)
{
	ChildSlot
	.HAlign(HAlign_Center)
	.VAlign(VAlign_Center)
	[
		SNew(SBox)
		.WidthOverride(900.f)
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.HAlign(HAlign_Center)
			.Padding(FMargin(0.f, 0.f, 0.f, 40.f))
			[
				SNew(STextBlock)
				.Text(Line)
				.Font(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 28, TEXT("Regular")))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.88f, 0.95f)))
				.AutoWrapText(true)
			]

			+ SVerticalBox::Slot()
			.HAlign(HAlign_Center)
			[
				SNew(SButton)
				.OnClicked(this, &SEyesoreCutscene::NextClicked)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("NEXT")))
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
