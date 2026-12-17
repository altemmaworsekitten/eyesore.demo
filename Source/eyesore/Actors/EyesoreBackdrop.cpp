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
	// Distance sorting of translucent sprites degenerates with an ortho
	// camera; an explicit low priority pins the panorama behind everything.
	Sprite->SetTranslucentSortPriority(-100);

	static ConstructorHelpers::	FObjectFinder<UPaperSprite> BackdropFinder(TEXT("/Game/Art/Sprites/Environment/SPR_Background.SPR_Background"));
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
