#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyesoreSegmentTrigger.generated.h"

class UBoxComponent;

// One linear level, four rule sets. A trigger zone hands the run to the
// next segment (katana run, pseudo-3D race, DDR dance, boss); the game
// mode reacts in EnterSegment.
UENUM(BlueprintType)
enum class EEyesoreSegment : uint8
{
	Run UMETA(DisplayName = "Run"),
	Race UMETA(DisplayName = "Race"),
	Dance UMETA(DisplayName = "Dance"),
	Boss UMETA(DisplayName = "Boss")
};

UCLASS()
class EYESORE_API AEyesoreSegmentTrigger : public AActor
{
	GENERATED_BODY()

public:
	AEyesoreSegmentTrigger();
	void MovePastRunStart(const FVector& Start, const FVector& HeroExtent);

	UFUNCTION(BlueprintPure, Category = "Segment")
	EEyesoreSegment GetSegment() const { return Segment; }

protected:
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Segment")
	TObjectPtr<UBoxComponent> Zone;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Segment")
	EEyesoreSegment Segment = EEyesoreSegment::Run;

	// Half-extents: the level runs along X, the play plane is Y=0.
	UPROPERTY(EditAnywhere, Category = "Segment", meta = (ClampMin = "1.0"))
	float Width = 96.f;

	UPROPERTY(EditAnywhere, Category = "Segment", meta = (ClampMin = "1.0"))
	float Height = 300.f;

private:
	bool bFired = false;
};
