#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EyesorePlayerController.generated.h"

class SEyesoreMenu;
class SEyesoreCutscene;
class SEyesoreRace;
class SEyesoreDance;
class SEyesoreBossBar;
class AEyesoreBoss;
class UInputAction;
struct FInputActionValue;
struct FDanceNote;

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
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupInputComponent() override;

	// Slate menu callbacks.
	void StartRun();
	void QuitGame();

	// Race segment: the controller owns the simulation, the widget paints.
	void StartRace();
	void EndRace();
	void RaceMove(const FInputActionValue& Value);

	// Dance segment: beat map, score and the three looks.
	void StartDance();
	void EndDance();

	// Boss segment: the bar follows the actor placed on the level.
	void StartBoss();
	void EndBoss();
	void HitDance(int32 Dir);
	void HitLeft() { HitDance(0); }
	void HitDown() { HitDance(1); }
	void HitUp() { HitDance(2); }
	void HitRight() { HitDance(3); }
	void StartRound();

private:
	void EndCutscene();

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DanceLeftAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DanceDownAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DanceUpAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DanceRightAction;

	TSharedPtr<SEyesoreMenu> Menu;
	TSharedPtr<SEyesoreCutscene> Cutscene;
	TSharedPtr<SEyesoreRace> RaceWidget;
	TSharedPtr<SEyesoreDance> DanceWidget;
	TSharedPtr<SEyesoreBossBar> BossBar;
	TObjectPtr<AEyesoreBoss> Boss;

	bool bRacing = false;
	float RaceSpeed = 0.f;
	float RaceX = 0.f;
	float RaceDistance = 0.f;
	TArray<FVector2D> Traffic;

	bool bDancing = false;
	TArray<FDanceNote> Notes;
	float DanceTime = 0.f;
	int32 DanceRound = 0;
	int32 DanceScore = 0;
};
