#include "EyesoreGameMode.h"

#include "Engine/GameViewportClient.h"

#include "GhostFragment.h"
#include "EyesoreBackdrop.h"
#include "EyesoreBlock.h"
#include "EyesoreHero.h"
#include "EyesorePlayerController.h"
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

AEyesoreGameMode::AEyesoreGameMode()
{
	DefaultPawnClass = AEyesoreHero::StaticClass();
	PlayerControllerClass = AEyesorePlayerController::StaticClass();
}

AEyesoreBlock* AEyesoreGameMode::SpawnBlock(float CenterX, float CenterZ, float WidthBlocks)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AEyesoreBlock* Block = GetWorld()->SpawnActor<AEyesoreBlock>(AEyesoreBlock::StaticClass(), Params);
	if (Block)
	{
		Block->SetActorLocation(FVector(CenterX, 0.f, CenterZ));
		Block->SetActorScale3D(FVector(WidthBlocks, 1.f, 1.f));
	}
	return Block;
}

void AEyesoreGameMode::BeginPlay()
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

	// Two floating platforms, both reachable with the 236 cm jump:
	// tops at 200 and 312, bottoms leave 136 cm of walking room below.
	if (SpawnBlock(1152.f, 168.f, 5.f)) { ++Blocks; }
	if (SpawnBlock(1920.f, 280.f, 3.f)) { ++Blocks; }

	// Three ghost fragments, one per screen. The second one sits
	// above the platform, the third waits for the final jump.
	const FVector FragmentSpots[3] = {
		FVector(500.f, 0.f, 80.f),
		FVector(1152.f, 0.f, 260.f),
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

	// The night panorama behind everything: level-wide, one screen tall,
	// parked behind the play plane (camera sits on -Y and looks along +Y,
	// translucent sprites sort by distance to it).
	AEyesoreBackdrop* Backdrop = GetWorld()->SpawnActor<AEyesoreBackdrop>(
		AEyesoreBackdrop::StaticClass(), FVector(3.f * ScreenWidth / 2.f, 150.f, 48.f),
		FRotator::ZeroRotator, Params);

	UE_LOG(LogTemp, Display, TEXT("[eyesore] dream assembled: %d slabs, %d fragments, guard %s, backdrop %s"),
		Blocks, Fragments, Guard ? TEXT("on patrol") : TEXT("missing"),
		Backdrop ? TEXT("up") : TEXT("missing"));

	// UE's cinematic tonemap washes flat 2D palettes out; pixel art
	// must reach the screen exactly as authored.
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		Viewport->EngineShowFlags.SetTonemapper(false);
	}
}
