#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MatokoPlayerController.generated.h"

UCLASS()
class MATOKO_API AMatokoPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMatokoPlayerController();

protected:
	virtual void BeginPlay() override;
};
