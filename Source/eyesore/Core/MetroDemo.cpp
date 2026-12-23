#include "MetroDemo.h"
#include "EyesoreNetwork.h"

#include "Components/AudioComponent.h"
#include "Components/InputComponent.h"
#include "Sound/SoundBase.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
	constexpr float FloorY = 365.f;
	constexpr float SlashDuration = .34f;
	constexpr float StrikeStart = .06f;
	constexpr float StrikeEnd = .18f;
	constexpr float DashDuration = .23f;
	constexpr float WorldLeft = -480.f;
	constexpr float StairStart = 704.f;
	constexpr float StairEnd = 928.f;
	const FLinearColor White(0.94f, 0.96f, 1.f);
	const FLinearColor Cyan(0.28f, 0.95f, 0.88f);
	const FLinearColor Gold(1.f, 0.78f, 0.25f);
	const FLinearColor Dark(0.018f, 0.026f, 0.07f);
	bool Contains(FVector2D P, float X, float Y, float W, float H)
	{
		return P.X >= X && P.X <= X + W && P.Y >= Y && P.Y <= Y + H;
	}
	float StairY(float X)
	{
		return FloorY - FMath::Clamp((X - StairStart) / (StairEnd - StairStart), 0.f, 1.f) * 196.f;
	}
}

AMetroDemoGameMode::AMetroDemoGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AMetroDemoController::StaticClass();
	HUDClass = AMetroDemoHUD::StaticClass();
	GameStateClass = AEyesoreGameState::StaticClass();
}

void AMetroDemoController::BeginPlay()
{
	Super::BeginPlay();
	UGameUserSettings* Settings = GEngine->GetGameUserSettings();
	bFullscreen = Settings && Settings->GetFullscreenMode() != EWindowMode::Windowed;
	GConfig->GetBool(TEXT("/Script/eyesore.MetroDemoSettings"), TEXT("ReducedMotion"), bReducedMotion, GGameUserSettingsIni);
	GConfig->GetBool(TEXT("/Script/eyesore.MetroDemoSettings"), TEXT("Music"), bMusicEnabled, GGameUserSettingsIni);
	GConfig->GetFloat(TEXT("/Script/eyesore.MetroDemoSettings"), TEXT("Volume"), Volume, GGameUserSettingsIni);
	Volume = FMath::Clamp(Volume, 0.f, 1.f);
	SetPhase(GetWorld()->GetMapName().Contains(TEXT("MetroMenu")) ? EMetroPhase::Menu : EMetroPhase::Arrival);
	StartMusic();
	if (HasAuthority() && !HeroAvatar)
	{
		HeroAvatar = GetWorld()->SpawnActor<AEyesoreHeroAvatar>(
			AEyesoreHeroAvatar::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
		UE_LOG(LogTemp, Display, TEXT("[eyesore] net: hero avatar spawned on server"));
	}
	if (Phase == EMetroPhase::Arrival)
	{
		FMetroEnemy Guard;
		Guard.X = StairStart - 25.f;
		Guard.Y = FloorY;
		Guard.Type = 2;
		Guard.Health = 1;
		Guard.bEntered = true;
		Guard.bGuard = true;
		Guard.Wave = 0;
		Enemies.Add(Guard);
	}
}

void AMetroDemoController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::J, IE_Pressed, this, &AMetroDemoController::RequestAttack);
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Right, IE_Pressed, this, &AMetroDemoController::RequestAttack);
	InputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &AMetroDemoController::RequestDash);
	InputComponent->BindKey(EKeys::K, IE_Pressed, this, &AMetroDemoController::RequestDash);
	InputComponent->BindKey(EKeys::Gamepad_LeftShoulder, IE_Pressed, this, &AMetroDemoController::RequestDash);
	InputComponent->BindKey(EKeys::N, IE_Pressed, this, &AMetroDemoController::RequestNetworkSync);
}

void AMetroDemoController::RequestNetworkSync()
{
	AEyesoreGameState* GS = GetWorld()->GetGameState<AEyesoreGameState>();
	if (!GS) return;
	UE_LOG(LogTemp, Display, TEXT("[eyesore] net: client requests sync (role %d)"), static_cast<int32>(GetLocalRole()));
	ServerHeroAction(FVector2D(HeroX, HeroY));
}

bool AMetroDemoController::ServerHeroAction_Validate(FVector2D ClientPosition)
{
	return true;
}

void AMetroDemoController::ServerHeroAction_Implementation(FVector2D ClientPosition)
{
	if (!HasAuthority())
	{
		UE_LOG(LogTemp, Warning, TEXT("[eyesore] net: ServerHeroAction ignored, no authority"));
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("[eyesore] net: ServerHeroAction from client pos %s"), *ClientPosition.ToString());
	if (AEyesoreGameState* GS = GetWorld()->GetGameState<AEyesoreGameState>())
		GS->SetHeroPosition(ClientPosition);
}

void AMetroDemoController::PushGameState()
{
	AEyesoreGameState* GS = GetWorld()->GetGameState<AEyesoreGameState>();
	if (!GS) return;
	GS->SetHeroHealth(Health);
	GS->SetHeroPosition(FVector2D(HeroX, HeroY));
	GS->Wave = Wave;
	if (HeroAvatar) HeroAvatar->SetHeroPosition(FVector2D(HeroX, HeroY));
}

void AMetroDemoController::RequestAttack()
{
	if (Phase != EMetroPhase::Fight) return;
	if (AttackTime <= 0.f && DashTime <= 0.f)
	{
		bAttackQueued = false;
		Attack();
	}
	else bAttackQueued = true;
}

void AMetroDemoController::RequestDash()
{
	if (Phase == EMetroPhase::Fight) bDashQueued = true;
}

void AMetroDemoController::SetPhase(EMetroPhase NewPhase)
{
	Phase = NewPhase;
	Time = 0.f;
	bShowMouseCursor = Phase == EMetroPhase::Menu || Phase == EMetroPhase::Settings || Phase == EMetroPhase::Won;
	if (bShowMouseCursor)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(Mode);
	}
	else
	{
		FInputModeGameOnly Mode;
		Mode.SetConsumeCaptureMouseDown(false);
		SetInputMode(Mode);
	}
	UE_LOG(LogTemp, Display, TEXT("[eyesore] metro phase %d"), static_cast<int32>(Phase));
}

void AMetroDemoController::StartLevel()
{
	UGameplayStatics::OpenLevel(this, TEXT("MetroLevel"));
}

void AMetroDemoController::ReturnToMenu()
{
	UGameplayStatics::OpenLevel(this, TEXT("MetroMenu"));
}

