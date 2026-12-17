#include "EyesoreHero.h"

#include "EyesoreBoss.h"
#include "EyesoreGameMode.h"
#include "EyesorePlayerController.h"
#include "WallGuard.h"
#include "TimerManager.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/SpringArmComponent.h"
#include "HealthComponent.h"
#include "InputActionValue.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "UObject/ConstructorHelpers.h"

AEyesoreHero::AEyesoreHero()
{
	PrimaryActorTick.bCanEverTick = true;

	// Sprite frames are 64x96 px at PPU 1: capsule matches the body.
	GetCapsuleComponent()->InitCapsuleSize(30.f, 48.f);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bConstrainToPlane = true;
	Move->bSnapToPlaneAtStart = true;
	Move->SetPlaneConstraintNormal(FVector(0.f, 1.f, 0.f));
	Move->MaxWalkSpeed = 420.f;
	// 900 with gravity 1.75 clears 236 cm: platform tops sit at 200/312.
	Move->JumpZVelocity = 900.f;
	Move->AirControl = 0.6f;
	Move->GravityScale = BaseGravityScale;

	bUseControllerRotationYaw = false;

	GetCapsuleComponent()->SetGenerateOverlapEvents(true);   // pickups rely on this

	Flipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("Flipbook"));
	Flipbook->SetupAttachment(RootComponent);
	// PaperSprite pivots at Center_Center by default: a 96 cm frame on a
	// 96 cm capsule needs no offset, both centers coincide.
	Flipbook->SetRelativeLocation(FVector::ZeroVector);
	Flipbook->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Flipbook->SetCastShadow(false);
	// Ortho cameras break distance sorting of translucent sprites;
	// the hero paints on top of blocks (+100) and the backdrop (-100).
	Flipbook->SetTranslucentSortPriority(200);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 1000.f;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bUsePawnControlRotation = false;
	// Yaw -90: camera looks along -Y, screen "right" is +X.
	CameraBoom->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));

	SideViewCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("SideViewCamera"));
	SideViewCamera->SetupAttachment(CameraBoom);
	SideViewCamera->ProjectionMode = ECameraProjectionMode::Orthographic;
	// MaintainYFOV treats OrthoWidth as the view height and derives the
	// width from the actual view rect, even when PIE resizes the viewport.
	SideViewCamera->OrthoWidth = 432.f;
	SideViewCamera->bOverrideAspectRatioAxisConstraint = true;
	SideViewCamera->AspectRatioAxisConstraint = AspectRatio_MaintainYFOV;
	SideViewCamera->bUsePawnControlRotation = false;

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));

	// Default assets are wired in C++ so the hero works without a Blueprint.
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> ContextFinder(TEXT("/Game/Input/IMC_Default.IMC_Default"));
	if (ContextFinder.Succeeded()) { DefaultContext = ContextFinder.Object; }

	static ConstructorHelpers::FObjectFinder<UInputAction> MoveFinder(TEXT("/Game/Input/IA_Move.IA_Move"));
	if (MoveFinder.Succeeded()) { MoveAction = MoveFinder.Object; }

	static ConstructorHelpers::FObjectFinder<UInputAction> JumpFinder(TEXT("/Game/Input/IA_Jump.IA_Jump"));
	if (JumpFinder.Succeeded()) { JumpAction = JumpFinder.Object; }

	static ConstructorHelpers::FObjectFinder<UInputAction> FastFallFinder(TEXT("/Game/Input/IA_FastFall.IA_FastFall"));
	if (FastFallFinder.Succeeded()) { FastFallAction = FastFallFinder.Object; }

	static ConstructorHelpers::FObjectFinder<UInputAction> SlashFinder(TEXT("/Game/Input/IA_Slash.IA_Slash"));
	if (SlashFinder.Succeeded()) { SlashAction = SlashFinder.Object; }

	static ConstructorHelpers::	FObjectFinder<UPaperFlipbook> IdleFinder(TEXT("/Game/Animations/Flipbooks/FB_Eyesore_Idle.FB_Eyesore_Idle"));
	if (IdleFinder.Succeeded()) { IdleFlipbook = IdleFinder.Object; }

	static ConstructorHelpers::	FObjectFinder<UPaperFlipbook> RunFinder(TEXT("/Game/Animations/Flipbooks/FB_Eyesore_Run.FB_Eyesore_Run"));
	if (RunFinder.Succeeded()) { RunFlipbook = RunFinder.Object; }

	static ConstructorHelpers::	FObjectFinder<UPaperFlipbook> JumpFinder2(TEXT("/Game/Animations/Flipbooks/FB_Eyesore_Jump.FB_Eyesore_Jump"));
	if (JumpFinder2.Succeeded()) { JumpFlipbook = JumpFinder2.Object; }

	static ConstructorHelpers::	FObjectFinder<UPaperFlipbook> FallFinder(TEXT("/Game/Animations/Flipbooks/FB_Eyesore_Fall.FB_Eyesore_Fall"));
	if (FallFinder.Succeeded()) { FallFlipbook = FallFinder.Object; }

	static ConstructorHelpers::	FObjectFinder<UPaperFlipbook> DeathFinder(TEXT("/Game/Animations/Flipbooks/FB_Eyesore_Death.FB_Eyesore_Death"));
	if (DeathFinder.Succeeded()) { DeathFlipbook = DeathFinder.Object; }

	static ConstructorHelpers::FObjectFinder<UPaperFlipbook> SlashFinder2(TEXT("/Game/Animations/Flipbooks/FB_Eyesore_Slash.FB_Eyesore_Slash"));
	if (SlashFinder2.Succeeded()) { SlashFlipbook = SlashFinder2.Object; }
}

