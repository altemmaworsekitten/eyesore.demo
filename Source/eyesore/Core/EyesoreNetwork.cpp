#include "EyesoreNetwork.h"

#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

AEyesoreGameState::AEyesoreGameState()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetCullDistanceSquared(0.f);
}

void AEyesoreGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEyesoreGameState, HeroHealth);
	DOREPLIFETIME(AEyesoreGameState, HeroPosition);
	DOREPLIFETIME(AEyesoreGameState, Wave);
}

void AEyesoreGameState::SetHeroHealth(int32 NewHealth)
{
	if (HeroHealth == NewHealth) return;
	HeroHealth = NewHealth;
	OnHealthChanged.Broadcast(HeroHealth, GetMaxHealth());
}

void AEyesoreGameState::SetHeroPosition(FVector2D NewPosition)
{
	HeroPosition = NewPosition;
}

void AEyesoreGameState::OnRep_HeroHealth()
{
	UE_LOG(LogTemp, Display, TEXT("[eyesore] net: OnRep_HeroHealth %d"), HeroHealth);
	OnHealthChanged.Broadcast(HeroHealth, GetMaxHealth());
}

void AEyesoreGameState::OnRep_HeroPosition()
{
	UE_LOG(LogTemp, Display, TEXT("[eyesore] net: OnRep_HeroPosition %s"), *HeroPosition.ToString());
}

AEyesoreHeroAvatar::AEyesoreHeroAvatar()
{
	bReplicates = true;
	SetReplicateMovement(true);
	SetNetCullDistanceSquared(1000000.f); // ~1000 m: аватар виден всем в метро
	bAlwaysRelevant = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void AEyesoreHeroAvatar::SetHeroPosition(FVector2D NewPosition)
{
	const FVector Location(NewPosition.X, 0.f, NewPosition.Y);
	SetActorLocation(Location);
	if (HasAuthority())
	{
		FRepMovement Rep;
		Rep.Location = Location;
		Rep.Rotation = Root->GetComponentRotation();
		Rep.LinearVelocity = FVector::ZeroVector;
		SetReplicatedMovement(Rep);
	}
}
