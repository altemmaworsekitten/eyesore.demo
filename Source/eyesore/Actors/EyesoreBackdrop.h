#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyesoreBackdrop.generated.h"

class UPaperSpriteComponent;
class UPaperSprite;

// The night panorama behind the dream: city silhouettes, the moon,
// things that should not be floating there. No collision, pure paint.
UCLASS()
class EYESORE_API AEyesoreBackdrop : public AActor
{
	GENERATED_BODY()

public:
	AEyesoreBackdrop();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Paper")
	TObjectPtr<UPaperSpriteComponent> Sprite;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Paper")
	TObjectPtr<UPaperSprite> SpriteAsset;
};