void AMetroDemoController::HandleScreenInput()
{
	if (WasInputKeyJustPressed(EKeys::Escape))
	{
		if (Phase == EMetroPhase::Settings) SetPhase(EMetroPhase::Menu);
		else if (Phase != EMetroPhase::Menu) ReturnToMenu();
		return;
	}
	const bool Click = WasInputKeyJustPressed(EKeys::LeftMouseButton);
	if (Phase == EMetroPhase::Settings)
	{
		if (Click && Contains(Mouse, 70, 415, 350, 48)) bAdjustingVolume = true;
		if (bAdjustingVolume)
		{
			if (IsInputKeyDown(EKeys::LeftMouseButton))
			{
				Volume = FMath::Clamp((Mouse.X - 90.f) / 310.f, 0.f, 1.f);
				if (Music) Music->SetVolumeMultiplier(.60f * Volume);
				GConfig->SetFloat(TEXT("/Script/eyesore.MetroDemoSettings"), TEXT("Volume"), Volume, GGameUserSettingsIni);
			}
			else
			{
				GConfig->Flush(false, GGameUserSettingsIni);
				bAdjustingVolume = false;
				UE_LOG(LogTemp, Display, TEXT("[eyesore] metro volume: %d%%"), FMath::RoundToInt(Volume * 100.f));
			}
			return;
		}
	}
	if (Phase == EMetroPhase::Menu)
	{
		if (WasInputKeyJustPressed(EKeys::Enter) || (Click && Contains(Mouse, 70, 235, 250, 48))) StartLevel();
		else if (Click && Contains(Mouse, 70, 295, 250, 48)) SetPhase(EMetroPhase::Settings);
		else if (Click && Contains(Mouse, 70, 355, 250, 48)) UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
	}
	else if (Phase == EMetroPhase::Settings && Click)
	{
		if (Contains(Mouse, 70, 235, 350, 48))
		{
			if (UGameUserSettings* Settings = GEngine->GetGameUserSettings())
			{
				bFullscreen = !bFullscreen;
				Settings->SetFullscreenMode(bFullscreen ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
				Settings->ApplySettings(false);
				Settings->SaveSettings();
			}
		}
		else if (Contains(Mouse, 70, 295, 350, 48))
		{
			bReducedMotion = !bReducedMotion;
			GConfig->SetBool(TEXT("/Script/eyesore.MetroDemoSettings"), TEXT("ReducedMotion"), bReducedMotion, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
		else if (Contains(Mouse, 70, 355, 350, 48))
		{
			bMusicEnabled = !bMusicEnabled;
			GConfig->SetBool(TEXT("/Script/eyesore.MetroDemoSettings"), TEXT("Music"), bMusicEnabled, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
			if (bMusicEnabled) StartMusic();
			else if (Music) Music->Stop();
		}
		else if (Contains(Mouse, 70, 475, 350, 48)) SetPhase(EMetroPhase::Menu);
	}
	else if (Phase == EMetroPhase::Won && (WasInputKeyJustPressed(EKeys::Enter) || (Click && Contains(Mouse, 355, 335, 250, 48)))) ReturnToMenu();
}

void AMetroDemoController::PlayerTick(float DeltaSeconds)
{
	Super::PlayerTick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	TotalTime += Dt;
	for (FMetroEnemy& Enemy : Enemies)
	{
		if (Enemy.Health <= 0) Enemy.Clock += Dt;
		Enemy.Hurt = FMath::Max(0.f, Enemy.Hurt - Dt);
		UpdateEnemyState(Enemy, Dt);
	}
	int32 Width, Height;
	GetViewportSize(Width, Height);
	float X, Y;
	if (Width > 0 && Height > 0 && GetMousePosition(X, Y))
	{
		const float S = FMath::Min(Width / 960.f, Height / 540.f);
		Mouse = (FVector2D(X, Y) - FVector2D((Width - 960.f * S) * .5f, (Height - 540.f * S) * .5f)) / S;
	}
	HandleScreenInput();
	if (bMusicEnabled && Music && !Music->IsPlaying()) Music->Play();
	if (HasAuthority()) PushGameState();
	const float DesiredShift = Phase == EMetroPhase::Fight || Phase == EMetroPhase::Departure
		? FMath::Clamp(260.f - HeroX, 0.f, -WorldLeft) : Phase == EMetroPhase::Dead ? CameraShift : 0.f;
	CameraShift = FMath::FInterpTo(CameraShift, DesiredShift, Dt, 5.f);

	switch (Phase)
	{
	case EMetroPhase::Arrival:
		if (Time >= 4.5f)
		{
			HeroX = 154.f;
			HeroY = FloorY - 18.f;
			PlayEffect(TEXT("Slide_door_open"));
			SetPhase(EMetroPhase::ExitTrain);
		}
		break;
	case EMetroPhase::ExitTrain:
		if (Time >= .9f)
		{
			const float OldX = HeroX;
			HeroX = FMath::Min(340.f, HeroX + Dt * 105.f);
			HeroY = FMath::Min(FloorY, HeroY + Dt * 58.f);
			WalkClock += (HeroX - OldX) / 85.f;
			bMoving = true;
			if (HeroX >= 340.f)
			{
				bMoving = false;
				PlayEffect(TEXT("Slide_door_close"));
				StartWave();
			}
		}
		break;
	case EMetroPhase::EnemiesEnter:
		{
			const float OldX = HeroX;
			HeroX = FMath::Max(RetreatTarget, HeroX - Dt * 155.f);
			HeroY = FMath::Min(FloorY, HeroY + Dt * 300.f);
			WalkClock += FMath::Abs(HeroX - OldX) / 85.f;
			bMoving = !FMath::IsNearlyEqual(HeroX, OldX);
			bFacingRight = !bMoving;
		}
		for (FMetroEnemy& E : Enemies)
		{
			if (E.Wave != Wave || E.Health <= 0) continue;
			E.Clock += Dt;
			if (E.Clock >= 0.f)
			{
				const float TargetX = 440.f + E.Slot * 63.f;
				const float OldX = E.X;
				E.X = FMath::Max(TargetX, E.X - Dt * 130.f);
				E.bMoving = E.X != OldX;
				E.Y = StairY(E.X);
				E.bEntered = true;
			}
		}
		if (Time >= 5.2f)
		{
			bMoving = false;
			bFacingRight = true;
			SetPhase(EMetroPhase::Fight);
		}
		break;
	case EMetroPhase::Fight:
		TickFight(Dt);
		break;
	case EMetroPhase::GuardFlee:
		if (Time >= .60f)
		{
			for (FMetroEnemy& Guard : Enemies)
			{
				if (!Guard.bGuard) continue;
				Guard.X += Dt * 235.f;
				Guard.Y = StairY(Guard.X);
				Guard.Clock += Dt * 1.7f;
				Guard.bMoving = true;
				if (Guard.X >= 1000.f)
				{
					Guard.bEntered = false;
					SetPhase(EMetroPhase::Departure);
				}
			}
		}
		break;
	case EMetroPhase::Departure:
		{
			bFacingRight = true;
			AttackTime = 0.f;
			const float OldX = HeroX;
			const float OldY = HeroY;
			HeroX = FMath::Min(1000.f, HeroX + Dt * 100.f);
			HeroY = StairY(HeroX);
			WalkClock += FVector2D(HeroX - OldX, HeroY - OldY).Size() / 85.f;
			bMoving = true;
			if (HeroX >= 1000.f) SetPhase(EMetroPhase::Won);
		}
		break;
	case EMetroPhase::Dead:
		HeroY = FMath::Min(FloorY, HeroY + Dt * 320.f);
		if (Time >= 2.35f) StartLevel();
		break;
	default:
		break;
	}
}

void AMetroDemoController::StartWave()
{
	++Wave;
	RetreatTarget = FMath::Clamp(FMath::Min(HeroX - 95.f, 255.f), WorldLeft + 35.f, 255.f);
	VerticalSpeed = 0.f;
	const TArray<TArray<int32>> Waves = {{1, 2}, {3, 1, 3}, {2, 3, 1, 2}};
	for (int32 I = 0; I < Waves[Wave - 1].Num(); ++I)
	{
		FMetroEnemy E;
		E.X = StairEnd;
		E.Y = StairY(E.X);
		E.Clock = -(CameraShift > 100.f ? .85f : .15f) - I * .55f;
		E.Type = Waves[Wave - 1][I];
		E.Wave = Wave;
		E.Slot = I;
		E.Cooldown = I * .28f;
		Enemies.Add(E);
	}
	UE_LOG(LogTemp, Display, TEXT("[eyesore] metro wave %d begins"), Wave);
	SetPhase(EMetroPhase::EnemiesEnter);
}

void AMetroDemoController::Attack()
{
	AttackTime = SlashDuration;
	bStrikeHit = false;
	bStrikeResolved = false;
}

void AMetroDemoController::ResolveStrike()
{
	FMetroEnemy* Target = nullptr;
	float Nearest = TNumericLimits<float>::Max();
	const float Direction = bFacingRight ? 1.f : -1.f;
	for (FMetroEnemy& Enemy : Enemies)
	{
		const float Distance = (Enemy.X - HeroX) * Direction;
		const float Height = FMath::Abs(HeroY - Enemy.Y);
		if (!Enemy.bEntered || Enemy.Health <= 0 || Distance < -8.f || Distance > 86.f || Height > 55.f)
		{
			continue;
		}

		const float Score = FMath::Abs(Distance) + Height;
		if (Score < Nearest)
		{
			Nearest = Score;
			Target = &Enemy;
		}
	}
	if (Target)
	{
		bStrikeResolved = true;
		bStrikeHit = true;
		if (Target->bGuard)
		{
			HeroX = FMath::Max(WorldLeft + 35.f, HeroX - 80.f);
			PlayEffect(TEXT("Bump"));
			return;
		}
		Target->Health--;
		Target->Clock = 0.f;
		Target->bMoving = false;
			Target->Swing = 0.f;
		Target->Charge = 0.f;
		Target->Hurt = .24f;
		PlayEffect(TEXT("Punch"));
		if (Target->Health <= 0)
		{
			UE_LOG(LogTemp, Display, TEXT("[eyesore] metro enemy %d defeated"), Target->Type);
		}
	}
}

void AMetroDemoController::StartMusic()
{
	if (!bMusicEnabled) return;
	if (Music)
	{
		if (!Music->IsPlaying()) Music->Play();
		return;
	}
	const TCHAR* Track = Phase == EMetroPhase::Menu || Phase == EMetroPhase::Settings
		? TEXT("Track_Intro") : TEXT("Track_Industrial");
	const FString Path = FString::Printf(TEXT("/Game/Sounds_Music/Music/WAV/%s.%s"), Track, Track);
	if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *Path))
	{
		Music = UGameplayStatics::SpawnSound2D(this, Sound, .60f * Volume, 1.f, 0.f, nullptr, false, false);
		UE_LOG(LogTemp, Display, TEXT("[eyesore] metro music: %s"), Track);
	}
}

void AMetroDemoController::PlayEffect(const TCHAR* Name)
{
	const FString Path = FString::Printf(TEXT("/Game/Sounds_Music/Sounds/%s.%s"), Name, Name);
	if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *Path))
		UGameplayStatics::PlaySound2D(this, Sound, .93f * Volume);
}

