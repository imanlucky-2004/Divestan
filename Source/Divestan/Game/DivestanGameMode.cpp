#include "DivestanGameMode.h"

#include "DivestanCharacter.h"
#include "DivestanPlayerController.h"
#include "DivestanWorldBuilder.h"
#include "DivestanSaveSubsystem.h"
#include "DivestanSaveGame.h"
#include "DivestanSettings.h"
#include "Divestan.h"

#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ADivestanGameMode::ADivestanGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	DefaultPawnClass = ADivestanCharacter::StaticClass();
	PlayerControllerClass = ADivestanPlayerController::StaticClass();
	bStartPlayersAsSpectators = false;
	bUseSeamlessTravel = false;
}

void ADivestanGameMode::BeginPlay()
{
	Super::BeginPlay();

	UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr;
	if (Save)
	{
		UDivestanSettingsLibrary::ApplyAll(Save->GetSettings());

		FString PresetOverride;
		if (FParse::Value(FCommandLine::Get(), TEXT("DivestanPreset="), PresetOverride))
		{
			const int32 PresetIndex = FMath::Clamp(FCString::Atoi(*PresetOverride), 0, 4);
			UDivestanSettingsLibrary::ApplyGraphicsPreset(static_cast<EDivestanGraphicsPreset>(PresetIndex));
			UE_LOG(LogDivestan, Log, TEXT("Preset override -> %d"), PresetIndex);
		}
		Save->OnSaveNotice.AddDynamic(this, &ADivestanGameMode::HandleSaveNotice);

		if (Save->HasLoadedState() && Save->GetLoadedState() && !Save->GetLoadedState()->ObjectiveText.IsEmpty())
		{
			CurrentObjective = FText::FromString(Save->GetLoadedState()->ObjectiveText);
		}
	}

	if (CurrentObjective.IsEmpty())
	{
		CurrentObjective = NSLOCTEXT("DivestanGame", "StartObjective", "از جادهٔ خاکی به روستای خاموش برو.");
	}

	// Make sure the procedural world exists even in a completely empty map.
	for (TActorIterator<ADivestanWorldBuilder> It(GetWorld()); It; ++It)
	{
		WorldBuilder = *It;
		break;
	}
	if (!WorldBuilder)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		WorldBuilder = GetWorld()->SpawnActor<ADivestanWorldBuilder>(ADivestanWorldBuilder::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}

	GetWorldTimerManager().SetTimer(ApplyStateTimer, this, &ADivestanGameMode::ApplyLoadedStateDeferred, 0.7f, false);

	UE_LOG(LogDivestan, Log, TEXT("GameMode started. Objective: %s"), *CurrentObjective.ToString());
}

AActor* ADivestanGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		return *It;
	}

	// Empty map fallback: create a start before the pawn spawns.
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APlayerStart* Start = GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(),
		FVector(-3350.f, 0.f, 130.f), FRotator::ZeroRotator, Params);
	UE_LOG(LogDivestan, Warning, TEXT("No PlayerStart: spawned fallback at the village road."));
	return Start;
}

void ADivestanGameMode::ApplyLoadedStateDeferred()
{
	UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr;
	ADivestanCharacter* Character = Cast<ADivestanCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (!Character)
	{
		// Player may still be spawning; try once more shortly.
		GetWorldTimerManager().SetTimer(ApplyStateTimer, this, &ADivestanGameMode::ApplyLoadedStateDeferred, 0.4f, false);
		return;
	}

	const bool bLoaded = Save && Save->HasLoadedState();

	if (bLoaded)
	{
		Save->ApplyLoadedStateToPlayer(Character);
		if (PC)
		{
			PC->SetObjective(CurrentObjective);
			PC->ShowSubtitle(NSLOCTEXT("DivestanGame", "Loaded", "از آخرین ذخیره ادامه دادی. سکوت همان‌جاست که رهایش کردی."), 5.f);
		}
		Save->ClearLoadedState();
	}
	else
	{
		ShowIntro();

		// Guarantee a retry point even if the player dies before the first
		// safe zone. The save is taken once the intro finished.
		if (Save && !Save->HasAnySave())
		{
			FTimerHandle StartSaveTimer;
			GetWorldTimerManager().SetTimer(StartSaveTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				RequestCheckpoint(TEXT("آغاز سفر"));
			}), 2.5f, false);
		}
	}
}

void ADivestanGameMode::ShowIntro()
{
	if (bIntroShown)
	{
		return;
	}
	bIntroShown = true;

	if (ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->SetObjective(CurrentObjective);
		if (PC->IsAnyMenuOpen())
		{
			// The player is still in the main menu; the HUD will show the
			// objective as soon as the game starts.
			return;
		}
		PC->ShowSubtitle(NSLOCTEXT("DivestanGame", "Intro1", "هوا بوی خاک خیس و دود کهنه می‌دهد. کسی در این روستا نیست."), 6.f);
	}

	// Second line, a few seconds later.
	FTimerHandle LineTimer;
	GetWorldTimerManager().SetTimer(LineTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
		{
			PC->ShowSubtitle(NSLOCTEXT("DivestanGame", "Intro2", "چراغ‌قوه را با F روشن کن. نور، دوست و دشمن است."), 5.f);
		}
	}), 7.f, false);
}

void ADivestanGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (FParse::Param(FCommandLine::Get(), TEXT("DivestanStats")))
	{
		StatsAccumulator += DeltaSeconds;
		++StatsFrames;
		StatsWorstFrameMs = FMath::Max(StatsWorstFrameMs, DeltaSeconds * 1000.f);
		if (StatsAccumulator >= 5.f)
		{
			const float AvgMs = (StatsAccumulator * 1000.f) / FMath::Max(1, StatsFrames);
			UE_LOG(LogDivestan, Log, TEXT("STATS frames=%d avg_ms=%.2f avg_fps=%.1f worst_ms=%.2f"), StatsFrames, AvgMs, 1000.f / FMath::Max(0.001f, AvgMs), StatsWorstFrameMs);
			StatsAccumulator = 0.f;
			StatsFrames = 0;
			StatsWorstFrameMs = 0.f;
		}
	}

	if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Save->AddPlayTime(DeltaSeconds);
	}
}

bool ADivestanGameMode::ShouldShowMainMenu() const
{
	if (FParse::Param(FCommandLine::Get(), TEXT("SkipMainMenu")))
	{
		return false;
	}
	if (const UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		return !Save->ShouldSkipMainMenu();
	}
	return true;
}

void ADivestanGameMode::SetObjective(const FText& NewObjective)
{
	if (NewObjective.IsEmpty())
	{
		return;
	}
	CurrentObjective = NewObjective;

	if (ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->SetObjective(NewObjective);
	}
}

void ADivestanGameMode::RequestCheckpoint(const FString& Label)
{
	if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Save->SaveCheckpoint(Label);
	}
}

void ADivestanGameMode::StartNewGameSequence()
{
	bIntroShown = false;
	SetObjective(NSLOCTEXT("DivestanGame", "StartObjective", "از جادهٔ خاکی به روستای خاموش برو."));
	ShowIntro();
}

void ADivestanGameMode::HandleSaveNotice(FText Message)
{
	if (ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->ShowSubtitle(Message, 3.f);
	}
}
