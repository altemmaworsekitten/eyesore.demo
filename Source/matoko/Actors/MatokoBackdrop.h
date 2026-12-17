#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MatokoBackdrop.generated.h"

class UPaperSpriteComponent;
class UPaperSprite;

// The night panorama behind the dream: city silhouettes, the moon,
// things that should not be floating there. No collision, pure paint.
UCLASS()
class MATOKO_API AMatokoBackdrop : public AActor
{
	GENERATED_BODY()

public:
	AMatokoBackdrop();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Paper")
	TObjectPtr<UPaperSpriteComponent> Sprite;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Paper")
	TObjectPtr<UPaperSprite> SpriteAsset;
};
