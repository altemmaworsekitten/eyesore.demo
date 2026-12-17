#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EyesorePlayerController.generated.h"

UCLASS()
class EYESORE_API AEyesorePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AEyesorePlayerController();

protected:
	virtual void BeginPlay() override;
};
