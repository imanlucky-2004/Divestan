#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DivestanPlayerController.generated.h"

class UDivestanHUDWidget;
class UDivestanPauseWidget;
class UDivestanInventoryWidget;
class UDivestanNoteWidget;
class UDivestanDeathWidget;
class UDivestanMainMenuWidget;
class UDivestanSettingsWidget;

/**
 * Owns the entire Persian/RTL interface and the flow between menu, play,
 * notes, pause, settings and death.
 */
UCLASS()
class DIVESTAN_API ADivestanPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ADivestanPlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	// ---- Interface ---------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category = "Divestan|UI") void ShowMainMenu();
	UFUNCTION(BlueprintCallable, Category = "Divestan|UI") void TogglePauseMenu();
	UFUNCTION(BlueprintCallable, Category = "Divestan|UI") void ToggleInventory();
	UFUNCTION(BlueprintCallable, Category = "Divestan|UI") void ShowNote(const FText& Title, const FText& Body);
	UFUNCTION(BlueprintCallable, Category = "Divestan|UI") void CloseNote();
	UFUNCTION(BlueprintCallable, Category = "Divestan|UI") void OpenSettings();
	UFUNCTION(BlueprintCallable, Category = "Divestan|UI") void CloseSettings();
	UFUNCTION(BlueprintCallable, Category = "Divestan|UI") void ShowSubtitle(const FText& Text, float Duration = 4.f);
	UFUNCTION(BlueprintCallable, Category = "Divestan|UI") void SetObjective(const FText& Text);
	UFUNCTION(BlueprintCallable, Category = "Divestan|UI") void HandlePlayerDeath(AActor* Killer);

	// ---- Game flow ---------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category = "Divestan|Flow") void StartNewGame();
	UFUNCTION(BlueprintCallable, Category = "Divestan|Flow") void ContinueGame();
	UFUNCTION(BlueprintCallable, Category = "Divestan|Flow") void LoadLastCheckpoint();
	UFUNCTION(BlueprintCallable, Category = "Divestan|Flow") void SaveManualCheckpoint();
	UFUNCTION(BlueprintCallable, Category = "Divestan|Flow") void QuitGame();

	UFUNCTION(BlueprintPure, Category = "Divestan|UI")
	bool IsAnyMenuOpen() const { return bMainMenuOpen || bPauseOpen || bInventoryOpen || bNoteOpen || bDeathOpen; }

protected:
	void HandleEscapeMenu();
	void HandleConfirm();
	void InitializeUI();
	void LogHudGeometry();
	void SetUIInputMode();
	void SetGameInputMode();
	void TearDownMenuWidgets();
	void UpdatePauseState();

	UPROPERTY() TObjectPtr<UDivestanHUDWidget> HUDWidget;
	UPROPERTY() TObjectPtr<UDivestanMainMenuWidget> MainMenuWidget;
	UPROPERTY() TObjectPtr<UDivestanPauseWidget> PauseWidget;
	UPROPERTY() TObjectPtr<UDivestanInventoryWidget> InventoryWidget;
	UPROPERTY() TObjectPtr<UDivestanNoteWidget> NoteWidget;
	UPROPERTY() TObjectPtr<UDivestanDeathWidget> DeathWidget;
	UPROPERTY() TObjectPtr<UDivestanSettingsWidget> SettingsWidget;

	bool bMainMenuOpen = false;
	bool bPauseOpen = false;
	bool bInventoryOpen = false;
	bool bNoteOpen = false;
	bool bDeathOpen = false;
	bool bSettingsOpen = false;
};
