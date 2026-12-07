#include "DivestanPlayerController.h"

#include "DivestanHUDWidget.h"
#include "DivestanMenus.h"
#include "DivestanGameMode.h"
#include "DivestanSaveSubsystem.h"
#include "DivestanCreatureBase.h"
#include "DivestanCharacter.h"
#include "Divestan.h"

#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"
#include "Components/InputComponent.h"
#include "Framework/Application/SlateApplication.h"

ADivestanPlayerController::ADivestanPlayerController()
{
	bShowMouseCursor = false;
}

void ADivestanPlayerController::BeginPlay()
{
	Super::BeginPlay();

	SetGameInputMode();

	// The game viewport is not guaranteed to exist during the first BeginPlay
	// frame (especially in standalone -game). Build the UI shortly after.
	FTimerHandle UIHandle;
	GetWorldTimerManager().SetTimer(UIHandle, this, &ADivestanPlayerController::InitializeUI, 0.35f, false);
}

void ADivestanPlayerController::InitializeUI()
{
	if (!HUDWidget)
	{
		HUDWidget = CreateWidget<UDivestanHUDWidget>(this, UDivestanHUDWidget::StaticClass());
	}
	if (HUDWidget)
	{
		HUDWidget->AddToViewport(10);
		UE_LOG(LogDivestan, Log, TEXT("HUD created"));
		UE_LOG(LogDivestan, Log, TEXT("HUD added visible=%s"), HUDWidget->IsVisible() ? TEXT("yes") : TEXT("no"));
	}
	else
	{
		UE_LOG(LogDivestan, Error, TEXT("HUD creation failed"));
	}

	FTimerHandle GeoHandle;
	GetWorldTimerManager().SetTimer(GeoHandle, this, &ADivestanPlayerController::LogHudGeometry, 2.f, false);

	if (ADivestanGameMode* GM = Cast<ADivestanGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		if (GM->ShouldShowMainMenu())
		{
			ShowMainMenu();
		}
	}
}

void ADivestanPlayerController::LogHudGeometry()
{
	if (HUDWidget)
	{
		const FVector2D Cached = HUDWidget->GetCachedGeometry().GetLocalSize();
		const FVector2D Absolute = HUDWidget->GetCachedGeometry().GetAbsoluteSize();
		const FVector2D Desired = HUDWidget->GetDesiredSize();
		UE_LOG(LogDivestan, Log, TEXT("HUD geometry cached=%.0fx%.0f absolute=%.0fx%.0f desired=%.0fx%.0f"), Cached.X, Cached.Y, Absolute.X, Absolute.Y, Desired.X, Desired.Y);
		if (GEngine && GEngine->GameViewport)
		{
			FVector2D ViewportSize = FVector2D::ZeroVector;
			GEngine->GameViewport->GetViewportSize(ViewportSize);
			UE_LOG(LogDivestan, Log, TEXT("GameViewport size=%.0fx%.0f"), ViewportSize.X, ViewportSize.Y);
			if (GEngine->GameViewport->Viewport)
			{
				const FIntPoint RHI = GEngine->GameViewport->Viewport->GetSizeXY();
				UE_LOG(LogDivestan, Log, TEXT("RHI viewport=%dx%d"), RHI.X, RHI.Y);
			}
		}
	}
}

void ADivestanPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ADivestanPlayerController::HandleEscapeMenu);
		InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ADivestanPlayerController::HandleConfirm);
		InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ADivestanPlayerController::HandleConfirm);
	}
}

void ADivestanPlayerController::HandleEscapeMenu()
{
	if (bSettingsOpen)
	{
		CloseSettings();
		return;
	}
	if (bNoteOpen)
	{
		CloseNote();
		return;
	}
	if (bInventoryOpen)
	{
		ToggleInventory();
		return;
	}
	if (bPauseOpen)
	{
		TogglePauseMenu();
		return;
	}
	if (bMainMenuOpen || bDeathOpen)
	{
		return;
	}
	TogglePauseMenu();
}

void ADivestanPlayerController::HandleConfirm()
{
	if (bMainMenuOpen)
	{
		StartNewGame();
		return;
	}
	if (bDeathOpen)
	{
		LoadLastCheckpoint();
	}
}

