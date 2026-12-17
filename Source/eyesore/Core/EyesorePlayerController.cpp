#include "EyesorePlayerController.h"

#include "Engine/GameViewportClient.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "EyesoreCutscene.h"
#include "EyesoreDance.h"
#include "EyesoreHero.h"
#include "EyesoreBossBar.h"
#include "EyesoreMenu.h"
#include "EyesoreRace.h"
#include "EyesoreBoss.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	FString LookNameFor(int32 Round)
	{
		switch (Round % 3)
		{
		case 1: return TEXT("VOID");
		case 2: return TEXT("GLASS");
		default: return TEXT("NEON");
		}
	}
}

AEyesorePlayerController::AEyesorePlayerController()
{
	// The menu owns the cursor until START hands it back to the run.
	bShowMouseCursor = false;
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UInputAction> MoveFinder(TEXT("/Game/Input/IA_Move.IA_Move"));
	if (MoveFinder.Succeeded())
	{
		MoveAction = MoveFinder.Object;
	}

	// The dance segment is out of scope; its input actions are not shipped,
	// so the four IA_Dance* references are not loaded here. The bindings
	// below stay behind null checks and the dance simply never activates.
}

void AEyesorePlayerController::BeginPlay()
{
	Super::BeginPlay();

	// UE's cinematic tonemap washes flat 2D palettes out; pixel art
	// must reach the screen exactly as authored.
	ConsoleCommand(TEXT("showflag.Tonemapper 0"));

	if (GEngine && GEngine->GameViewport)
	{
		Menu = SNew(SEyesoreMenu);
		Menu->SetOnStart(FSimpleDelegate::CreateUObject(this, &AEyesorePlayerController::StartRun));
		Menu->SetOnQuit(FSimpleDelegate::CreateUObject(this, &AEyesorePlayerController::QuitGame));
		GEngine->GameViewport->AddViewportWidgetContent(Menu.ToSharedRef());

		SetInputMode(FInputModeUIOnly());
		bShowMouseCursor = true;
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
}

void AEyesorePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		const TSharedPtr<SWidget> Widgets[] = { RunHUD, Menu, Cutscene, RaceWidget, DanceWidget, BossBar };
		for (const TSharedPtr<SWidget>& Widget : Widgets)
		{
			if (Widget.IsValid())
			{
				Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AEyesorePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// The race reuses the move axis; the dance owns the arrow keys.
	// The dance actions are authored by hand, so they may not exist yet.
	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if (MoveAction)
		{
			Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AEyesorePlayerController::RaceMove);
		}
		if (DanceLeftAction)
		{
			Input->BindAction(DanceLeftAction, ETriggerEvent::Started, this, &AEyesorePlayerController::HitLeft);
		}
		if (DanceDownAction)
		{
			Input->BindAction(DanceDownAction, ETriggerEvent::Started, this, &AEyesorePlayerController::HitDown);
		}
		if (DanceUpAction)
		{
			Input->BindAction(DanceUpAction, ETriggerEvent::Started, this, &AEyesorePlayerController::HitUp);
		}
		if (DanceRightAction)
		{
			Input->BindAction(DanceRightAction, ETriggerEvent::Started, this, &AEyesorePlayerController::HitRight);
		}
	}
}

void AEyesorePlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsValid(Boss))
	{
		const float Health = Boss->GetHealthPercent();
		if (BossBar.IsValid())
		{
			BossBar->SetHealth(Health);
		}
		if (Health <= 0.f)
		{
			EndBoss();
			ShowVictory();
		}
	}

	if (!bRacing)
	{
		return;
	}

	// Arcade model: the car ramps to full speed, distance is the clock.
	RaceSpeed = FMath::Min(1.f, RaceSpeed + DeltaSeconds * 0.07f);
	RaceDistance += RaceSpeed * DeltaSeconds * 1400.f;

	for (FVector2D& Car : Traffic)
	{
		Car.Y -= RaceSpeed * DeltaSeconds * 0.60f;
		if (Car.Y < 0.f)
		{
			Car.Y = 1.f;
			Car.X = FMath::FRandRange(-1.f, 1.f);
		}
		if (Car.Y < 0.06f && FMath::Abs(Car.X - RaceX) < 0.28f)
		{
			RaceSpeed = 0.15f;
			Car.Y = 1.f;
			Car.X = FMath::FRandRange(-1.f, 1.f);
			UE_LOG(LogTemp, Display, TEXT("[eyesore] race: clipped a car"));
		}
	}

	if (RaceWidget.IsValid())
	{
		RaceWidget->SetState(RaceSpeed, RaceX, Traffic);
	}

	if (RaceDistance >= 3000.f)
	{
		EndRace();
	}

	if (bDancing)
	{
		DanceTime += DeltaSeconds;

		for (int32 i = Notes.Num() - 1; i >= 0; --i)
		{
			if (Notes[i].Time < DanceTime - 0.30f)
			{
				Notes.RemoveAt(i);
				UE_LOG(LogTemp, Display, TEXT("[eyesore] dance: miss"));
			}
		}

		if (Notes.Num() == 0)
		{
			// round cleared - next look, or the battle is over
			if (DanceRound >= 2)
			{
				EndDance();
			}
			else
			{
				++DanceRound;
				StartRound();
			}
		}

		if (DanceWidget.IsValid())
		{
			DanceWidget->SetState(Notes, DanceTime, DanceRound, DanceScore, LookNameFor(DanceRound));
		}
	}
}

