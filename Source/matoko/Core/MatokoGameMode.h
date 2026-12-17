#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MatokoGameMode.generated.h"

class AMatokoBlock;

UCLASS()
class MATOKO_API AMatokoGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMatokoGameMode();

protected:
	virtual void BeginPlay() override;

	AMatokoBlock* SpawnBlock(float CenterX, float CenterZ, float WidthBlocks);
};
