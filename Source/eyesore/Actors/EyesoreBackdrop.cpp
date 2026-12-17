#include "EyesoreBackdrop.h"

#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "UObject/ConstructorHelpers.h"

AEyesoreBackdrop::AEyesoreBackdrop()
{
	PrimaryActorTick.bCanEverTick = false;

	Sprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("Sprite"));
	RootComponent = Sprite;
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprite->SetCastShadow(false);
	Sprite->SetTranslucentSortPriority(-100);

	static ConstructorHelpers::FObjectFinder<UPaperSprite> BackdropFinder(TEXT("/Game/Art/Sprites/Environment/SPR_Backdrop.SPR_Backdrop"));
	if (BackdropFinder.Succeeded()) { SpriteAsset = BackdropFinder.Object; }
}

void AEyesoreBackdrop::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (Sprite && SpriteAsset)
	{
		Sprite->SetSprite(SpriteAsset);
	}
}

void AEyesoreBackdrop::BeginPlay()
{
	Super::BeginPlay();

	// The camera looks from +Y. Masked Paper2D sprites use depth, so the
	// panorama has to sit beyond the play plane even with a sort priority.
	FVector Location = GetActorLocation();
	Location.Y = -FMath::Max(FMath::Abs(Location.Y), 1.0);
	SetActorLocation(Location);
	UE_LOG(LogTemp, Display, TEXT("[eyesore] backdrop: Y %.0f cm, sort priority %d"),
		GetActorLocation().Y, Sprite->TranslucencySortPriority);
}
