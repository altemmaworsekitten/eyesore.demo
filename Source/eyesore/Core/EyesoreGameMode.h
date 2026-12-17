#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EyesoreSegmentTrigger.h"
#include "EyesoreGameMode.generated.h"

// The level is authored in the editor: slabs, phantoms, shards, segment
// triggers and checkpoints are placed by hand. The game mode only owns
// the run-wide state (which segment we are in, where we respawn) and the
// viewport flags.
UCLASS()
class EYESORE_API AEyesoreGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEyesoreGameMode();

	UFUNCTION(BlueprintCallable, Category = "Segments")
	void EnterSegment(EEyesoreSegment NewSegment);

	UFUNCTION(BlueprintCallable, Category = "Checkpoints")
	void SetCheckpoint(FVector Point);

	UFUNCTION(BlueprintPure, Category = "Segments")
	EEyesoreSegment GetSegment() const { return CurrentSegment; }

	UFUNCTION(BlueprintPure, Category = "Checkpoints")
	bool HasCheckpoint() const { return bHasCheckpoint; }

protected:
	virtual void BeginPlay() override;

private:
	EEyesoreSegment CurrentSegment = EEyesoreSegment::Run;
	FVector Checkpoint = FVector::ZeroVector;
	bool bHasCheckpoint = false;
};
