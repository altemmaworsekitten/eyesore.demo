#include "EyesoreBlock.h"

#include "Components/BoxComponent.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "UObject/ConstructorHelpers.h"

AEyesoreBlock::AEyesoreBlock()
{
	PrimaryActorTick.bCanEverTick = false;

	Block = CreateDefaultSubobject<UBoxComponent>(TEXT("Block"));
	Block->InitBoxExtent(FVector(32.f, 32.f, 32.f));
	Block->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Block->SetCollisionObjectType(ECC_WorldStatic);
	Block->SetCollisionResponseToAllChannels(ECR_Block);
	RootComponent = Block;

	Sprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("Sprite"));
	Sprite->SetupAttachment(Block);
	// The tile is center-pivoted, like the box.
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprite->SetCastShadow(false);
	// Distance sorting degenerates with an ortho camera; explicit
	// priorities decide the paint order (backdrop sits at -100).
	Sprite->SetTranslucentSortPriority(100);

	static ConstructorHelpers::	FObjectFinder<UPaperSprite> TileFinder(TEXT("/Game/Art/Sprites/Environment/SPR_Tile.SPR_Tile"));
	if (TileFinder.Succeeded()) { SpriteAsset = TileFinder.Object; }
}

void AEyesoreBlock::ExtendRightEdge(double RightEdge)
{
	const FVector Center = GetActorLocation();
	const double HalfWidth = Block->GetScaledBoxExtent().X;
	const double Extension = RightEdge - (Center.X + HalfWidth);
	if (Extension <= 0.0 || HalfWidth <= 0.0)
	{
		return;
	}

	FVector Scale = GetActorScale3D();
	Scale.X *= (2.0 * HalfWidth + Extension) / (2.0 * HalfWidth);
	SetActorLocation(Center + FVector(Extension * 0.5, 0.0, 0.0));
	SetActorScale3D(Scale);
	UE_LOG(LogTemp, Display, TEXT("[eyesore] arena floor: extends to X %.0f cm"), RightEdge);
}

void AEyesoreBlock::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (Sprite && SpriteAsset)
	{
		Sprite->SetSprite(SpriteAsset);
		Sprite->SetRelativeLocation(FVector::ZeroVector);
	}
}