void AMetroDemoController::TakeHit(float SourceX, float Knockback)
{
	if (HurtTime > 0.f || DashTime > 0.f || Health <= 0) return;
	--Health;
	HurtTime = .85f;
	PlayEffect(TEXT("Bump"));
	HeroX = FMath::Clamp(HeroX + (HeroX < SourceX ? -Knockback : Knockback),
		WorldLeft + 35.f, StairStart);
	UE_LOG(LogTemp, Display, TEXT("[eyesore] metro hero HP %d"), Health);
	if (AEyesoreGameState* GS = GetWorld()->GetGameState<AEyesoreGameState>())
		GS->SetHeroHealth(Health);
}

FMetroProjectile* AMetroDemoController::AcquireProjectile()
{
	for (int32 I = 0; I < ProjectilePoolSize; ++I)
	{
		if (ProjectilePool[I].Life > 0.f) continue;
		ProjectilePool[I] = FMetroProjectile{};
		++ActiveProjectiles;
		return &ProjectilePool[I];
	}
	UE_LOG(LogTemp, Warning, TEXT("[eyesore] projectile pool empty, shot skipped"));
	return nullptr;
}

void AMetroDemoController::ReleaseProjectile(FMetroProjectile* Shot)
{
	if (!Shot || Shot->Life <= 0.f) return;
	Shot->Life = 0.f;
	--ActiveProjectiles;
}

void AMetroDemoController::ResetProjectilePool()
{
	for (int32 I = 0; I < ProjectilePoolSize; ++I) ProjectilePool[I].Life = 0.f;
	ActiveProjectiles = 0;
}

EMetroEnemyState AMetroDemoController::DesiredState(const FMetroEnemy& Enemy)
{
	if (Enemy.Health <= 0) return EMetroEnemyState::Dead;
	if (Enemy.Swing > 0.f || Enemy.Charge > 0.f) return EMetroEnemyState::Attack;
	if (Enemy.bMoving) return EMetroEnemyState::Chase;
	return EMetroEnemyState::Idle;
}

void AMetroDemoController::EnterEnemyState(FMetroEnemy& Enemy, EMetroEnemyState State)
{
	switch (State)
	{
	case EMetroEnemyState::Attack:
		Enemy.bMoving = false;
		break;
	case EMetroEnemyState::Dead:
		Enemy.bMoving = false;
		Enemy.Swing = 0.f;
		Enemy.Charge = 0.f;
		break;
	default:
		break;
	}
}

void AMetroDemoController::ExitEnemyState(FMetroEnemy& Enemy, EMetroEnemyState State)
{
	switch (State)
	{
	case EMetroEnemyState::Attack:
		// Симметричный сброс: выстрел мог быть пропущен из-за пустого пула.
		Enemy.bShotFired = false;
		break;
	default:
		break;
	}
}

