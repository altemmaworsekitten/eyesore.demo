#include "EyesorePlayerController.h"

#include "Engine/GameViewportClient.h"
#include "EyesoreCutscene.h"
#include "EyesoreMenu.h"
#include "Kismet/KismetSystemLibrary.h"

AEyesorePlayerController::AEyesorePlayerController()
{
	// The menu owns the cursor until START hands it back to the run.
	bShowMouseCursor = false;
}

void AEyesorePlayerController::BeginPlay()
{
	Super::BeginPlay();

	// UE's cinematic tonemap washes flat 2D palettes out; pixel art
	// must reach the screen exactly as authored.
	ConsoleCommand(TEXT("showflag.Tonemapper 0"));

	if (GEngine && GEngine->GameViewport)
	{
		Menu = SNew(SEyesoreMenu);
		Menu->SetOnStart(FSimpleDelegate::CreateUObject(this, &AEyesorePlayerController::StartRun));
		Menu->SetOnQuit(FSimpleDelegate::CreateUObject(this, &AEyesorePlayerController::QuitGame));
		GEngine->GameViewport->AddViewportWidgetContent(Menu.ToSharedRef());

		SetInputMode(FInputModeUIOnly());
		bShowMouseCursor = true;
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}

void AEyesorePlayerController::StartRun()
{
	if (GEngine && GEngine->GameViewport && Menu.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
	}

	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;

	UE_LOG(LogTemp, Display, TEXT("[eyesore] menu: run started"));

	// The first slide: why she runs.
	ShowCutscene(FText::FromString(TEXT(
		"You wake on a floor that does not exist. The city hums. "
		"You are a deranged android with a katana. Run.")));
}

void AEyesorePlayerController::ShowCutscene(const FText& Text)
{
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}

	Cutscene = SNew(SEyesoreCutscene);
	Cutscene->SetText(Text);
	Cutscene->SetOnDone(FSimpleDelegate::CreateUObject(this, &AEyesorePlayerController::EndCutscene));
	GEngine->GameViewport->AddViewportWidgetContent(Cutscene.ToSharedRef());

	SetInputMode(FInputModeUIOnly());
	bShowMouseCursor = true;
}

void AEyesorePlayerController::EndCutscene()
{
	if (GEngine && GEngine->GameViewport && Cutscene.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Cutscene.ToSharedRef());
		Cutscene.Reset();
	}

	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

void AEyesorePlayerController::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
