#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "MetroDemo.generated.h"

USTRUCT()
struct FMetroEnemy
{
	GENERATED_BODY()
	float X = 840.f;
	float Y = 330.f;
	float Clock = 0.f;
	float Cooldown = 0.f;
	float Swing = 0.f;
	int32 Health = 1;
	int32 Type = 1;
	int32 Wave = 1;
	int32 Slot = 0;
	bool bRight = false;
	bool bEntered = false;
	bool bMoving = false;
	bool bGuard = false;
	float Hurt = 0.f;
	float Charge = 0.f;
	bool bShotFired = false;
};

struct FMetroProjectile
{
	float X = 0.f;
	float Y = 0.f;
	float Velocity = 0.f;
	float Life = 0.f;
};

enum class EMetroPhase : uint8 { Menu, Settings, Arrival, ExitTrain, EnemiesEnter, Fight, Departure, Won, Dead, GuardFlee };

UCLASS()
class EYESORE_API AMetroDemoController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaSeconds) override;
	virtual void SetupInputComponent() override;
	EMetroPhase Phase = EMetroPhase::Menu;
	TArray<FMetroEnemy> Enemies;
	TArray<FMetroProjectile> Projectiles;
	float Time = 0.f;
	float TotalTime = 0.f;
	float HeroX = 0.f;
	float HeroY = 330.f;
	float WalkClock = 0.f;
	float CameraShift = 0.f;
	int32 Wave = 0;
	float VerticalSpeed = 0.f;
	float AttackTime = 0.f;
	float HurtTime = 0.f;
	float DashTime = 0.f;
	float DashCooldown = 0.f;
	float DashDirection = 1.f;
	int32 Health = 4;
	bool bFacingRight = true;
	bool bMoving = false;
	bool bStrikeHit = false;
	bool bFullscreen = false;
	bool bReducedMotion = false;
	bool bMusicEnabled = true;
	float Volume = .7f;
	FVector2D Mouse = FVector2D(-1.f);

private:
	void SetPhase(EMetroPhase NewPhase);
	void HandleScreenInput();
	void TickFight(float DeltaSeconds);
	void TickShooter(FMetroEnemy& Enemy, float DeltaSeconds);
	void TickSkater(FMetroEnemy& Enemy, float DeltaSeconds);
	void TickProjectiles(float DeltaSeconds);
	void TakeHit(float SourceX, float Knockback = 28.f);
	void RequestDash();
	void StartLevel();
	void ReturnToMenu();
	void Attack();
	void RequestAttack();
	void ResolveStrike();
	void PlayEffect(const TCHAR* Name);
	void StartMusic();
	UPROPERTY()
	TObjectPtr<class UAudioComponent> Music;
	bool bStrikeResolved = true;
	bool bAttackQueued = false;
	bool bDashQueued = false;
	bool bAdjustingVolume = false;
	float RetreatTarget = 0.f;
	void StartWave();
	
};

UCLASS()
class EYESORE_API AMetroDemoHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

private:
	UPROPERTY()
	TMap<FName, TObjectPtr<UTexture2D>> Textures;
	float Scale = 1.f;
	FVector2D Offset = FVector2D::ZeroVector;
	void Rect(float X, float Y, float W, float H, const FLinearColor& Color);
	void Image(FName Name, float X, float Y, float W, float H, int32 Frame = 0, int32 Frames = 1, bool bFlip = false);
	void Label(const FString& Text, float X, float Y, float Size, const FLinearColor& Color, bool bCentered = false);
	void Button(const FString& Text, float X, float Y, float W, const FVector2D& Mouse);
	void Station(float TrainX, bool bTrainVisible, int32 DoorFrame, float Clock);
	void Character(FName Sheet, float X, float Y, float Time, int32 Frames, bool bRight, bool bDead = false, float SpriteScale = 1.f, float SequenceDuration = 0.f);
	void HeroDeath(float X, float Y, float Time, bool bRight);
};

UCLASS()
class EYESORE_API AMetroDemoGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMetroDemoGameMode();
};