void AMetroDemoController::UpdateEnemyState(FMetroEnemy& Enemy, float DeltaSeconds)
{
	const EMetroEnemyState Next = DesiredState(Enemy);
	// Гистерезис: состояние меняется, только если цель держится ~0.12 c —
	// иначе bMoving дрожит на границах и состояние мигает каждый кадр.
	if (Next != Enemy.Desired)
	{
		Enemy.Desired = Next;
		Enemy.StateStable = 0.f;
		return;
	}
	Enemy.StateStable += DeltaSeconds;
	if (Next == Enemy.State || Enemy.StateStable < .12f) return;
	ExitEnemyState(Enemy, Enemy.State);
	Enemy.State = Next;
	EnterEnemyState(Enemy, Next);
	Enemy.StateStable = 0.f;
	UE_LOG(LogTemp, Display, TEXT("[eyesore] enemy %d state -> %d"), Enemy.Type, static_cast<int32>(Next));
}

void AMetroDemoController::TickShooter(FMetroEnemy& Enemy, float Dt)
{
	UpdateEnemyState(Enemy, Dt);
	const float Distance = HeroX - Enemy.X;
	if (Enemy.Swing > 0.f)
	{
		Enemy.Swing -= Dt;
		if (!Enemy.bShotFired && Enemy.Swing <= .31f)
		{
			Enemy.bShotFired = true;
			const float Direction = Enemy.bRight ? 1.f : -1.f;
			if (FMetroProjectile* Shot = AcquireProjectile())
			{
				Shot->X = Enemy.X + Direction * 32.f;
				Shot->Y = Enemy.Y - 62.f;
				Shot->Velocity = Direction * 350.f;
				Shot->Life = 2.8f;
				PlayEffect(TEXT("Blaster_laser"));
				UE_LOG(LogTemp, Display, TEXT("[eyesore] shooter fires (pool %d/%d)"),
					ActiveProjectiles, ProjectilePoolSize);
			}
			Enemy.Cooldown = 1.85f + .2f * Enemy.Slot;
		}
		return;
	}

	Enemy.bRight = Distance > 0.f;
	const float Range = FMath::Abs(Distance);
	if (Range > 285.f || Range < 150.f)
	{
		const float Direction = FMath::Sign(Distance) * (Range < 150.f ? -1.f : 1.f);
		const float OldX = Enemy.X;
		Enemy.X = FMath::Clamp(Enemy.X + Direction * 104.f * Dt, WorldLeft + 40.f, StairStart - 45.f);
		Enemy.bMoving = !FMath::IsNearlyEqual(Enemy.X, OldX);
	}
	if (Range <= 340.f && Enemy.Cooldown <= 0.f)
	{
		Enemy.Swing = .46f;
		Enemy.bShotFired = false;
		Enemy.bMoving = false;
	}
}

void AMetroDemoController::TickSkater(FMetroEnemy& Enemy, float Dt)
{
	UpdateEnemyState(Enemy, Dt);
	const float Distance = HeroX - Enemy.X;
	if (Enemy.Charge > 0.f)
	{
		Enemy.Charge = FMath::Max(0.f, Enemy.Charge - Dt);
		const float Direction = Enemy.bRight ? 1.f : -1.f;
		const float OldX = Enemy.X;
		Enemy.X = FMath::Clamp(Enemy.X + Direction * 375.f * Dt, WorldLeft + 35.f, StairStart - 30.f);
		Enemy.bMoving = !FMath::IsNearlyEqual(Enemy.X, OldX);
		if (FMath::Abs(HeroX - Enemy.X) < 36.f && FMath::Abs(HeroY - Enemy.Y) < 80.f)
		{
			TakeHit(Enemy.X, 52.f);
		}
		return;
	}
	if (Enemy.Swing > 0.f)
	{
		Enemy.Swing -= Dt;
		if (Enemy.Swing <= 0.f)
		{
			Enemy.Charge = .85f;
			Enemy.Cooldown = 1.7f;
			UE_LOG(LogTemp, Display, TEXT("[eyesore] skater charges"));
		}
		return;
	}
	Enemy.bRight = Distance > 0.f;
	if (FMath::Abs(Distance) > 280.f)
	{
		Enemy.X += FMath::Sign(Distance) * 130.f * Dt;
		Enemy.bMoving = true;
	}
	else if (Enemy.Cooldown <= 0.f)
	{
		Enemy.Swing = .34f;
	}
}

void AMetroDemoController::TickProjectiles(float Dt)
{
	for (int32 I = 0; I < ProjectilePoolSize; ++I)
	{
		FMetroProjectile& Shot = ProjectilePool[I];
		if (Shot.Life <= 0.f) continue;
		const float OldX = Shot.X;
		Shot.X += Shot.Velocity * Dt;
		Shot.Life -= Dt;
		const bool bCrossesHero = FMath::Min(OldX, Shot.X) <= HeroX + 16.f && FMath::Max(OldX, Shot.X) >= HeroX - 16.f;
		const bool bAtHeight = Shot.Y >= HeroY - 85.f && Shot.Y <= HeroY - 12.f;
		if (bCrossesHero && bAtHeight && DashTime <= 0.f)
		{
			TakeHit(OldX, 40.f);
			ReleaseProjectile(&Shot);
		}
		else if (Shot.Life <= 0.f || Shot.X < WorldLeft - 20.f || Shot.X > 960.f)
		{
			ReleaseProjectile(&Shot);
		}
	}
}

