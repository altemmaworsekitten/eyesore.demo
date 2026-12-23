#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "MetroDemo.h"
#include "EyesoreNetwork.generated.h"

/**
 * Состояние игры с репликацией (лаба 9.3):
 * - HeroHealth — UPROPERTY(ReplicatedUsing=OnRep_HeroHealth) + DOREPLIFETIME;
 * - HeroPosition — реплицируется на клиентов;
 * - ServerHeroAction — Server RPC с проверкой HasAuthority();
 * - bReplicates / bAlwaysRelevant / NetCullDistanceSquared.
 */
UCLASS()
class EYESORE_API AEyesoreGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AEyesoreGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(ReplicatedUsing = OnRep_HeroHealth, BlueprintReadOnly)
	int32 HeroHealth = 4;

	UPROPERTY(ReplicatedUsing = OnRep_HeroPosition, BlueprintReadOnly)
	FVector2D HeroPosition = FVector2D::ZeroVector;

	UPROPERTY(Replicated, BlueprintReadOnly)
	int32 Wave = 0;

	/** Тот же сигнал, что слушает HUD, но приходит и на клиентов через OnRep. */
	UPROPERTY(BlueprintAssignable)
	FMetroHealthChanged OnHealthChanged;

	UFUNCTION()
	void OnRep_HeroHealth();

	UFUNCTION()
	void OnRep_HeroPosition();

	void SetHeroHealth(int32 NewHealth);
	void SetHeroPosition(FVector2D NewPosition);

	int32 GetMaxHealth() const { return 4; }
};

/**
 * Реплицируемый аватар героя: демонстрация bReplicates + SetReplicateMovement.
 * Движения через CharacterMovement в демо нет, поэтому трансформ обновляется
 * вручную через SetReplicatedMovement (так же делает UCharacterMovementComponent).
 */
UCLASS()
class EYESORE_API AEyesoreHeroAvatar : public AActor
{
	GENERATED_BODY()

public:
	AEyesoreHeroAvatar();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<class USceneComponent> Root;

	void SetHeroPosition(FVector2D NewPosition);
};
