#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Misc/DateTime.h"
#include "DivestanTypes.h"
#include "DivestanSettings.h"
#include "DivestanSaveSubsystem.generated.h"

class UDivestanSaveGame;
class UDivestanSettingsSave;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDivestanSaveNotice, FText, Message);

/**
 * Owns all persistent state: checkpoints, world flags and user settings.
 *
 * World state is stored as flags/counters keyed by actor name. Actors restore
 * themselves in BeginPlay, which keeps save/load compatible with a fully
 * procedural level (no serialized actor list to maintain).
 */
UCLASS()
class DIVESTAN_API UDivestanSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static const FString AutoSlot;
	static const FString SettingsSlot;

	UPROPERTY(BlueprintAssignable, Category = "Divestan|Save")
	FDivestanSaveNotice OnSaveNotice;

	/** Captures the player and world state into the in-memory snapshot and writes it. */
	UFUNCTION(BlueprintCallable, Category = "Divestan|Save")
	bool SaveToSlot(const FString& SlotName, const FString& CheckpointLabel);

	UFUNCTION(BlueprintCallable, Category = "Divestan|Save")
	bool SaveCheckpoint(const FString& CheckpointLabel);

	/** Reads a slot into memory and marks it as loaded. Caller then reloads the level. */
	UFUNCTION(BlueprintCallable, Category = "Divestan|Save")
	bool LoadSlotIntoMemory(const FString& SlotName);

	UFUNCTION(BlueprintCallable, Category = "Divestan|Save")
	bool HasSave(const FString& SlotName) const;

	UFUNCTION(BlueprintCallable, Category = "Divestan|Save")
	bool DeleteSlot(const FString& SlotName);

	UFUNCTION(BlueprintPure, Category = "Divestan|Save")
	bool HasAnySave() const { return HasSave(AutoSlot); }

	UFUNCTION(BlueprintPure, Category = "Divestan|Save")
	FString GetLastSaveLabel() const;

	UFUNCTION(BlueprintPure, Category = "Divestan|Save")
	FDateTime GetLastSaveTime() const;

	/** True once LoadSlotIntoMemory succeeded and until the new level consumed it. */
	UFUNCTION(BlueprintPure, Category = "Divestan|Save")
	bool HasLoadedState() const { return bHasLoadedState; }

	UFUNCTION(BlueprintPure, Category = "Divestan|Save")
	UDivestanSaveGame* GetLoadedState() const { return LoadedState; }

	UFUNCTION(BlueprintCallable, Category = "Divestan|Save")
	void ClearLoadedState();

	// ---- World flags -------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category = "Divestan|State")
	void SetFlag(FName Key, bool bValue);

	UFUNCTION(BlueprintPure, Category = "Divestan|State")
	bool GetFlag(FName Key, bool bDefault = false) const;

	UFUNCTION(BlueprintCallable, Category = "Divestan|State")
	void SetCounter(FName Key, int32 Value);

	UFUNCTION(BlueprintPure, Category = "Divestan|State")
	int32 GetCounter(FName Key, int32 Default = 0) const;

	UFUNCTION(BlueprintCallable, Category = "Divestan|State")
	void AddPlayTime(float Seconds);

	UFUNCTION(BlueprintPure, Category = "Divestan|State")
	float GetPlayTime() const;

	UFUNCTION(BlueprintCallable, Category = "Divestan|State")
	void SetObjectiveText(const FText& Text);

	// ---- Settings ----------------------------------------------------------
	const FDivestanSettings& GetSettings() const { return Settings; }

	UFUNCTION(BlueprintCallable, Category = "Divestan|Settings")
	void UpdateSettings(const FDivestanSettings& NewSettings);

	UFUNCTION(BlueprintCallable, Category = "Divestan|Settings")
	void SaveSettings();

	/** Set before reloading the level so the main menu is skipped. */
	UFUNCTION(BlueprintCallable, Category = "Divestan|Flow")
	void SetSkipMainMenu(bool bSkip) { bSkipMainMenu = bSkip; }

	UFUNCTION(BlueprintPure, Category = "Divestan|Flow")
	bool ShouldSkipMainMenu() const { return bSkipMainMenu; }

	/** Wipes checkpoints/flags for a fresh run (settings are kept). */
	UFUNCTION(BlueprintCallable, Category = "Divestan|Flow")
	void ResetWorldState();

private:
	void LoadSettingsInternal();
	void EnsureLiveState();

public:
	/** Called by the game mode once the player pawn exists. */
	void ApplyLoadedStateToPlayer(class ADivestanCharacter* Character);

private:
	UPROPERTY() TObjectPtr<UDivestanSaveGame> LiveState;
	UPROPERTY() TObjectPtr<UDivestanSaveGame> LoadedState;
	UPROPERTY() TObjectPtr<UDivestanSettingsSave> SettingsSave;

	FDivestanSettings Settings;
	bool bHasLoadedState = false;
	bool bSkipMainMenu = false;
	FDateTime CachedSaveTime;
	FString CachedSaveLabel;
};