void AMetroDemoController::TickFight(float Dt)
{
	AttackTime = FMath::Max(0.f, AttackTime - Dt);
	if (!bStrikeResolved)
	{
		const float Elapsed = SlashDuration - AttackTime;
		if (Elapsed >= StrikeStart && Elapsed <= StrikeEnd) ResolveStrike();
		else if (Elapsed > StrikeEnd) bStrikeResolved = true;
	}
	HurtTime = FMath::Max(0.f, HurtTime - Dt);
	DashTime = FMath::Max(0.f, DashTime - Dt);
	DashCooldown = FMath::Max(0.f, DashCooldown - Dt);
	const bool Left = IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left);
	const bool Right = IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right);
	const float Axis = (Right ? 1.f : 0.f) - (Left ? 1.f : 0.f) + GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	if (bDashQueued && DashCooldown <= 0.f)
	{
		DashTime = DashDuration;
		DashCooldown = .78f;
		DashDirection = FMath::Abs(Axis) > .2f ? FMath::Sign(Axis) : bFacingRight ? 1.f : -1.f;
		bFacingRight = DashDirection > 0.f;
		AttackTime = 0.f;
		bStrikeResolved = true;
		UE_LOG(LogTemp, Display, TEXT("[eyesore] hero dash"));
	}
	bDashQueued = false;
	bMoving = FMath::Abs(Axis) > .2f;
	if (bMoving && AttackTime <= 0.f && DashTime <= 0.f) bFacingRight = Axis > 0.f;
	const float OldX = HeroX;
	const float MoveSpeed = DashTime > 0.f ? DashDirection * 520.f
		: FMath::Clamp(Axis, -1.f, 1.f) * (AttackTime > 0.f ? 150.f : 205.f);
	HeroX = FMath::Clamp(HeroX + MoveSpeed * Dt, WorldLeft + 35.f, StairStart);
	WalkClock += FMath::Abs(HeroX - OldX) / 85.f;
	bMoving = !FMath::IsNearlyEqual(HeroX, OldX);
	if ((WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::W) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)) && HeroY >= FloorY)
		VerticalSpeed = -525.f;
	if (AttackTime <= 0.f && DashTime <= 0.f && bAttackQueued)
	{
		bAttackQueued = false;
		Attack();
	}
	VerticalSpeed += 1000.f * Dt;
	HeroY += VerticalSpeed * Dt;
	if (HeroY >= FloorY) { HeroY = FloorY; VerticalSpeed = 0.f; }

	bool bAnyAlive = false;
	for (FMetroEnemy& E : Enemies)
	{
		if (E.Health <= 0) continue;
		E.Clock += Dt;
		if (!E.bGuard) bAnyAlive = true;
		const float Distance = HeroX - E.X;
		E.Cooldown -= Dt;
		E.bMoving = false;
		if (E.Hurt > 0.f) continue;
		if (E.bGuard)
		{
			E.bRight = false;
			if (FMath::Abs(Distance) < 70.f && FMath::Abs(HeroY - E.Y) < 75.f && E.Cooldown <= 0.f)
			{
				E.Swing = .46f;
				E.Cooldown = 1.f;
				HeroX = FMath::Max(WorldLeft + 35.f, HeroX - 88.f);
				HurtTime = FMath::Max(HurtTime, .35f);
				PlayEffect(TEXT("Bump"));
				UE_LOG(LogTemp, Display, TEXT("[eyesore] exit guard shove"));
			}
			else E.Swing = FMath::Max(0.f, E.Swing - Dt);
			continue;
		}
		if (E.Type == 2)
		{
			TickShooter(E, Dt);
			continue;
		}
		if (E.Type == 3)
		{
			TickSkater(E, Dt);
			continue;
		}
		if (E.Swing > 0.f)
		{
			E.Swing -= Dt;
			if (E.Swing <= 0.f && FMath::Abs(Distance) < 52.f && FMath::Abs(HeroY - E.Y) < 42.f)
				TakeHit(E.X);
		}
		else
		{
			E.bRight = Distance > 0.f;
			if (FMath::Abs(Distance) > 40.f)
			{
				const float Direction = FMath::Sign(Distance);
				float Travel = FMath::Min((80.f + E.Type * 12.f + Wave * 5.f) * Dt,
					FMath::Abs(Distance) - 40.f);
				for (const FMetroEnemy& Other : Enemies)
				{
					if (&Other == &E || Other.Health <= 0) continue;
					const float Ahead = (Other.X - E.X) * Direction;
					if (Ahead > 0.f && FMath::Abs(Other.X - HeroX) < FMath::Abs(Distance))
						Travel = FMath::Min(Travel, FMath::Max(0.f, Ahead - 46.f));
				}
				E.X += Direction * Travel;
				E.bMoving = Travel > 0.02f;
			}
			else if (E.Cooldown <= 0.f)
			{
				E.Swing = .46f;
				E.Cooldown = 1.25f;
			}
		}
	}
	TickProjectiles(Dt);
	if (Health <= 0)
	{
		PlayEffect(TEXT("Dead1"));
		SetPhase(EMetroPhase::Dead);
	}
	else if (!bAnyAlive)
	{
		ResetProjectilePool();
		DashTime = 0.f;
		bDashQueued = false;
		if (Wave < 3)
		{
			bStrikeResolved = true;
			bAttackQueued = false;
			AttackTime = 0.f;
			bMoving = false;
			Health = FMath::Min(Health + 1, MaxHealth);
			if (AEyesoreGameState* GS = GetWorld()->GetGameState<AEyesoreGameState>())
				GS->SetHeroHealth(Health);
			StartWave();
		}
		else
		{
			bAttackQueued = false;
			AttackTime = 0.f;
			bMoving = false;
			for (FMetroEnemy& Guard : Enemies)
			{
				if (!Guard.bGuard) continue;
				Guard.Swing = 0.f;
				Guard.Hurt = .55f;
				Guard.bRight = true;
			}
			UE_LOG(LogTemp, Display, TEXT("[eyesore] exit guard flees"));
			SetPhase(EMetroPhase::GuardFlee);
		}
	}
}

void AMetroDemoHUD::BeginPlay()
{
	Super::BeginPlay();
	const TCHAR* Names[] = { TEXT("AdFrame"), TEXT("AdTallFrame"), TEXT("Ad1"), TEXT("Ad2"), TEXT("Ad3"), TEXT("Ad4"), TEXT("AdTall1"), TEXT("AdTall2"), TEXT("Logo"), TEXT("FontAtlas"), TEXT("ButtonSkin"), TEXT("Blood"), TEXT("Sparks"), TEXT("Smoke"), TEXT("Wall"), TEXT("Floor"), TEXT("TrainFront"), TEXT("TrainMiddle"), TEXT("TrainRear"), TEXT("Door"), TEXT("Track"), TEXT("Bench"), TEXT("Terminal"), TEXT("Sign"), TEXT("Graffiti"), TEXT("HeroIdle"), TEXT("HeroWalk"), TEXT("HeroAttack"), TEXT("HeroFall"), TEXT("HeroDash"), TEXT("HeroDeath"),
		TEXT("Enemy2Hurt"), TEXT("Enemy1Idle"), TEXT("Enemy2Idle"), TEXT("Enemy3Idle"), TEXT("Enemy1Walk"), TEXT("Enemy1Attack"), TEXT("Enemy1Death"), TEXT("Enemy2Walk"), TEXT("Enemy2Attack"), TEXT("Enemy2Death"), TEXT("Enemy3Walk"), TEXT("Enemy3Attack"), TEXT("Enemy3Death") };
	for (const TCHAR* Name : Names)
	{
		const FString Path = FString::Printf(TEXT("/Game/Metro/%s.%s"), Name, Name);
		if (UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, *Path)) Textures.Add(FName(Name), Texture);
		else UE_LOG(LogTemp, Error, TEXT("[eyesore] missing metro texture %s"), Name);
	}
	if (AEyesoreGameState* GS = GetWorld()->GetGameState<AEyesoreGameState>())
	{
		CachedHealth = GS->HeroHealth;
		CachedMaxHealth = GS->GetMaxHealth();
		GS->OnHealthChanged.AddDynamic(this, &AMetroDemoHUD::HandleHealthChanged);
		UE_LOG(LogTemp, Display, TEXT("[eyesore] hud subscribed to replicated health"));
	}
}

void AMetroDemoHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	if (AEyesoreGameState* GS = GetWorld()->GetGameState<AEyesoreGameState>())
		GS->OnHealthChanged.RemoveDynamic(this, &AMetroDemoHUD::HandleHealthChanged);
	Super::EndPlay(Reason);
}