void ADivestanPlayerController::ShowMainMenu()
{
	if (bMainMenuOpen)
	{
		return;
	}

	if (!MainMenuWidget)
	{
		MainMenuWidget = CreateWidget<UDivestanMainMenuWidget>(this, UDivestanMainMenuWidget::StaticClass());
	}
	if (MainMenuWidget)
	{
		MainMenuWidget->AddToViewport(10);
		if (HUDWidget)
		{
			HUDWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
		UE_LOG(LogDivestan, Log, TEXT("Main menu shown"));
		bMainMenuOpen = true;
		SetUIInputMode();
		UpdatePauseState();
	}
}

void ADivestanPlayerController::TogglePauseMenu()
{
	if (bDeathOpen || bMainMenuOpen)
	{
		return;
	}

	if (bPauseOpen)
	{
		if (bSettingsOpen)
		{
			CloseSettings();
		}
		if (PauseWidget)
		{
			PauseWidget->RemoveFromParent();
			PauseWidget = nullptr;
		}
		bPauseOpen = false;
	}
	else
	{
		if (bInventoryOpen)
		{
			ToggleInventory();
		}
		if (!PauseWidget)
		{
			PauseWidget = CreateWidget<UDivestanPauseWidget>(this, UDivestanPauseWidget::StaticClass());
		}
		if (PauseWidget)
		{
			PauseWidget->AddToViewport(10);
			bPauseOpen = true;
		}
	}

	if (bPauseOpen)
	{
		SetUIInputMode();
	}
	else if (!bSettingsOpen && !bInventoryOpen && !bNoteOpen && !bDeathOpen && !bMainMenuOpen)
	{
		SetGameInputMode();
	}
	UpdatePauseState();
}

void ADivestanPlayerController::ToggleInventory()
{
	if (bDeathOpen || bMainMenuOpen || bNoteOpen || bSettingsOpen)
	{
		return;
	}

	if (bInventoryOpen)
	{
		if (InventoryWidget)
		{
			InventoryWidget->RemoveFromParent();
			InventoryWidget = nullptr;
		}
		bInventoryOpen = false;
	}
	else
	{
		if (bPauseOpen)
		{
			return;
		}
		if (!InventoryWidget)
		{
			InventoryWidget = CreateWidget<UDivestanInventoryWidget>(this, UDivestanInventoryWidget::StaticClass());
		}
		if (InventoryWidget)
		{
			InventoryWidget->AddToViewport(12);
			bInventoryOpen = true;
			SetUIInputMode();
		}
	}

	if (!bInventoryOpen && !bPauseOpen && !bNoteOpen && !bDeathOpen && !bMainMenuOpen && !bSettingsOpen)
	{
		SetGameInputMode();
	}
	UpdatePauseState();
}

void ADivestanPlayerController::ShowNote(const FText& Title, const FText& Body)
{
	if (bDeathOpen || bMainMenuOpen || bNoteOpen)
	{
		return;
	}

	if (!NoteWidget)
	{
		NoteWidget = CreateWidget<UDivestanNoteWidget>(this, UDivestanNoteWidget::StaticClass());
	}
	if (NoteWidget)
	{
		NoteWidget->SetContent(Title, Body);
		NoteWidget->AddToViewport(14);
		bNoteOpen = true;
		SetUIInputMode();
		UpdatePauseState();
	}
}

void ADivestanPlayerController::CloseNote()
{
	if (NoteWidget)
	{
		NoteWidget->RemoveFromParent();
		NoteWidget = nullptr;
	}
	bNoteOpen = false;

	if (!bPauseOpen && !bInventoryOpen && !bDeathOpen && !bMainMenuOpen && !bSettingsOpen)
	{
		SetGameInputMode();
	}
	UpdatePauseState();
}

void ADivestanPlayerController::OpenSettings()
{
	if (bSettingsOpen)
	{
		return;
	}
	if (!SettingsWidget)
	{
		SettingsWidget = CreateWidget<UDivestanSettingsWidget>(this, UDivestanSettingsWidget::StaticClass());
	}
	if (SettingsWidget)
	{
		SettingsWidget->AddToViewport(20);
		bSettingsOpen = true;
		SetUIInputMode();
		UpdatePauseState();
	}
}

void ADivestanPlayerController::CloseSettings()
{
	if (SettingsWidget)
	{
		SettingsWidget->RemoveFromParent();
		SettingsWidget = nullptr;
	}
	bSettingsOpen = false;

	if (bPauseOpen || bMainMenuOpen || bInventoryOpen || bNoteOpen || bDeathOpen)
	{
		SetUIInputMode();
	}
	else
	{
		SetGameInputMode();
	}
	UpdatePauseState();
}

void ADivestanPlayerController::ShowSubtitle(const FText& Text, float Duration)
{
	if (const UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		if (!Save->GetSettings().bSubtitles)
		{
			return;
		}
	}
	if (HUDWidget)
	{
		HUDWidget->ShowSubtitle(Text, Duration);
	}
}

void ADivestanPlayerController::SetObjective(const FText& Text)
{
	if (HUDWidget)
	{
		HUDWidget->SetObjective(Text);
	}
	if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Save->SetObjectiveText(Text);
	}
}

