#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EyesoreBoss.generated.h"

class UPaperFlipbookComponent;
class UPaperFlipbook;
class UHealthComponent;
class AEyesoreHero;

// The thing at the end of the run. Three katana cuts kill it; it answers
// with a shove whenever the shell gets close, faster in later phases.
UCLASS()
class EYESORE_API AEyesoreBoss : public ACharacter
{
	GENERATED_BODY()

public:
	AEyesoreBoss();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "Boss")
	float GetHealthPercent() const;
	bool IsEncounterActive() const;
	void SetEncounterActive();
	void ResetEncounter();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Paper")
	TObjectPtr<UPaperFlipbookComponent> Flipbook;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY(EditDefaultsOnly, Category = "Anim")
	TObjectPtr<UPaperFlipbook> WalkFlipbook;

	UPROPERTY(EditAnywhere, Category = "Boss", meta = (ClampMin = "0.1"))
	float AttackCooldown = 2.5f;

	UPROPERTY(EditAnywhere, Category = "Boss", meta = (ClampMin = "0.0"))
	float AttackDamage = 20.f;

	UPROPERTY(EditAnywhere, Category = "Boss", meta = (ClampMin = "0.0"))
	float AttackRange = 170.f;

private:
	bool IsInAttackRange(const AEyesoreHero& Hero) const;
	void SetWindup(bool bEnabled);

	float AttackTimer = 0.f;
	bool bEncounterActive = false;
	bool bWindingUp = false;
};