void AMetroDemoHUD::HandleHealthChanged(int32 NewHealth, int32 NewMaxHealth)
{
	CachedHealth = NewHealth;
	CachedMaxHealth = NewMaxHealth;
	DamageFlash = .25f;
}

void AMetroDemoHUD::Rect(float X, float Y, float W, float H, const FLinearColor& Color)
{
	DrawRect(Color, Offset.X + X * Scale, Offset.Y + Y * Scale, W * Scale, H * Scale);
}

void AMetroDemoHUD::Image(FName Name, float X, float Y, float W, float H, int32 Frame, int32 Frames, bool bFlip)
{
	if (const TObjectPtr<UTexture2D>* Texture = Textures.Find(Name))
	{
		const float U = (Frame + (bFlip ? 1.f : 0.f)) / Frames;
		DrawTexture(Texture->Get(), Offset.X + X * Scale, Offset.Y + Y * Scale, W * Scale, H * Scale,
			U, 0.f, (bFlip ? -1.f : 1.f) / Frames, 1.f, FLinearColor::White, BLEND_Translucent);
	}
}

void AMetroDemoHUD::Label(const FString& Text, float X, float Y, float Size, const FLinearColor& Color, bool bCentered)
{
	if (const TObjectPtr<UTexture2D>* Atlas = Textures.Find(TEXT("FontAtlas")))
	{
		const auto Advance = [Size](TCHAR Letter)
		{
			if (Letter == 'I') return 7.f * Size;
			if (Letter == ' ') return 11.f * Size;
			if (Letter == '/') return 12.f * Size;
			if (Letter == 'T' || Letter == 'Y' || Letter == '1' || Letter == '7') return 15.f * Size;
			return 18.f * Size;
		};
		float Width = 0.f;
		for (TCHAR Letter : Text) Width += Advance(Letter);
		float Cursor = X - (bCentered ? Width * .5f : 0.f);
		for (TCHAR Letter : Text)
		{
			const int32 Glyph = FMath::Clamp(static_cast<int32>(Letter) - 32, 0, 95);
			DrawTexture(Atlas->Get(), Offset.X + (Cursor - 3.f * Size) * Scale, Offset.Y + Y * Scale,
				32.f * Size * Scale, 32.f * Size * Scale,
				(Glyph % 16) / 16.f, (Glyph / 16) / 6.f, 1.f / 16.f, 1.f / 6.f, Color, BLEND_Translucent);
			Cursor += Advance(Letter);
		}
	}

}

void AMetroDemoHUD::Button(const FString& Text, float X, float Y, float W, const FVector2D& Mouse)
{
	const bool Hover = Contains(Mouse, X, Y, W, 48.f);
	if (const TObjectPtr<UTexture2D>* Skin = Textures.Find(TEXT("ButtonSkin")))
	{
		DrawTexture(Skin->Get(), Offset.X + X * Scale, Offset.Y + Y * Scale,
			W * Scale, 48.f * Scale, 0.f, Hover ? 0.f : .125f, .75f, .125f,
			FLinearColor::White, BLEND_Translucent);
	}
	Label(Text, X + 20, Y + 9, .92f, Hover ? Dark : White);
}

void AMetroDemoHUD::Station(float TrainX, bool bTrainVisible, int32 DoorFrame, float Clock)
{
	Rect(-512, 0, 1472, 540, Dark);
	for (int32 X = -512; X < 960; X += 64)
		for (int32 Y = 0; Y < 350; Y += 64) Image(TEXT("Wall"), X, Y, 64, 64);
	Rect(-512, 0, 1472, 52, FLinearColor(.025f,.045f,.095f));
	Rect(-512, 48, 1472, 5, Gold);
	for (float X : {-400.f, -80.f, 80.f, 400.f, 720.f})
	{
		Rect(X, 55, 18, 194, FLinearColor(.11f,.17f,.26f));
		Rect(X - 40, 74, 98, 4, Cyan);
	}
	Image(TEXT("Sign"), 425, 76, 256, 60);
	Label(TEXT("METRO   /   LINE 04"), 553, 105, .60f, White, true);
	const FName Ads[] = { TEXT("Ad1"), TEXT("Ad2"), TEXT("Ad3"), TEXT("Ad4") };
	const int32 AdCycle = FMath::FloorToInt(Clock / 8.f) % 4;
	for (int32 I = 0; I < 3; ++I)
	{
		const float X = I == 0 ? -440.f : I == 1 ? -180.f : 166.f;
		Image(TEXT("AdFrame"), X, 139, 201, 105);
		Image(Ads[(AdCycle + I) % 4], X + 6.f, 145, 189, 93);
	}
	Image(TEXT("AdTallFrame"), 687, 132, 42, 69);
	Image(TEXT("AdTall1"), 693, 138, 30, 57);
	Image(TEXT("AdTallFrame"), -20, 145, 42, 69);
	Image(TEXT("AdTall2"), -14, 151, 30, 57);
	Image(TEXT("Graffiti"), 105, 149, 90, 50);
	Image(TEXT("Bench"), -390, 274, 123, 54);
	Image(TEXT("Terminal"), -180, 237, 96, 96);
	Image(TEXT("Bench"), 550, 274, 123, 54);
	Image(TEXT("Terminal"), 45, 237, 96, 96);
	for (int32 X = -576; X < 960; X += 96) Image(TEXT("Track"), X, 320, 96, 48);
	if (bTrainVisible)
	{
		for (int32 I = 0; I < 3; ++I)
			Image(I == 0 ? TEXT("TrainFront") : I == 2 ? TEXT("TrainRear") : TEXT("TrainMiddle"), TrainX + I * 296.f, 238, 300, 162);
		if (DoorFrame > 0)
			Image(TEXT("Door"), TrainX + 60.f, 272.f, 64.f, 84.f, DoorFrame, 6);
	}
	for (int32 X = -512; X < 960; X += 64)
	{
		Image(TEXT("Floor"), X, 365, 64, 64);
		Image(TEXT("Wall"), X, 429, 64, 64);
		Image(TEXT("Wall"), X, 493, 64, 64);
	}
	Rect(-512, 365, 1472, 3, Gold);
	// The platform conceals the running gear; the stairwell is a
	// foreground passage that climbs past the station ceiling.
	const float LandingY = StairY(StairEnd);
	Rect(876, 52, 84, LandingY - 52, FLinearColor(.025f, .04f, .09f));
	Rect(904, 57, 56, LandingY - 57, FLinearColor(.21f, .40f, .52f));
	Rect(930, 93, 30, LandingY - 93, FLinearColor(.045f, .07f, .13f));
	Rect(941, 100, 4, 17, Cyan);
	Rect(900, 52, 4, LandingY - 52, Gold);
	Label(TEXT("EXIT"), 829, 62, .8f, Gold);

	// Build the continuous cutaway from individual treads with a tiled
	// retaining wall, a landing at the street door and a steel handrail.
	for (int32 I = 0; I < 14; ++I)
	{
		const float X = StairStart + I * 16.f;
		const float Y = StairY(X + 8.f);
		Rect(X, Y, 16, FloorY - Y, FLinearColor(.075f, .13f, .21f));
		for (float TileY = Y + 12.f; TileY < FloorY; TileY += 32.f)
			Image(TEXT("Wall"), X, TileY, 16, FMath::Min(32.f, FloorY - TileY));
		Rect(X, Y - 2, 17, 7, FLinearColor(.52f, .69f, .76f));
		Rect(X, Y - 2, 17, 2, Gold);
		Rect(X, Y + 5, 17, 4, Dark);
	}
	for (float X = StairEnd; X < 960; X += 16.f)
	{
		Rect(X, LandingY, 16, FloorY - LandingY, FLinearColor(.075f,.13f,.21f));
		for (float TileY = LandingY + 12.f; TileY < FloorY; TileY += 32.f)
			Image(TEXT("Wall"), X, TileY, 16, FMath::Min(32.f, FloorY - TileY));
		Rect(X, LandingY - 2, 16, 7, FLinearColor(.52f,.69f,.76f));
		Rect(X, LandingY - 2, 16, 2, Gold);
	}
	for (int32 I = 0; I <= 7; ++I)
	{
		const float X = StairStart + I * 32.f;
		const float Y = StairY(X);
		Rect(X, Y - 41.f, 4, 41, FLinearColor(.35f,.48f,.59f));
	}
	DrawLine(Offset.X + StairStart * Scale, Offset.Y + (FloorY - 42.f) * Scale,
		Offset.X + StairEnd * Scale, Offset.Y + (LandingY - 42.f) * Scale,
		FLinearColor(.67f,.79f,.84f), 4.f * Scale);
	DrawLine(Offset.X + StairEnd * Scale, Offset.Y + (LandingY - 42.f) * Scale,
		Offset.X + 958.f * Scale, Offset.Y + (LandingY - 42.f) * Scale,
		FLinearColor(.67f,.79f,.84f), 4.f * Scale);

}