void ADivestanPlayerController::HandlePlayerDeath(AActor* Killer)
{
	TearDownMenuWidgets();

	if (!DeathWidget)
	{
		DeathWidget = CreateWidget<UDivestanDeathWidget>(this, UDivestanDeathWidget::StaticClass());
	}
	if (DeathWidget)
	{
		FText Cause = NSLOCTEXT("DivestanDeath", "Dark", "تاریکی تو را بلعید.");
		if (const ADivestanCreatureBase* Creature = Cast<ADivestanCreatureBase>(Killer))
		{
			Cause = FText::FromString(TEXT("این بار ") + Creature->CreatureName.ToString() + TEXT(" زودتر تو را دید."));
		}
		DeathWidget->SetCause(Cause);
		DeathWidget->AddToViewport(30);
		bDeathOpen = true;
		SetUIInputMode();
		UpdatePauseState();
	}

	if (HUDWidget)
	{
		HUDWidget->ShowSubtitle(NSLOCTEXT("DivestanDeath", "Fade", "چشمانت سنگین می‌شوند..."), 6.f);
	}
}

void ADivestanPlayerController::StartNewGame()
{
	if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Save->ResetWorldState();
		Save->SetSkipMainMenu(true);
	}

	TearDownMenuWidgets();
	UGameplayStatics::SetGamePaused(this, false);
	SetGameInputMode();

	const FString Level = UGameplayStatics::GetCurrentLevelName(this, true);
	UGameplayStatics::OpenLevel(this, FName(*Level));
}

void ADivestanPlayerController::ContinueGame()
{
	UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr;
	if (!Save || !Save->LoadSlotIntoMemory(UDivestanSaveSubsystem::AutoSlot))
	{
		ShowSubtitle(NSLOCTEXT("DivestanFlow", "NoSave", "ذخیره‌ای برای ادامه پیدا نشد."), 4.f);
		return;
	}

	Save->SetSkipMainMenu(true);
	TearDownMenuWidgets();
	UGameplayStatics::SetGamePaused(this, false);

	const FString Level = UGameplayStatics::GetCurrentLevelName(this, true);
	UGameplayStatics::OpenLevel(this, FName(*Level));
}

void ADivestanPlayerController::LoadLastCheckpoint()
{
	UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr;
	if (!Save || !Save->HasAnySave())
	{
		StartNewGame();
		return;
	}
	ContinueGame();
}

void ADivestanPlayerController::SaveManualCheckpoint()
{
	if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Save->SaveCheckpoint(NSLOCTEXT("DivestanFlow", "ManualSave", "ذخیرهٔ دستی").ToString());
		ShowSubtitle(NSLOCTEXT("DivestanFlow", "Saved", "ذخیره شد."), 2.5f);
	}
}

void ADivestanPlayerController::QuitGame()
{
	UKismetSystemLibrary::QuitGame(GetWorld(), this, EQuitPreference::Quit, false);
}

void ADivestanPlayerController::TearDownMenuWidgets()
{
	if (SettingsWidget) { SettingsWidget->RemoveFromParent(); SettingsWidget = nullptr; }
	if (NoteWidget)     { NoteWidget->RemoveFromParent(); NoteWidget = nullptr; }
	if (InventoryWidget){ InventoryWidget->RemoveFromParent(); InventoryWidget = nullptr; }
	if (PauseWidget)    { PauseWidget->RemoveFromParent(); PauseWidget = nullptr; }
	if (MainMenuWidget) { MainMenuWidget->RemoveFromParent(); MainMenuWidget = nullptr; }
	if (DeathWidget)    { DeathWidget->RemoveFromParent(); DeathWidget = nullptr; }

	bSettingsOpen = false;
	bNoteOpen = false;
	bInventoryOpen = false;
	bPauseOpen = false;
	bMainMenuOpen = false;
	bDeathOpen = false;
}

void ADivestanPlayerController::SetUIInputMode()
{
	FInputModeGameAndUI Mode;
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Mode.SetHideCursorDuringCapture(false);
	SetInputMode(Mode);
	bShowMouseCursor = true;
}

void ADivestanPlayerController::SetGameInputMode()
{
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

void ADivestanPlayerController::UpdatePauseState()
{
	const bool bShouldPause = IsAnyMenuOpen();
	UGameplayStatics::SetGamePaused(this, bShouldPause);
}
