#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EyesoreGameMode.generated.h"

class AEyesoreBlock;

UCLASS()
class EYESORE_API AEyesoreGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEyesoreGameMode();

protected:
	virtual void BeginPlay() override;

	AEyesoreBlock* SpawnBlock(float CenterX, float CenterZ, float WidthBlocks);
};