void AMetroDemoHUD::Character(FName Sheet, float X, float Y, float Clock, int32 Frames, bool bRight, bool bDead, float SpriteScale, float SequenceDuration)
{
	int32 Frame = SequenceDuration > 0.f
		? FMath::Clamp(FMath::FloorToInt(Clock / SequenceDuration * Frames), 0, Frames - 1)
		: bDead ? FMath::Min(Frames - 1, FMath::FloorToInt(FMath::Max(0.f, Clock) * 10.f))
		: FMath::FloorToInt(FMath::Max(0.f, Clock) * 10.f) % Frames;
	// The body is at pixel 15 of each 48-pixel frame. The rest holds the
	// attack extension; reflecting around the sheet center moves the body.
	if (Sheet == TEXT("HeroAttack"))
	{
		// Put the cutting frame on screen when the collision window starts.
		Frame = Clock < .025f ? 0 : Clock < StrikeStart ? 1
			: Clock < .14f ? 2 : Clock < .22f ? 3 : Clock < .28f ? 4 : 5;
	}
	const float Pivot = bRight ? 15.f : 33.f;
	Image(Sheet, X - Pivot / 48.f * 128.f * SpriteScale, Y - 128 * SpriteScale,
		128 * SpriteScale, 128 * SpriteScale, Frame, Frames, !bRight);
}

void AMetroDemoHUD::HeroDeath(float X, float Y, float Clock, bool bRight)
{
	Character(TEXT("HeroDeath"), X, Y, Clock, 6, bRight, true, 1.f, .72f);
}

