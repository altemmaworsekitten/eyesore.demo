#include "EyesoreHero.h"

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
	// Root is the capsule center; sprites pivot at Bottom Center, so the
	// frame's bottom edge lands on the capsule bottom (48 + 30 = 78).
	Flipbook->SetRelativeLocation(FVector(0.f, 0.f, -78.f));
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
	// UE interprets OrthoWidth as the view HEIGHT: 432 * 16:9 gives the
	// intended 768 cm-wide side-scroller view, hero 96 cm readable.
	SideViewCamera->OrthoWidth = 432.f;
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

	ApplyDefaultMappingContext();
	PlayFlipbook(IdleFlipbook, true);
	SetMood(Mood);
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
			Subsystem->AddMappingContext(DefaultContext, 0);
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

	// Coyote time: the ledge you just left still counts as ground.
	if (CanJump() || CoyoteLeft > 0.f)
	{
		Jump();
		CoyoteLeft = 0.f;
	}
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
	Flipbook->PlayFromStart();

	// One line per state change: the state machine's paper trail.
	UE_LOG(LogTemp, Display, TEXT("[eyesore] state: %s"), *NewFlipbook->GetName());
}

void AEyesoreHero::UpdateFacing(float Horizontal)
{
	if (FMath::IsNearlyZero(Horizontal) || !Flipbook)
	{
		return;
	}

	// 180 degrees of yaw mirrors the sprite; normals stay intact.
	Flipbook->SetRelativeRotation(FRotator(0.f, Horizontal > 0.f ? 0.f : 180.f, 0.f));
}

void AEyesoreHero::Slash()
{
	if (bIsDead || bIsSlashing || !bControlEnabled)
	{
		return;
	}

	bIsSlashing = true;
	PlayFlipbook(SlashFlipbook, false);

	// One cut: everything the blade sweeps through dies. The swing is a
	// sphere in front of the hero, mirrored with the sprite.
	const float Dir = FMath::IsNearlyZero(Flipbook->GetRelativeRotation().Yaw) ? 1.f : -1.f;
	const FVector Center = GetActorLocation() + FVector(Dir * 90.f, 0.f, 0.f);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	TArray<FOverlapResult> Hits;
	GetWorld()->OverlapMultiByChannel(Hits, Center, FQuat::Identity, ECC_Pawn,
		FCollisionShape::MakeSphere(130.f), Params);

	int32 Cut = 0;
	for (const FOverlapResult& Hit : Hits)
	{
		if (UHealthComponent* Target = Hit.GetActor()
			? Hit.GetActor()->FindComponentByClass<UHealthComponent>()
			: nullptr)
		{
			// One cut: 100 damage. Phantoms die to it; the boss takes three.
			Target->ApplyDamage(100.f);
			++Cut;
		}
	}
	UE_LOG(LogTemp, Display, TEXT("[eyesore] cut: %d"), Cut);

	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, [this]()
	{
		bIsSlashing = false;
		UpdateAnimationState();
	}, SlashDuration, false);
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
	// HUD arrives on Day 4; for now the mood tint is the readout.
	SetMood(NewHealth < MaxHealth ? EEyesoreMood::Despair : Mood);
}

void AEyesoreHero::HandleDied(AActor* DeadActor)
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	SetMood(EEyesoreMood::Despair);
	DisableInput(Cast<APlayerController>(GetController()));
	GetCharacterMovement()->DisableMovement();
	PlayFlipbook(DeathFlipbook, false);

	UE_LOG(LogTemp, Display, TEXT("[eyesore] the shell stops. ghosts kept: %d"), Ghosts);
}
