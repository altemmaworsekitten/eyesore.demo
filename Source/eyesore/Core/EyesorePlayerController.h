#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EyesorePlayerController.generated.h"

class SEyesoreMenu;

UCLASS()
class EYESORE_API AEyesorePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AEyesorePlayerController();

protected:
	virtual void BeginPlay() override;

	// Slate menu callbacks.
	void StartRun();
	void QuitGame();

private:
	TSharedPtr<SEyesoreMenu> Menu;
};
