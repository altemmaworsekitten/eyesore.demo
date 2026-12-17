#include "EyesoreCheckpoint.h"

#include "Components/BoxComponent.h"
#include "EyesoreGameMode.h"
#include "EyesoreHero.h"

AEyesoreCheckpoint::AEyesoreCheckpoint()
{
	Zone = CreateDefaultSubobject<UBoxComponent>(TEXT("Zone"));
	RootComponent = Zone;
	Zone->SetBoxExtent(FVector(Width, 24.f, Height));
	Zone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Zone->SetGenerateOverlapEvents(true);
	Zone->SetCollisionResponseToAllChannels(ECR_Overlap);
	Zone->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
}

void AEyesoreCheckpoint::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	// Reusable, but only the hero sets it.
	if (!Cast<AEyesoreHero>(OtherActor))
	{
		return;
	}
	bActivated = true;

	if (AEyesoreGameMode* GameMode = GetWorld()->GetAuthGameMode<AEyesoreGameMode>())
	{
		GameMode->SetCheckpoint(GetActorLocation());
	}
}
