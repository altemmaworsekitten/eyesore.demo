#include "MatokoPlayerController.h"

AMatokoPlayerController::AMatokoPlayerController()
{
	// No cursor in the dream: keyboard and gamepad only.
	bShowMouseCursor = false;
}

void AMatokoPlayerController::BeginPlay()
{
	Super::BeginPlay();

	SetInputMode(FInputModeGameOnly());
}


