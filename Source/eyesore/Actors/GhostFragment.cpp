#include "GhostFragment.h"

#include "Components/SphereComponent.h"
#include "EyesoreHero.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "UObject/ConstructorHelpers.h"

AGhostFragment::AGhostFragment()
{
	PrimaryActorTick.bCanEverTick = true;

	PickupZone = CreateDefaultSubobject<USphereComponent>(TEXT("PickupZone"));
	PickupZone->InitSphereRadius(40.f);
	PickupZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupZone->SetGenerateOverlapEvents(true);
	RootComponent = PickupZone;

	Sprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("Sprite"));
	Sprite->SetupAttachment(PickupZone);
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprite->SetCastShadow(false);

	static ConstructorHelpers::	FObjectFinder<UPaperSprite> GhostFinder(TEXT("/Game/Art/Sprites/Pickups/SPR_Ghost.SPR_Ghost"));
	if (GhostFinder.Succeeded()) { SpriteAsset = GhostFinder.Object; }
}

void AGhostFragment::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (Sprite && SpriteAsset)
	{
		Sprite->SetSprite(SpriteAsset);
	}
}

void AGhostFragment::BeginPlay()
{
	Super::BeginPlay();

	SpawnLocation = GetActorLocation();
	BobPhase = FMath::FRandRange(0.f, PI * 2.f);
}

void AGhostFragment::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// The fragment does not rest. It hums in place.
	BobPhase += DeltaSeconds * BobSpeed;
	const float Bob = FMath::Sin(BobPhase) * BobAmplitude;
	SetActorLocation(FVector(SpawnLocation.X, SpawnLocation.Y, SpawnLocation.Z + Bob));
}

void AGhostFragment::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (AEyesoreHero* Hero = Cast<AEyesoreHero>(OtherActor))
	{
		Hero->AddGhosts(GhostValue);

		if (bDestroyOnPickup)
		{
			Destroy();
		}
	}
}