void AEyesoreHero::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (Flipbook && IdleFlipbook)
	{
		Flipbook->SetFlipbook(IdleFlipbook);
		CurrentFlipbook = IdleFlipbook;
	}
}

void AEyesoreHero::BeginPlay()
{
	Super::BeginPlay();

	if (Health)
	{
		Health->OnHealthChanged.AddDynamic(this, &AEyesoreHero::HandleHealthChanged);
		Health->OnDied.AddDynamic(this, &AEyesoreHero::HandleDied);
	}

	SpawnPoint = GetActorLocation();
	ApplyDefaultMappingContext();
	PlayFlipbook(IdleFlipbook, true);
	SetMood(Mood);

	UE_LOG(LogTemp, Display, TEXT("[eyesore] camera: ortho height %.0f cm"), SideViewCamera->OrthoWidth);
}

void AEyesoreHero::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// The controller can arrive after BeginPlay: cover both moments.
	ApplyDefaultMappingContext();
}

void AEyesoreHero::ApplyDefaultMappingContext()
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultContext)
			{
				Subsystem->AddMappingContext(DefaultContext, 0);
			}
		}
	}
}

void AEyesoreHero::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AEyesoreHero::Move);
		Input->BindAction(JumpAction, ETriggerEvent::Started, this, &AEyesoreHero::StartJump);
		Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &AEyesoreHero::StopJump);
		Input->BindAction(FastFallAction, ETriggerEvent::Triggered, this, &AEyesoreHero::StartFastFall);
		Input->BindAction(FastFallAction, ETriggerEvent::Completed, this, &AEyesoreHero::StopFastFall);
		Input->BindAction(SlashAction, ETriggerEvent::Started, this, &AEyesoreHero::Slash);
	}
}

void AEyesoreHero::Move(const FInputActionValue& Value)
{
	if (bIsDead || !bControlEnabled)
	{
		return;
	}

	const FVector2D Axis = Value.Get<FVector2D>();
	if (FMath::IsNearlyZero(Axis.X))
	{
		return;
	}

	AddMovementInput(FVector::ForwardVector, Axis.X);
	UpdateFacing(Axis.X);
}

void AEyesoreHero::StartJump()
{
	if (bIsDead || !bControlEnabled)
	{
		return;
	}

	// Character::Jump rechecks CanJump on the next tick, so coyote
	// jumps have to supply their impulse while the shell is falling.
	if (CanJump())
	{
		Jump();
	}
	else if (CoyoteLeft > 0.f)
	{
		LaunchCharacter(FVector(0.f, 0.f, GetCharacterMovement()->JumpZVelocity), false, true);
	}
	CoyoteLeft = 0.f;
}

void AEyesoreHero::StopJump()
{
	StopJumping();
}

void AEyesoreHero::StartFastFall()
{
	if (bControlEnabled)
	{
		bWantsFastFall = true;
	}
}

void AEyesoreHero::StopFastFall()
{
	bWantsFastFall = false;
}