void AEyesorePlayerController::StartBoss()
{
	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(this, AEyesoreBoss::StaticClass(), Found);
	if (Found.IsEmpty())
	{
		return;
	}

	Boss = CastChecked<AEyesoreBoss>(Found[0]);
	Boss->SetEncounterActive();
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		BossBar = SNew(SEyesoreBossBar);
		BossBar->SetVisibility(EVisibility::HitTestInvisible);
		Viewport->AddViewportWidgetContent(BossBar.ToSharedRef());
	}

	UE_LOG(LogTemp, Display, TEXT("[eyesore] boss: it is waiting"));
}

void AEyesorePlayerController::EndBoss()
{
	if (Boss)
	{
		Boss->Destroy();
		Boss = nullptr;
	}

	if (GEngine && GEngine->GameViewport && BossBar.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(BossBar.ToSharedRef());
	}
	BossBar.Reset();
}

void AEyesorePlayerController::RaceMove(const FInputActionValue& Value)
{
	if (!bRacing)
	{
		return;
	}

	const float Axis = Value.Get<FVector2D>().X;
	RaceX = FMath::Clamp(RaceX + Axis * GetWorld()->GetDeltaSeconds() * 1.5f, -1.f, 1.f);
}

void AEyesorePlayerController::StartRound()
{
	Notes.Reset();
	for (int32 i = 0; i < 8; ++i)
	{
		FDanceNote Note;
		Note.Dir = FMath::RandRange(0, 3);
		Note.Time = 1.0f + i * 0.5f;
		Notes.Add(Note);
	}
	DanceTime = 0.f;
}

void AEyesorePlayerController::HitDance(int32 Dir)
{
	if (!bDancing)
	{
		return;
	}

	int32 Best = -1;
	float BestError = 0.30f;
	for (int32 i = 0; i < Notes.Num(); ++i)
	{
		if (Notes[i].Dir != Dir)
		{
			continue;
		}
		const float Error = FMath::Abs(Notes[i].Time - DanceTime);
		if (Error <= BestError)
		{
			Best = i;
			BestError = Error;
		}
	}

	if (Best < 0)
	{
		return;
	}

	DanceScore += (BestError <= 0.12f) ? 150 : 80;
	UE_LOG(LogTemp, Display, TEXT("[eyesore] dance: %s, score %d"),
		BestError <= 0.12f ? TEXT("perfect") : TEXT("good"), DanceScore);
	Notes.RemoveAt(Best);
}

void AEyesorePlayerController::StartDance()
{
	if (GEngine && GEngine->GameViewport)
	{
		DanceWidget = SNew(SEyesoreDance);
		GEngine->GameViewport->AddViewportWidgetContent(DanceWidget.ToSharedRef());
	}

	DanceRound = 0;
	DanceScore = 0;
	bDancing = true;
	if (AEyesoreHero* Hero = Cast<AEyesoreHero>(GetPawn()))
	{
		Hero->SetControlEnabled(false);
	}
	StartRound();

	SetInputMode(FInputModeGameOnly());
	UE_LOG(LogTemp, Display, TEXT("[eyesore] dance: battle started"));
}

void AEyesorePlayerController::EndDance()
{
	bDancing = false;

	if (GEngine && GEngine->GameViewport && DanceWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(DanceWidget.ToSharedRef());
	}
	DanceWidget.Reset();

	if (AEyesoreHero* Hero = Cast<AEyesoreHero>(GetPawn()))
	{
		Hero->SetControlEnabled(true);
	}

	SetInputMode(FInputModeGameOnly());
	UE_LOG(LogTemp, Display, TEXT("[eyesore] dance: battle over, score %d"), DanceScore);
}

