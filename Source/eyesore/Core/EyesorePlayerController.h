#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EyesorePlayerController.generated.h"

class SEyesoreMenu;
class SEyesoreCutscene;

UCLASS()
class EYESORE_API AEyesorePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AEyesorePlayerController();

	// Shows a full-screen story slide; NEXT hands control back through
	// EndCutscene. Used by the intro and by the boss segment.
	void ShowCutscene(const FText& Text);

protected:
	virtual void BeginPlay() override;

	// Slate menu callbacks.
	void StartRun();
	void QuitGame();

private:
	void EndCutscene();

	TSharedPtr<SEyesoreMenu> Menu;
	TSharedPtr<SEyesoreCutscene> Cutscene;
};
