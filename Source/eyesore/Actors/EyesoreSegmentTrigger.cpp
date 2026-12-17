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

void AEyesoreSegmentTrigger::MovePastRunStart(const FVector& Start, const FVector& HeroExtent)
{
	if (Segment != EEyesoreSegment::Run || bFired)
	{
		return;
	}

	const FBox SpawnOverlap = Zone->Bounds.GetBox().ExpandBy(HeroExtent);
	if (SpawnOverlap.IsInsideOrOn(Start))
	{
		// Leave room for a step before the capsule can touch the zone.
		const FVector Offset(Start.X - SpawnOverlap.Min.X + 64.0, 0.0, 0.0);
		AddActorWorldOffset(Offset);
		UE_LOG(LogTemp, Display, TEXT("[eyesore] run trigger: X %.0f cm, spawn X %.0f cm"),
			GetActorLocation().X, Start.X);
	}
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