void AMetroDemoHUD::DrawHUD()
{
	Super::DrawHUD();
	const AMetroDemoController* PC = Cast<AMetroDemoController>(GetOwningPlayerController());
	if (!PC || !Canvas) return;
	DamageFlash = FMath::Max(0.f, DamageFlash - GetWorld()->GetDeltaSeconds());
	// Позиция героя приходит из реплицированного GameState (на клиенте — через OnRep).
	float HeroX = PC->HeroX;
	float HeroY = PC->HeroY;
	if (const AEyesoreGameState* GS = GetWorld()->GetGameState<AEyesoreGameState>())
	{
		HeroX = GS->HeroPosition.X;
		HeroY = GS->HeroPosition.Y;
	}
	Scale = FMath::Min(Canvas->SizeX / 960.f, Canvas->SizeY / 540.f);
	Offset = FVector2D((Canvas->SizeX - 960.f * Scale) * .5f, (Canvas->SizeY - 540.f * Scale) * .5f);
	DrawRect(FLinearColor::Black, 0, 0, Canvas->SizeX, Canvas->SizeY);
	const EMetroPhase Phase = PC->Phase;
	const bool Menu = Phase == EMetroPhase::Menu || Phase == EMetroPhase::Settings;
	float TrainX = 64.f;
	if (Menu) TrainX = -860.f + FMath::Fmod(PC->TotalTime, 11.f) * 230.f;
	else if (Phase == EMetroPhase::Arrival) TrainX = FMath::Lerp(-870.f, 64.f, FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp((PC->Time - 1.2f) / 3.3f, 0.f, 1.f), 2.f));
	else if (Phase == EMetroPhase::Departure || Phase == EMetroPhase::Won) TrainX += PC->Time * 220.f;
	const int32 DoorFrame = Phase == EMetroPhase::ExitTrain
		? FMath::Clamp(FMath::FloorToInt(PC->Time * 6.f), 0, 5)
		: Phase == EMetroPhase::EnemiesEnter && PC->Wave == 1
			? FMath::Clamp(5 - FMath::FloorToInt(PC->Time * 6.f), 0, 5) : 0;
	const FVector2D ScreenOffset = Offset;
	Offset.X += PC->CameraShift * Scale;
	Station(TrainX, Menu || Phase != EMetroPhase::Won, DoorFrame, PC->TotalTime);
	if (Menu)
	{
		Offset = ScreenOffset;
		Rect(0, 0, 420, 540, FLinearColor(.012f,.02f,.045f,.88f));
		Image(TEXT("Logo"), 35, 57, 350, 141);
		Label(TEXT("EYESORE"), 210, 94, 1.7f, Cyan, true);
		Label(TEXT("METRO / DEMO"), 210, 167, .66f, Gold, true);
		if (Phase == EMetroPhase::Menu)
		{
			Button(TEXT("PLAY"), 70, 235, 250, PC->Mouse);
			Button(TEXT("SETTINGS"), 70, 295, 250, PC->Mouse);
			Button(TEXT("EXIT"), 70, 355, 250, PC->Mouse);
		}
		else
		{
			Button(PC->bFullscreen ? TEXT("DISPLAY  /  FULLSCREEN") : TEXT("DISPLAY  /  WINDOWED"), 70, 235, 350, PC->Mouse);
			Button(PC->bReducedMotion ? TEXT("FADE  /  REDUCED") : TEXT("FADE  /  NORMAL"), 70, 295, 350, PC->Mouse);
			Button(PC->bMusicEnabled ? TEXT("MUSIC / ON") : TEXT("MUSIC / OFF"), 70, 355, 350, PC->Mouse);
			Button(FString::Printf(TEXT("VOLUME %d / 100"), FMath::RoundToInt(PC->Volume * 100.f)), 70, 415, 350, PC->Mouse);
			Rect(90, 449, 310, 5, FLinearColor(.20f,.22f,.30f));
			Rect(90, 449, 310 * PC->Volume, 5, Cyan);
			Rect(86 + 310 * PC->Volume, 445, 8, 13, Gold);
			Button(TEXT("BACK"), 70, 475, 350, PC->Mouse);
		}
		return;
	}
	for (const FMetroEnemy& E : PC->Enemies)
	{
		if (!E.bEntered) continue;
		const FString State = E.Health <= 0 ? TEXT("Death") : E.bGuard && E.Hurt > 0.f ? TEXT("Hurt") : E.Charge > 0.f ? TEXT("Walk") : E.Swing > 0.f ? TEXT("Attack") : E.bMoving ? TEXT("Walk") : TEXT("Idle");
		const int32 Frames = State == TEXT("Attack") ? (E.Type == 2 ? 9 : E.Type == 3 ? 4 : 6) : State == TEXT("Idle") ? 4 : State == TEXT("Hurt") ? 2 : 6;
		Character(FName(*FString::Printf(TEXT("Enemy%d%s"), E.Type, *State)), E.X, E.Y,
			E.Charge > 0.f ? E.Clock * 1.7f : E.Swing > 0.f ? (0.46f - E.Swing) : E.Hurt > 0.f && E.bGuard ? .24f - E.Hurt : E.Clock,
			Frames, E.bRight, E.Health <= 0, 1.f, E.Swing > 0.f ? .46f : 0.f);
		if (E.Health <= 0 && E.Clock < .40f)
			Image(TEXT("Blood"), E.X - 55, E.Y - 100, 110, 110, FMath::Min(3, FMath::FloorToInt(E.Clock * 10.f)), 4, !E.bRight);
	}
	for (int32 I = 0; I < PC->ProjectilePoolSize; ++I)
	{
		const FMetroProjectile& Shot = PC->ProjectilePool[I];
		if (Shot.Life <= 0.f) continue;
		Rect(Shot.X - 8.f, Shot.Y - 2.f, 16.f, 4.f, Gold);
		Rect(Shot.X - (Shot.Velocity > 0.f ? 15.f : -7.f), Shot.Y - 1.f, 8.f, 2.f, White);
	}
	if (Phase != EMetroPhase::Arrival && Phase != EMetroPhase::Won && (Phase != EMetroPhase::ExitTrain || PC->Time >= .9f))
	{
		const bool Dead = Phase == EMetroPhase::Dead;
		const bool Attack = Phase == EMetroPhase::Fight && PC->AttackTime > 0.f;
		const bool Dash = Phase == EMetroPhase::Fight && PC->DashTime > 0.f;
		const FName Sheet = Dash ? TEXT("HeroDash") : Attack ? TEXT("HeroAttack")
			: Dead || (HeroY < FloorY - 12.f && Phase == EMetroPhase::Fight) ? TEXT("HeroFall")
			: PC->bMoving ? TEXT("HeroWalk") : TEXT("HeroIdle");
		const float SpriteScale = Phase == EMetroPhase::ExitTrain ? FMath::Lerp(.72f, 1.f, FMath::Clamp((PC->Time - .9f) / .4f, 0.f, 1.f)) : 1.f;
		if (Dead) HeroDeath(HeroX, HeroY, PC->Time, PC->bFacingRight);
		else Character(Sheet, HeroX, HeroY, Dash ? DashDuration - PC->DashTime : Attack ? SlashDuration - PC->AttackTime : PC->bMoving ? PC->WalkClock : PC->TotalTime,
			Sheet == TEXT("HeroFall") ? 4 : 6, PC->bFacingRight, false, SpriteScale, Dash ? DashDuration : Attack ? SlashDuration : 0.f);
		if (Attack && PC->bStrikeHit)
			Image(TEXT("Sparks"), HeroX + (PC->bFacingRight ? 14.f : -94.f), HeroY - 102, 80, 80,
				FMath::Min(3, FMath::FloorToInt((SlashDuration - PC->AttackTime) * 12.f)), 4, !PC->bFacingRight);
		if (PC->bMoving && !Attack && HeroY >= FloorY && Phase != EMetroPhase::ExitTrain)
			Image(TEXT("Smoke"), HeroX - 40, HeroY - 45, 80, 48, FMath::FloorToInt(PC->WalkClock * 10.f) % 4, 4);
	}
	Offset = ScreenOffset;
	if (Phase == EMetroPhase::Arrival)
		Rect(0, 0, 960, 540, FLinearColor(0, 0, 0, 1.f - FMath::Clamp(PC->Time / (PC->bReducedMotion ? .15f : 1.5f), 0.f, 1.f)));
	if (Phase == EMetroPhase::EnemiesEnter || Phase == EMetroPhase::Fight)
	{
		Rect(25, 22, 188, 41, Dark);
		for (int32 I = 0; I < CachedMaxHealth; ++I) Rect(36 + I * 37, 34, 30, 13, I < CachedHealth ? Cyan : FLinearColor(.20f,.22f,.30f));
		Label(FString::Printf(TEXT("POOL %d / %d"), PC->ActiveProjectiles, PC->ProjectilePoolSize), 820, 25, .6f, White);
		int32 Remaining = 0;
		for (const FMetroEnemy& E : PC->Enemies) if (!E.bGuard && E.Health > 0) ++Remaining;
		Label(PC->Wave == 3 && Remaining == 0 ? TEXT("EXIT CLEAR")
			: FString::Printf(TEXT("WAVE %d / 3    ENEMIES %d"), PC->Wave, Remaining), 244, 25, .75f, White);
		Label(TEXT("A / D MOVE    J STRIKE    SPACE JUMP    SHIFT DASH"), 480, 505, .60f, White, true);
	}
	if (Phase == EMetroPhase::Won || Phase == EMetroPhase::Dead)
	{
		const float Fade = Phase == EMetroPhase::Dead ? FMath::Clamp((PC->Time - .72f) / .65f, 0.f, 1.f) : 1.f;
		Rect(0, 0, 960, 540, FLinearColor(0,0,0,.82f * Fade));
		if (Fade > .8f)
			Label(Phase == EMetroPhase::Won ? TEXT("THANK YOU FOR PLAYING") : TEXT("THE SIMULATION RESTARTS"), 480, 213, 1.08f, White, true);
		if (Phase == EMetroPhase::Won) Button(TEXT("MAIN MENU"), 355, 335, 250, PC->Mouse);
	}
	if (DamageFlash > 0.f)
		Rect(0, 0, 960, 540, FLinearColor(.6f, 0.f, 0.f, DamageFlash * .6f));
}