void AEyesoreHero::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bIsDead)
	{
		return;
	}
	if (GetActorLocation().Z < SpawnPoint.Z - 720.0)
	{
		Health->ApplyDamage(Health->GetCurrentHealth());
		return;
	}
	HitCooldown = FMath::Max(0.f, HitCooldown - DeltaSeconds);
	if (bIsSlashing)
	{
		SlashTime += DeltaSeconds;
		if (SlashTime <= 0.12f)
		{
			ResolveSlash();
		}
		if (SlashTime >= SlashDuration)
		{
			bIsSlashing = false;
			UE_LOG(LogTemp, Display, TEXT("[eyesore] cut: %d"), SlashHits.Num());
			SlashHits.Reset();
		}
	}

	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (Move->IsFalling())
	{
		CoyoteLeft = FMath::Max(0.f, CoyoteLeft - DeltaSeconds);
	}
	else
	{
		CoyoteLeft = CoyoteTime;
	}

	// S held while airborne: the shell drops faster.
	const float TargetGravity = (Move->IsFalling() && bWantsFastFall)
		? FastFallGravityScale
		: BaseGravityScale;
	if (!FMath::IsNearlyEqual(Move->GravityScale, TargetGravity))
	{
		Move->GravityScale = TargetGravity;
		UE_LOG(LogTemp, Display, TEXT("[eyesore] gravity: %.2f"), TargetGravity);
	}

	UpdateAnimationState();
}

void AEyesoreHero::UpdateAnimationState()
{
	if (bIsDead || bIsSlashing)
	{
		return;
	}

	const UCharacterMovementComponent* Move = GetCharacterMovement();
	const bool bFalling = Move->IsFalling();
	const float Speed = GetVelocity().Size2D();

	UPaperFlipbook* Desired = IdleFlipbook;

	if (bFalling)
	{
		Desired = GetVelocity().Z > 0.f ? JumpFlipbook : FallFlipbook;
	}
	else if (Speed > 10.f)
	{
		Desired = RunFlipbook;
	}

	// Only switch on a real state change, or the animation restarts forever.
	if (Desired && Desired != CurrentFlipbook)
	{
		PlayFlipbook(Desired, !bFalling);
	}

	// Run speed drives animation speed: no ice-skating.
	if (!bFalling && Flipbook)
	{
		Flipbook->SetPlayRate(Speed > 10.f ? FMath::Clamp(Speed / 420.f, 0.6f, 1.6f) : 1.f);
	}
}

void AEyesoreHero::PlayFlipbook(UPaperFlipbook* NewFlipbook, bool bLoop)
{
	if (!NewFlipbook || !Flipbook)
	{
		return;
	}

	CurrentFlipbook = NewFlipbook;
	Flipbook->Stop();
	Flipbook->SetFlipbook(NewFlipbook);
	Flipbook->SetLooping(bLoop);
	Flipbook->SetPlayRate(1.f);
	Flipbook->PlayFromStart();

	// One line per state change: the state machine's paper trail.
	UE_LOG(LogTemp, Display, TEXT("[eyesore] state: %s"), *NewFlipbook->GetName());
}

void AEyesoreHero::UpdateFacing(float Horizontal)
{
	if (bIsSlashing || FMath::IsNearlyZero(Horizontal))
	{
		return;
	}

	// 180 degrees of yaw mirrors the sprite; normals stay intact.
	Facing = Horizontal > 0.f ? 1.0 : -1.0;
	Flipbook->SetRelativeRotation(FRotator(0.f, Facing > 0.0 ? 0.f : 180.f, 0.f));
}

void AEyesoreHero::Slash()
{
	if (bIsDead || bIsSlashing || !bControlEnabled)
	{
		return;
	}

	bIsSlashing = true;
	SlashTime = 0.f;
	SlashHits.Reset();
	PlayFlipbook(SlashFlipbook, false);
	if (SlashFlipbook)
	{
		Flipbook->SetPlayRate(SlashFlipbook->GetTotalDuration() / SlashDuration);
	}
	ResolveSlash();
}

void AEyesoreHero::ResolveSlash()
{
	const FVector Origin = GetActorLocation();
	const FVector Center = Origin + FVector(Facing * 62.0, 0.0, 0.0);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(EyesoreSlash), false, this);
	TArray<FOverlapResult> Hits;
	GetWorld()->OverlapMultiByObjectType(Hits, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeBox(FVector(62.0, 26.0, 43.0)), Params);

	for (const FOverlapResult& Hit : Hits)
	{
		AActor* Target = Hit.GetActor();
		if (!IsValid(Target) || SlashHits.Contains(Target)
			|| (Target->GetActorLocation().X - Origin.X) * Facing < 0.0)
		{
			continue;
		}

		const AEyesoreBoss* Boss = Cast<AEyesoreBoss>(Target);
		if (Boss ? !Boss->IsEncounterActive() : !Target->IsA<AWallGuard>())
		{
			continue;
		}
		UHealthComponent* TargetHealth = Target->FindComponentByClass<UHealthComponent>();
		if (!TargetHealth || !TargetHealth->IsAlive())
		{
			continue;
		}

		FHitResult Wall;
		if (GetWorld()->LineTraceSingleByObjectType(Wall, Origin, Target->GetActorLocation(),
			FCollisionObjectQueryParams(ECC_WorldStatic), Params))
		{
			continue;
		}

		// A sweep can return more than one component of the same target.
		SlashHits.Add(Target);
		TargetHealth->ApplyDamage(100.f);
		UE_LOG(LogTemp, Display, TEXT("[eyesore] slash hit %s: %.0f HP"),
			*Target->GetClass()->GetName(), TargetHealth->GetCurrentHealth());
	}
}

