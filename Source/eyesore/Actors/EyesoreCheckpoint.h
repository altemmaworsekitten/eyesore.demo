#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyesoreCheckpoint.generated.h"

class UBoxComponent;

// A checkpoint the level places by hand. Walking through it stores the
// respawn point in the game mode.
UCLASS()
class EYESORE_API AEyesoreCheckpoint : public AActor
{
	GENERATED_BODY()

public:
	AEyesoreCheckpoint();

protected:
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Checkpoint")
	TObjectPtr<UBoxComponent> Zone;

	UPROPERTY(EditAnywhere, Category = "Checkpoint", meta = (ClampMin = "1.0"))
	float Width = 96.f;

	UPROPERTY(EditAnywhere, Category = "Checkpoint", meta = (ClampMin = "1.0"))
	float Height = 300.f;

private:
	bool bActivated = false;
};
