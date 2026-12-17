#include "MatokoGameMode.h"

#include "GhostFragment.h"
#include "MatokoBlock.h"
#include "MatokoHero.h"
#include "MatokoPlayerController.h"
#include "WallGuard.h"

// One screen is OrthoWidth = 768 cm. The dream has three:
//   [0..768)      SHELLING        - the floor you were assembled on
//   [768..1536)   CITY PHANTASM   - the guard, the first platform
//   [1536..2304)  ROOFTOP         - the last fragment before the glass
namespace
{
	constexpr float ScreenWidth = 768.f;
	constexpr float BlockSize = 64.f;
}

AMatokoGameMode::AMatokoGameMode()
{
	DefaultPawnClass = AMatokoHero::StaticClass();
	PlayerControllerClass = AMatokoPlayerController::StaticClass();
}

AMatokoBlock* AMatokoGameMode::SpawnBlock(float CenterX, float CenterZ, float WidthBlocks)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMatokoBlock* Block = GetWorld()->SpawnActor<AMatokoBlock>(AMatokoBlock::StaticClass(), Params);
	if (Block)
	{
		Block->SetActorLocation(FVector(CenterX, 0.f, CenterZ));
		Block->SetActorScale3D(FVector(WidthBlocks, 1.f, 1.f));
	}
	return Block;
}

void AMatokoGameMode::BeginPlay()
{
	Super::BeginPlay();

	int32 Blocks = 0;

	// Ground: one stretched slab per screen, top at Z = 0.
	for (int32 Screen = 0; Screen < 3; ++Screen)
	{
		const float CenterX = Screen * ScreenWidth + ScreenWidth / 2.f;
		if (SpawnBlock(CenterX, -BlockSize / 2.f, ScreenWidth / BlockSize))
		{
			++Blocks;
		}
	}

	// Two floating platforms: City Phantasm and Rooftop.
	if (SpawnBlock(1152.f, 160.f, 5.f)) { ++Blocks; }
	if (SpawnBlock(1920.f, 240.f, 3.f)) { ++Blocks; }

	// Three ghost fragments, one per screen. The second one sits
	// above the platform, the third waits for the final jump.
	const FVector FragmentSpots[3] = {
		FVector(500.f, 0.f, 80.f),
		FVector(1152.f, 0.f, 248.f),
		FVector(2100.f, 0.f, 80.f)
	};

	int32 Fragments = 0;
	for (const FVector& Spot : FragmentSpots)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (GetWorld()->SpawnActor<AGhostFragment>(AGhostFragment::StaticClass(), Spot, FRotator::ZeroRotator, Params))
		{
			++Fragments;
		}
	}

	// One patrolling phantasm in the City Phantasm.
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWallGuard* Guard = GetWorld()->SpawnActor<AWallGuard>(AWallGuard::StaticClass(), FVector(850.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
	if (Guard)
	{
		Guard->SetPatrolDistance(350.f);
	}

	UE_LOG(LogTemp, Display, TEXT("[matoko] dream assembled: %d slabs, %d fragments, guard %s"),
		Blocks, Fragments, Guard ? TEXT("on patrol") : TEXT("missing"));
}
