#include "WallGuard.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HealthComponent.h"
#include "EyesoreHero.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "UObject/ConstructorHelpers.h"

AWallGuard::AWallGuard()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(30.f, 48.f);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bConstrainToPlane = true;
	Move->SetPlaneConstraintNormal(FVector(0.f, 1.f, 0.f));
	// Patrol feeds CharacterMovement directly.
	AutoPossessAI = EAutoPossessAI::Disabled;
	Move->bRunPhysicsWithNoController = true;
	Move->bSnapToPlaneAtStart = true;
	Move->bOrientRotationToMovement = false;
	bUseControllerRotationYaw = false;
	Move->GravityScale = 1.75f;

	// Pawns pass each other; solid level geometry still blocks movement.
	GetCapsuleComponent()->SetGenerateOverlapEvents(true);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	Flipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("Flipbook"));
	Flipbook->SetupAttachment(RootComponent);
	Flipbook->SetRelativeLocation(FVector::ZeroVector); // 96 cm frame on a 96 cm capsule
	Flipbook->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Flipbook->SetCastShadow(false);

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));

	static ConstructorHelpers::FObjectFinder<UPaperFlipbook> WalkFinder(TEXT("/Game/Animations/Flipbooks/FB_Phantom_Walk.FB_Phantom_Walk"));
	if (WalkFinder.Succeeded()) { WalkFlipbook = WalkFinder.Object; }
}

void AWallGuard::BeginPlay()
{
	Super::BeginPlay();

	StartLocation = GetActorLocation();
	CooldownLeft = 0.f;
	Health->OnDied.AddDynamic(this, &AWallGuard::HandleDied);

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = PatrolSpeed;
	}

	if (Flipbook && WalkFlipbook)
	{
		Flipbook->SetFlipbook(WalkFlipbook);
		Flipbook->SetLooping(true);
		Flipbook->Play();
		// Phantasm tint: a little too magenta to be alive.
		Flipbook->SetSpriteColor(FLinearColor(0.95f, 0.55f, 0.95f, 1.f));
	}
}

void AWallGuard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	CooldownLeft -= DeltaSeconds;
	if (CooldownLeft <= 0.f)
	{
		TArray<AActor*> Overlaps;
		GetOverlappingActors(Overlaps, AEyesoreHero::StaticClass());
		for (AActor* Actor : Overlaps)
		{
			if (CastChecked<AEyesoreHero>(Actor)->ReceiveEnemyHit(ContactDamage, GetActorLocation().X))
			{
				CooldownLeft = DamageCooldown;
				break;
			}
		}
	}

	if (PatrolDistance <= 0.f || PatrolSpeed <= 0.f)
	{
		return;
	}

	// Look for a floor ahead before walking off an authored ledge.
	const FVector Here = GetActorLocation();
	const double Direction = bGoingRight ? 1.0 : -1.0;
	const FVector Ahead = Here + FVector(Direction * 50.0, 0.0, 0.0);
	FHitResult Floor;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(EyesorePatrol), false, this);
	const bool bLedge = GetCharacterMovement()->IsMovingOnGround()
		&& !GetWorld()->LineTraceSingleByObjectType(Floor, Ahead, Ahead - FVector(0.0, 0.0, 96.0),
			FCollisionObjectQueryParams(ECC_WorldStatic), Params);
	const double Offset = Here.X - StartLocation.X;
	if (bLedge || (bGoingRight ? Offset >= PatrolDistance : Offset <= 0.0))
	{
		bGoingRight = !bGoingRight;
	}

	AddMovementInput(FVector::ForwardVector, bGoingRight ? 1.f : -1.f, true);
	Flipbook->SetRelativeRotation(FRotator(0.f, bGoingRight ? 0.f : 180.f, 0.f));
	Flipbook->SetPlayRate(PatrolSpeed / 180.f);
}

void AWallGuard::HandleDied(AActor* DeadActor)
{
	SetActorEnableCollision(false);
	GetCharacterMovement()->DisableMovement();
	SetActorTickEnabled(false);
	Flipbook->Stop();
	Flipbook->SetSpriteColor(FLinearColor(0.25f, 0.25f, 0.35f, 1.f));
	SetLifeSpan(0.35f);
}
