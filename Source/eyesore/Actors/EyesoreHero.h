#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EyesoreHero.generated.h"

class UPaperFlipbookComponent;
class UPaperFlipbook;
class UHealthComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

// ENA-style mood: the hero flips between mania and emptiness.
// Euphoric: warm tint. Despair: cold blue. Picking a ghost fragment
// brings mania back; taking damage or dying drains it away.
UENUM(BlueprintType)
enum class EEyesoreMood : uint8
{
	Euphoric UMETA(DisplayName = "Euphoric"),
	Despair UMETA(DisplayName = "Despair")
};

UCLASS()
class EYESORE_API AEyesoreHero : public ACharacter
{
	GENERATED_BODY()

public:
	AEyesoreHero();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "Ghosts")
	void AddGhosts(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "Ghosts")
	int32 GetGhosts() const { return Ghosts; }

	UFUNCTION(BlueprintCallable, Category = "Mood")
	void SetMood(EEyesoreMood NewMood);

	UFUNCTION(BlueprintPure, Category = "Mood")
	EEyesoreMood GetMood() const { return Mood; }

	// The race and the dance own the input for a while; the run hands it
	// back through the same flag.
	UFUNCTION(BlueprintCallable, Category = "Input")
	void SetControlEnabled(bool bEnabled);
	bool CanTakeEnemyHit() const { return bControlEnabled && !bIsDead; }
	bool ReceiveEnemyHit(float Damage, double SourceX);
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category = "Input")
	bool IsControlEnabled() const { return bControlEnabled; }

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void ApplyDefaultMappingContext();

	// --- input ---
	void Move(const FInputActionValue& Value);
	void StartJump();
	void StopJump();
	void StartFastFall();
	void StopFastFall();
	void Slash();
	void ResolveSlash();
	void Respawn();

	// --- visuals ---
	void UpdateFacing(float Horizontal);
	void UpdateAnimationState();
	void PlayFlipbook(UPaperFlipbook* NewFlipbook, bool bLoop);

	// --- health ---
	UFUNCTION()
	void HandleHealthChanged(float NewHealth, float MaxHealth);

	UFUNCTION()
	void HandleDied(AActor* DeadActor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Paper")
	TObjectPtr<UPaperFlipbookComponent> Flipbook;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> SideViewCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> FastFallAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> SlashAction;

	UPROPERTY(EditDefaultsOnly, Category = "Anim")
	TObjectPtr<UPaperFlipbook> IdleFlipbook;

	UPROPERTY(EditDefaultsOnly, Category = "Anim")
	TObjectPtr<UPaperFlipbook> RunFlipbook;

	UPROPERTY(EditDefaultsOnly, Category = "Anim")
	TObjectPtr<UPaperFlipbook> JumpFlipbook;

	UPROPERTY(EditDefaultsOnly, Category = "Anim")
	TObjectPtr<UPaperFlipbook> FallFlipbook;

	UPROPERTY(EditDefaultsOnly, Category = "Anim")
	TObjectPtr<UPaperFlipbook> DeathFlipbook;

	UPROPERTY(EditDefaultsOnly, Category = "Anim")
	TObjectPtr<UPaperFlipbook> SlashFlipbook;

	// The swing lasts this long; the locomotion state machine waits it out.
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.05"))
	float SlashDuration = 0.45f;

	UPROPERTY(EditDefaultsOnly, Category = "Mood", meta = (ClampMin = "0.0"))
	float CoyoteTime = 0.12f;

	// WASD: S while airborne pulls the shell down faster.
	UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float BaseGravityScale = 1.75f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float FastFallGravityScale = 3.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Ghosts")
	int32 Ghosts = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Mood")
	EEyesoreMood Mood = EEyesoreMood::Euphoric;

private:
	UPROPERTY(Transient)
	TObjectPtr<UPaperFlipbook> CurrentFlipbook;

	// Homework: jump is still allowed for CoyoteTime seconds after
	// walking off a ledge.
	float CoyoteLeft = 0.f;

	bool bWantsFastFall = false;

	bool bIsDead = false;

	bool bIsSlashing = false;
	float SlashTime = 0.f;
	float HitCooldown = 0.f;
	double Facing = 1.0;
	FVector SpawnPoint = FVector::ZeroVector;
	TSet<TWeakObjectPtr<AActor>> SlashHits;

	bool bControlEnabled = true;
};
