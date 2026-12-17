#include "EyesorePlayerController.h"

#include "Engine/GameViewportClient.h"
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
}

void AEyesorePlayerController::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
