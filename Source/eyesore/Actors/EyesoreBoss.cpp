#include "EyesoreBoss.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "EyesoreHero.h"
#include "HealthComponent.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "UObject/ConstructorHelpers.h"

AEyesoreBoss::AEyesoreBoss()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(30.f, 48.f);
	GetCapsuleComponent()->SetGenerateOverlapEvents(true);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bConstrainToPlane = true;
	Move->SetPlaneConstraintNormal(FVector(0.f, 1.f, 0.f));
	Move->bRunPhysicsWithNoController = true;
	Move->GravityScale = 1.75f;

	Flipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("Flipbook"));
	Flipbook->SetupAttachment(RootComponent);
	Flipbook->SetRelativeLocation(FVector(0.f, 0.f, -78.f));   // feet at the capsule bottom
	Flipbook->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Flipbook->SetCastShadow(false);

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	Health->MaxHealth = 300.f;   // three katana cuts

	static ConstructorHelpers::FObjectFinder<UPaperFlipbook> WalkFinder(TEXT("/Game/Animations/Flipbooks/FB_Phantom_Walk.FB_Phantom_Walk"));
	if (WalkFinder.Succeeded())
	{
		WalkFlipbook = WalkFinder.Object;
	}
}

void AEyesoreBoss::BeginPlay()
{
	Super::BeginPlay();

	if (Flipbook && WalkFlipbook)
	{
		Flipbook->SetFlipbook(WalkFlipbook);
	}

	AttackTimer = AttackCooldown;
}

float AEyesoreBoss::GetHealthPercent() const
{
	return Health ? Health->GetHealthPercent() : 0.f;
}

void AEyesoreBoss::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APawn* Hero = GetWorld()->GetFirstPlayerController()
		? GetWorld()->GetFirstPlayerController()->GetPawn()
		: nullptr;
	const AEyesoreHero* Shell = Cast<AEyesoreHero>(Hero);
	if (!Shell || !Health || !Health->IsAlive())
	{
		return;
	}

	const float Phase = (Health->GetHealthPercent() > 0.66f) ? 1.0f
		: (Health->GetHealthPercent() > 0.33f) ? 0.7f : 0.45f;

	AttackTimer -= DeltaSeconds;
	if (AttackTimer > 0.f)
	{
		return;
	}

	const float Distance = FVector::Dist2D(GetActorLocation(), Shell->GetActorLocation());
	if (Distance <= AttackRange)
	{
		if (UHealthComponent* ShellHealth = Shell->FindComponentByClass<UHealthComponent>())
		{
			ShellHealth->ApplyDamage(AttackDamage);
			UE_LOG(LogTemp, Display, TEXT("[eyesore] boss: shove for %.0f"), AttackDamage);
		}
	}

	AttackTimer = AttackCooldown * Phase;
}