void AEyesoreHero::SetControlEnabled(bool bEnabled)
{
	bControlEnabled = bEnabled;
	if (!bEnabled)
	{
		StopJumping();
		bWantsFastFall = false;
		bIsSlashing = false;
		SlashHits.Reset();
		ConsumeMovementInputVector();
		GetCharacterMovement()->StopMovementImmediately();
		UpdateAnimationState();
	}
}

float AEyesoreHero::GetHealthPercent() const
{
	return Health->GetHealthPercent();
}

bool AEyesoreHero::ReceiveEnemyHit(float Damage, double SourceX)
{
	if (!CanTakeEnemyHit() || Damage <= 0.f || HitCooldown > 0.f)
	{
		return false;
	}

	HitCooldown = 0.65f;
	Health->ApplyDamage(Damage);
	if (!bIsDead)
	{
		const double Away = GetActorLocation().X < SourceX ? -1.0 : 1.0;
		LaunchCharacter(FVector(Away * 320.0, 0.0, 180.0), true, true);
	}
	UE_LOG(LogTemp, Display, TEXT("[eyesore] hero health: %.0f / %.0f"),
		Health->GetCurrentHealth(), Health->GetMaxHealth());
	return true;
}


void AEyesoreHero::SetMood(EEyesoreMood NewMood)
{
	Mood = NewMood;

	if (!Flipbook)
	{
		return;
	}

	// ENA mood tint: warm mania, cold blue emptiness.
	const FLinearColor Tint = (Mood == EEyesoreMood::Euphoric)
		? FLinearColor(1.00f, 0.95f, 0.85f, 1.f)
		: FLinearColor(0.50f, 0.60f, 1.00f, 1.f);
	Flipbook->SetSpriteColor(Tint);

	UE_LOG(LogTemp, Display, TEXT("[eyesore] mood: %s"), *UEnum::GetValueAsString(Mood));
}

void AEyesoreHero::AddGhosts(int32 Amount)
{
	Ghosts += Amount;
	SetMood(EEyesoreMood::Euphoric);

	UE_LOG(LogTemp, Display, TEXT("[eyesore] ghosts collected: %d"), Ghosts);
}

void AEyesoreHero::HandleHealthChanged(float NewHealth, float MaxHealth)
{
	SetMood(NewHealth < MaxHealth ? EEyesoreMood::Despair : EEyesoreMood::Euphoric);
}

void AEyesoreHero::HandleDied(AActor* DeadActor)
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	SetControlEnabled(false);
	SetActorEnableCollision(false);
	GetCharacterMovement()->DisableMovement();
	PlayFlipbook(DeathFlipbook, false);

	UE_LOG(LogTemp, Display, TEXT("[eyesore] the shell stops. ghosts kept: %d"), Ghosts);
	FTimerHandle RespawnTimer;
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &AEyesoreHero::Respawn, 0.85f, false);
}

void AEyesoreHero::Respawn()
{
	FVector Point = SpawnPoint;
	if (AEyesoreGameMode* GameMode = GetWorld()->GetAuthGameMode<AEyesoreGameMode>())
	{
		Point = GameMode->GetRespawnPoint(SpawnPoint);
	}
	if (AEyesorePlayerController* PC = Cast<AEyesorePlayerController>(GetController()))
	{
		PC->ResetAfterDeath();
	}

	SetActorLocation(Point, false, nullptr, ETeleportType::TeleportPhysics);
	Health->ResetHealth();
	bIsDead = false;
	SetControlEnabled(true);
	HitCooldown = 1.f;
	CoyoteLeft = 0.f;
	UpdateFacing(1.f);
	SetActorEnableCollision(true);
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	PlayFlipbook(IdleFlipbook, true);
	UE_LOG(LogTemp, Display, TEXT("[eyesore] respawn: X %.0f Z %.0f"), Point.X, Point.Z);
}