void AEyesorePlayerController::StartRace()
{
	// The controller keeps its input: the race steers on the move axis.
	// Only the shell's own handlers are switched off.
	APawn* Pawn = GetPawn();
	if (Pawn)
	{
		Pawn->SetActorHiddenInGame(true);
		if (AEyesoreHero* Hero = Cast<AEyesoreHero>(Pawn))
		{
			Hero->SetControlEnabled(false);
		}
	}

	bRacing = true;
	RaceSpeed = 0.25f;
	RaceX = 0.f;
	RaceDistance = 0.f;
	Traffic.Reset();
	for (int32 i = 0; i < 6; ++i)
	{
		Traffic.Add(FVector2D(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(0.25f, 1.f)));
	}

	if (GEngine && GEngine->GameViewport)
	{
		RaceWidget = SNew(SEyesoreRace);
		GEngine->GameViewport->AddViewportWidgetContent(RaceWidget.ToSharedRef());
	}

	SetInputMode(FInputModeGameOnly());
	UE_LOG(LogTemp, Display, TEXT("[eyesore] race: run started"));
}

void AEyesorePlayerController::EndRace()
{
	bRacing = false;

	if (GEngine && GEngine->GameViewport && RaceWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(RaceWidget.ToSharedRef());
	}
	RaceWidget.Reset();

	APawn* Pawn = GetPawn();
	if (Pawn)
	{
		Pawn->SetActorHiddenInGame(false);
		if (AEyesoreHero* Hero = Cast<AEyesoreHero>(Pawn))
		{
			Hero->SetControlEnabled(true);
		}
	}

	SetInputMode(FInputModeGameOnly());
	UE_LOG(LogTemp, Display, TEXT("[eyesore] race: finished at %.0f m"), RaceDistance);
}

void AEyesorePlayerController::StartRun()
{
	if (GEngine && GEngine->GameViewport && Menu.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
		Menu.Reset();
	}

	ShowRunHUD();
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;

	UE_LOG(LogTemp, Display, TEXT("[eyesore] menu: run started"));
}

void AEyesorePlayerController::ShowRunHUD()
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (!Viewport || RunHUD.IsValid())
	{
		return;
	}

	RunHUD = SNew(SBox)
		.Visibility(EVisibility::HitTestInvisible)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(18.f))
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
			.BorderBackgroundColor(FLinearColor(0.025f, 0.02f, 0.06f, 0.9f))
			.Padding(10.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).WidthOverride(175.f).HeightOverride(12.f)
					[
						SNew(SProgressBar)
						.FillColorAndOpacity(FLinearColor(0.95f, 0.36f, 0.63f))
						.Percent_Lambda([this]() -> TOptional<float>
						{
							const AEyesoreHero* Hero = Cast<AEyesoreHero>(GetPawn());
							return Hero ? Hero->GetHealthPercent() : 0.f;
						})
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						const AEyesoreHero* Hero = Cast<AEyesoreHero>(GetPawn());
						return FText::Format(NSLOCTEXT("Eyesore", "HudGhosts", "SHARDS  {0}"),
							Hero ? Hero->GetGhosts() : 0);
					})
				]
			]
		];
	Viewport->AddViewportWidgetContent(RunHUD.ToSharedRef());
}

void AEyesorePlayerController::ShowVictory()
{
	bRunComplete = true;
	UE_LOG(LogTemp, Display, TEXT("[eyesore] boss defeated: run complete"));
	ShowCutscene(NSLOCTEXT("Eyesore", "Victory", "The simulation opens. You made it out."));
}

void AEyesorePlayerController::ShowCutscene(const FText& Text)
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (!Viewport)
	{
		return;
	}

	if (Cutscene.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(Cutscene.ToSharedRef());
	}
	if (AEyesoreHero* Hero = Cast<AEyesoreHero>(GetPawn()))
	{
		Hero->SetControlEnabled(false);
	}

	Cutscene = SNew(SEyesoreCutscene)
		.Line(Text)
		.ButtonLabel(bRunComplete ? NSLOCTEXT("Eyesore", "Replay", "PLAY AGAIN")
			: NSLOCTEXT("Eyesore", "Next", "NEXT"));
	Cutscene->SetOnDone(FSimpleDelegate::CreateUObject(this, &AEyesorePlayerController::EndCutscene));
	Viewport->AddViewportWidgetContent(Cutscene.ToSharedRef(), 10);

	SetInputMode(FInputModeUIOnly());
	// Slate can swallow the release of the key that walked us into the zone.
	FlushPressedKeys();
	bShowMouseCursor = true;
}

void AEyesorePlayerController::EndCutscene()
{
	if (bRunComplete)
	{
		UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
		return;
	}

	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport(); Viewport && Cutscene.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(Cutscene.ToSharedRef());
		Cutscene.Reset();
	}

	if (AEyesoreHero* Hero = Cast<AEyesoreHero>(GetPawn()))
	{
		Hero->SetControlEnabled(true);
	}
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

void AEyesorePlayerController::ResetAfterDeath()
{
	if (IsValid(Boss))
	{
		Boss->ResetEncounter();
	}
	EndCutscene();
	FlushPressedKeys();
}

void AEyesorePlayerController::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
