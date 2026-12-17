#include "EyesoreGameMode.h"

#include "Components/CapsuleComponent.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"

#include "EyesoreHero.h"
#include "EyesorePlayerController.h"

AEyesoreGameMode::AEyesoreGameMode()
{
	DefaultPawnClass = AEyesoreHero::StaticClass();
	PlayerControllerClass = AEyesorePlayerController::StaticClass();
}

void AEyesoreGameMode::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogTemp, Display, TEXT("[eyesore] level is authored in the editor: nothing spawns here"));

	// UE's cinematic tonemap washes flat 2D palettes out; pixel art
	// must reach the screen exactly as authored.
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		Viewport->EngineShowFlags.SetTonemapper(false);
	}
}

APawn* AEyesoreGameMode::SpawnDefaultPawnAtTransform_Implementation(
	AController* NewPlayer, const FTransform& SpawnTransform)
{
	const UClass* PawnClass = GetDefaultPawnClassForController(NewPlayer);
	if (const AEyesoreHero* Hero = PawnClass ? Cast<AEyesoreHero>(PawnClass->GetDefaultObject()) : nullptr)
	{
		float Radius, HalfHeight;
		Hero->GetCapsuleComponent()->GetScaledCapsuleSize(Radius, HalfHeight);
		for (TActorIterator<AEyesoreSegmentTrigger> Trigger(GetWorld()); Trigger; ++Trigger)
		{
			Trigger->MovePastRunStart(SpawnTransform.GetLocation(), FVector(Radius, Radius, HalfHeight));
		}
	}

	return Super::SpawnDefaultPawnAtTransform_Implementation(NewPlayer, SpawnTransform);
}

void AEyesoreGameMode::EnterSegment(EEyesoreSegment NewSegment)
{
	CurrentSegment = NewSegment;
	UE_LOG(LogTemp, Display, TEXT("[eyesore] segment: %s"), *UEnum::GetValueAsString(NewSegment));

	if (AEyesorePlayerController* PC = GetWorld()->GetFirstPlayerController<AEyesorePlayerController>())
	{
		if (NewSegment == EEyesoreSegment::Run)
		{
			PC->ShowCutscene(FText::FromString(TEXT(
				"You wake on a floor that does not exist. The city hums. "
				"You are a deranged android with a katana. Run.")));
		}
		else if (NewSegment == EEyesoreSegment::Race)
		{
			PC->StartRace();
		}
		else if (NewSegment == EEyesoreSegment::Dance)
		{
			PC->EndRace();
			PC->StartDance();
		}
		else if (NewSegment == EEyesoreSegment::Boss)
		{
			PC->ShowCutscene(FText::FromString(TEXT(
				"The door at the end of the run is you. It has been waiting.")));
			PC->StartBoss();
		}
	}
}

void AEyesoreGameMode::SetCheckpoint(FVector Point)
{
	Checkpoint = Point;
	bHasCheckpoint = true;
	UE_LOG(LogTemp, Display, TEXT("[eyesore] checkpoint: %.0f %.0f %.0f"), Point.X, Point.Y, Point.Z);
}
