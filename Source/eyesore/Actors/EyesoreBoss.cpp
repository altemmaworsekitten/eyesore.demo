#include "EyesoreBoss.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "EyesoreBlock.h"
#include "EyesoreHero.h"
#include "HealthComponent.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "UObject/ConstructorHelpers.h"

AEyesoreBoss::AEyesoreBoss()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(45.f, 96.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	GetCapsuleComponent()->SetGenerateOverlapEvents(true);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bConstrainToPlane = true;
	Move->bSnapToPlaneAtStart = true;
	bUseControllerRotationYaw = false;
	Move->SetPlaneConstraintNormal(FVector(0.f, 1.f, 0.f));
	Move->bRunPhysicsWithNoController = true;
	Move->GravityScale = 1.75f;

	Flipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("Flipbook"));
	Flipbook->SetupAttachment(RootComponent);
	Flipbook->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Flipbook->SetCastShadow(false);

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	Health->SetMaxHealth(300.f);   // three katana cuts

	static ConstructorHelpers::FObjectFinder<UPaperFlipbook> WalkFinder(TEXT("/Game/Animations/Flipbooks/FB_Boss_Idle.FB_Boss_Idle"));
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

	// The authored boss starts just past the last slab. Extend that
	// slab under the arena, including room to dodge past the boss.
	const FVector Probe = GetActorLocation() - FVector(220.0, 0.0, 0.0);
	FHitResult Floor;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(EyesoreArenaFloor), false, this);
	if (GetWorld()->LineTraceSingleByObjectType(Floor, Probe, Probe - FVector(0.0, 0.0, 400.0),
		FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		if (AEyesoreBlock* Slab = Cast<AEyesoreBlock>(Floor.GetActor()))
		{
			Slab->ExtendRightEdge(GetActorLocation().X + 260.0);
		}
	}
}

float AEyesoreBoss::GetHealthPercent() const
{
	return Health->GetHealthPercent();
}

bool AEyesoreBoss::IsEncounterActive() const
{
	return bEncounterActive && Health->IsAlive();
}

void AEyesoreBoss::SetEncounterActive()
{
	bEncounterActive = true;
	AttackTimer = 0.35f;
}

void AEyesoreBoss::ResetEncounter()
{
	if (IsEncounterActive())
	{
		Health->ResetHealth();
		AttackTimer = 0.35f;
		SetWindup(false);
	}
}

void AEyesoreBoss::SetWindup(bool bEnabled)
{
	bWindingUp = bEnabled;
	Flipbook->SetSpriteColor(bEnabled ? FLinearColor(1.f, 0.35f, 0.35f) : FLinearColor::White);
}

bool AEyesoreBoss::IsInAttackRange(const AEyesoreHero& Hero) const
{
	const FVector Here = GetActorLocation();
	const FVector Target = Hero.GetActorLocation();
	if (!Hero.CanTakeEnemyHit() || FMath::Abs(Here.X - Target.X) > AttackRange
		|| FMath::Abs(Here.Z - Target.Z) > 102.0)
	{
		return false;
	}

	FHitResult Wall;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(EyesoreBossStrike), false, this);
	return !GetWorld()->LineTraceSingleByObjectType(Wall, Here, Target,
		FCollisionObjectQueryParams(ECC_WorldStatic), Params);
}

void AEyesoreBoss::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	AEyesoreHero* Hero = Controller ? Cast<AEyesoreHero>(Controller->GetPawn()) : nullptr;
	if (!IsEncounterActive() || !Hero)
	{
		return;
	}

	if (!Hero->CanTakeEnemyHit())
	{
		if (bWindingUp)
		{
			SetWindup(false);
			AttackTimer = 0.35f;
		}
		return;
	}

	AttackTimer -= DeltaSeconds;
	if (AttackTimer > 0.f)
	{
		return;
	}

	const float HealthPercent = GetHealthPercent();
	const float Phase = HealthPercent > 2.f / 3.f ? 1.f : HealthPercent > 1.f / 3.f ? 0.7f : 0.45f;
	if (bWindingUp)
	{
		if (IsInAttackRange(*Hero) && Hero->ReceiveEnemyHit(AttackDamage, GetActorLocation().X))
		{
			UE_LOG(LogTemp, Display, TEXT("[eyesore] boss: shove for %.0f"), AttackDamage);
		}
		SetWindup(false);
		AttackTimer = AttackCooldown * Phase;
	}
	else if (IsInAttackRange(*Hero))
	{
		const bool bFacesRight = Hero->GetActorLocation().X > GetActorLocation().X;
		Flipbook->SetRelativeRotation(FRotator(0.f, bFacesRight ? 0.f : 180.f, 0.f));
		SetWindup(true);
		AttackTimer = 0.55f;
		UE_LOG(LogTemp, Display, TEXT("[eyesore] boss: windup"));
	}
}
