#include "MatokoBackdrop.h"

#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "UObject/ConstructorHelpers.h"

AMatokoBackdrop::AMatokoBackdrop()
{
	PrimaryActorTick.bCanEverTick = false;

	Sprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("Sprite"));
	RootComponent = Sprite;
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprite->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UPaperSprite> BackdropFinder(TEXT("/Game/Sprites/SPR_Background.SPR_Background"));
	if (BackdropFinder.Succeeded()) { SpriteAsset = BackdropFinder.Object; }
}

void AMatokoBackdrop::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (Sprite && SpriteAsset)
	{
		Sprite->SetSprite(SpriteAsset);
	}
}
