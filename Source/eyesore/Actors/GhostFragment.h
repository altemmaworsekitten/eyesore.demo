#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GhostFragment.generated.h"

class UPaperSpriteComponent;
class UPaperSprite;
class USphereComponent;

// A shard of somebody's ghost, still humming. The shelled city is
// full of them; the hero collects them and feels briefly euphoric.
UCLASS()
class EYESORE_API AGhostFragment : public AActor
{
	GENERATED_BODY()

public:
	AGhostFragment();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Paper")
	TObjectPtr<UPaperSpriteComponent> Sprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Paper")
	TObjectPtr<USphereComponent> PickupZone;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	TObjectPtr<UPaperSprite> SpriteAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup", meta = (ClampMin = "1"))
	int32 GhostValue = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	bool bDestroyOnPickup = true;

	UPROPERTY(EditAnywhere, Category = "Pickup", meta = (ClampMin = "0.0"))
	float BobAmplitude = 12.f;

	UPROPERTY(EditAnywhere, Category = "Pickup", meta = (ClampMin = "0.01"))
	float BobSpeed = 2.5f;

private:
	FVector SpawnLocation = FVector::ZeroVector;
	float BobPhase = 0.f;
};
