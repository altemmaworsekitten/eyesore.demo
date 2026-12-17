#include "EyesoreSegmentTrigger.h"

#include "Components/BoxComponent.h"
#include "EyesoreGameMode.h"
#include "EyesoreHero.h"

AEyesoreSegmentTrigger::AEyesoreSegmentTrigger()
{
	Zone = CreateDefaultSubobject<UBoxComponent>(TEXT("Zone"));
	RootComponent = Zone;
	Zone->SetBoxExtent(FVector(Width, 24.f, Height));
	Zone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Zone->SetGenerateOverlapEvents(true);
	Zone->SetCollisionResponseToAllChannels(ECR_Overlap);
	Zone->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
}

void AEyesoreSegmentTrigger::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	// One shot per trigger, and only the hero counts: the phantom on
	// patrol is a pawn too and would otherwise trip every zone it walks.
	if (bFired || !Cast<AEyesoreHero>(OtherActor))
	{
		return;
	}
	bFired = true;

	if (AEyesoreGameMode* GameMode = GetWorld()->GetAuthGameMode<AEyesoreGameMode>())
	{
		GameMode->EnterSegment(Segment);
	}
}
