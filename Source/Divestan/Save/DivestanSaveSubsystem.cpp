#include "DivestanSaveSubsystem.h"

#include "DivestanSaveGame.h"
#include "DivestanCharacter.h"
#include "DivestanHealthComponent.h"
#include "DivestanStaminaComponent.h"
#include "DivestanInventoryComponent.h"
#include "DivestanFlashlightComponent.h"
#include "Divestan.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

const FString UDivestanSaveSubsystem::AutoSlot = TEXT("Divestan_Checkpoint");
const FString UDivestanSaveSubsystem::SettingsSlot = TEXT("Divestan_Settings");

void UDivestanSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	EnsureLiveState();
	LoadSettingsInternal();

	// Cache checkpoint metadata so the main menu can show "continue" details
	// without loading the whole world state.
	if (UGameplayStatics::DoesSaveGameExist(AutoSlot, 0))
	{
		if (const UDivestanSaveGame* Save = Cast<UDivestanSaveGame>(UGameplayStatics::LoadGameFromSlot(AutoSlot, 0)))
		{
			CachedSaveLabel = Save->CheckpointLabel;
			CachedSaveTime = Save->SavedAt;
		}
	}

	UE_LOG(LogDivestan, Log, TEXT("Save subsystem ready (slot '%s')"), *AutoSlot);
}

void UDivestanSaveSubsystem::Deinitialize()
{
	ADivestanCharacter* Character = Cast<ADivestanCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (LiveState && (!Character || !Character->bDead))
	{
		UGameplayStatics::SaveGameToSlot(LiveState, AutoSlot, 0);
	}
	SaveSettings();
	Super::Deinitialize();
}

void UDivestanSaveSubsystem::EnsureLiveState()
{
	if (!LiveState)
	{
		LiveState = NewObject<UDivestanSaveGame>(this);
		LiveState->Version = UDivestanSaveGame::CurrentVersion;
		LiveState->SavedAt = FDateTime::UtcNow();
	}
}

bool UDivestanSaveSubsystem::SaveToSlot(const FString& SlotName, const FString& CheckpointLabel)
{
	EnsureLiveState();

	if (ADivestanCharacter* Character = Cast<ADivestanCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
	{
		LiveState->PlayerTransform = Character->GetActorTransform();
		if (const UDivestanHealthComponent* Health = Character->GetHealthComponent())
		{
			LiveState->Health = Health->CurrentHealth;
		}
		if (const UDivestanStaminaComponent* Stamina = Character->GetStaminaComponent())
		{
			LiveState->Stamina = Stamina->CurrentStamina;
		}
		if (const UDivestanFlashlightComponent* Flashlight = Character->GetFlashlightComponent())
		{
			LiveState->Battery = Flashlight->Battery;
			LiveState->bFlashlightOn = Flashlight->IsOn();
		}
		if (const UDivestanInventoryComponent* Inventory = Character->GetInventoryComponent())
		{
			LiveState->Inventory = Inventory->GetSaveEntries();
		}
	}

	LiveState->Version = UDivestanSaveGame::CurrentVersion;
	LiveState->LevelName = GetWorld() ? GetWorld()->GetName() : FString();
	LiveState->CheckpointLabel = CheckpointLabel;
	LiveState->SavedAt = FDateTime::UtcNow();
	LiveState->Difficulty = Settings.Difficulty;

	const bool bSaved = UGameplayStatics::SaveGameToSlot(LiveState, SlotName, 0);
	if (bSaved)
	{
		CachedSaveLabel = CheckpointLabel;
		CachedSaveTime = LiveState->SavedAt;
		OnSaveNotice.Broadcast(FText::FromString(TEXT("ذخیره شد: ") + CheckpointLabel));
		UE_LOG(LogDivestan, Log, TEXT("Saved checkpoint '%s' to slot '%s'"), *CheckpointLabel, *SlotName);
	}
	else
	{
		OnSaveNotice.Broadcast(FText::FromString(TEXT("خطا: ذخیره‌سازی ناموفق بود.")));
		UE_LOG(LogDivestan, Error, TEXT("Failed to save slot '%s'"), *SlotName);
	}
	return bSaved;
}

bool UDivestanSaveSubsystem::SaveCheckpoint(const FString& CheckpointLabel)
{
	return SaveToSlot(AutoSlot, CheckpointLabel);
}

bool UDivestanSaveSubsystem::LoadSlotIntoMemory(const FString& SlotName)
{
	if (!UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		OnSaveNotice.Broadcast(FText::FromString(TEXT("فایل ذخیره‌ای پیدا نشد.")));
		return false;
	}

	USaveGame* Raw = UGameplayStatics::LoadGameFromSlot(SlotName, 0);
	UDivestanSaveGame* Save = Cast<UDivestanSaveGame>(Raw);
	if (!Save)
	{
		UE_LOG(LogDivestan, Error, TEXT("Save slot '%s' is corrupt or has an unknown format."), *SlotName);
		OnSaveNotice.Broadcast(FText::FromString(TEXT("فایل ذخیره آسیب دیده است.")));
		return false;
	}

	if (Save->Version < UDivestanSaveGame::CurrentVersion)
	{
		UE_LOG(LogDivestan, Warning, TEXT("Migrating save v%d -> v%d"), Save->Version, UDivestanSaveGame::CurrentVersion);
		Save->Version = UDivestanSaveGame::CurrentVersion;
	}

	LoadedState = Save;
	bHasLoadedState = true;
	CachedSaveLabel = Save->CheckpointLabel;
	CachedSaveTime = Save->SavedAt;

	// Continue writing into the loaded state so flags picked up after loading
	// survive the next checkpoint.
	LiveState = Save;
	Settings.Difficulty = Save->Difficulty;

	UE_LOG(LogDivestan, Log, TEXT("Loaded slot '%s' (%s)"), *SlotName, *Save->CheckpointLabel);
	return true;
}

bool UDivestanSaveSubsystem::HasSave(const FString& SlotName) const
{
	return UGameplayStatics::DoesSaveGameExist(SlotName, 0);
}

bool UDivestanSaveSubsystem::DeleteSlot(const FString& SlotName)
{
	if (HasSave(SlotName))
	{
		return UGameplayStatics::DeleteGameInSlot(SlotName, 0);
	}
	return false;
}

FString UDivestanSaveSubsystem::GetLastSaveLabel() const
{
	return CachedSaveLabel;
}

FDateTime UDivestanSaveSubsystem::GetLastSaveTime() const
{
	return CachedSaveTime;
}

void UDivestanSaveSubsystem::ClearLoadedState()
{
	bHasLoadedState = false;
	LoadedState = nullptr;
}

void UDivestanSaveSubsystem::SetFlag(FName Key, bool bValue)
{
	EnsureLiveState();
	LiveState->Flags.Add(Key, bValue);
}

bool UDivestanSaveSubsystem::GetFlag(FName Key, bool bDefault) const
{
	if (LiveState)
	{
		if (const bool* Found = LiveState->Flags.Find(Key))
		{
			return *Found;
		}
	}
	return bDefault;
}

void UDivestanSaveSubsystem::SetCounter(FName Key, int32 Value)
{
	EnsureLiveState();
	LiveState->Counters.Add(Key, Value);
}

int32 UDivestanSaveSubsystem::GetCounter(FName Key, int32 Default) const
{
	if (LiveState)
	{
		if (const int32* Found = LiveState->Counters.Find(Key))
		{
			return *Found;
		}
	}
	return Default;
}

void UDivestanSaveSubsystem::AddPlayTime(float Seconds)
{
	if (Seconds <= 0.f)
	{
		return;
	}
	EnsureLiveState();
	LiveState->PlayTimeSeconds += Seconds;
}

float UDivestanSaveSubsystem::GetPlayTime() const
{
	return LiveState ? LiveState->PlayTimeSeconds : 0.f;
}

void UDivestanSaveSubsystem::SetObjectiveText(const FText& Text)
{
	EnsureLiveState();
	LiveState->ObjectiveText = Text.ToString();
}

void UDivestanSaveSubsystem::ApplyLoadedStateToPlayer(ADivestanCharacter* Character)
{
	if (!LoadedState || !Character)
	{
		return;
	}

	Character->SetActorTransform(LoadedState->PlayerTransform, false, nullptr, ETeleportType::TeleportPhysics);

	if (UDivestanHealthComponent* Health = Character->GetHealthComponent())
	{
		Health->RestoreState(LoadedState->Health);
	}
	if (UDivestanStaminaComponent* Stamina = Character->GetStaminaComponent())
	{
		Stamina->RestoreState(LoadedState->Stamina);
	}
	if (UDivestanFlashlightComponent* Flashlight = Character->GetFlashlightComponent())
	{
		Flashlight->RestoreState(LoadedState->bFlashlightOn, LoadedState->Battery);
	}
	if (UDivestanInventoryComponent* Inventory = Character->GetInventoryComponent())
	{
		Inventory->RestoreEntries(LoadedState->Inventory);
	}

	UE_LOG(LogDivestan, Log, TEXT("Applied loaded state to player"));
}

void UDivestanSaveSubsystem::UpdateSettings(const FDivestanSettings& NewSettings)
{
	Settings = NewSettings;
	LiveState->Difficulty = Settings.Difficulty;
	UDivestanSettingsLibrary::ApplyAll(Settings);
	SaveSettings();
}

void UDivestanSaveSubsystem::SaveSettings()
{
	if (!SettingsSave)
	{
		SettingsSave = NewObject<UDivestanSettingsSave>(this);
	}
	SettingsSave->Settings = Settings;
	UGameplayStatics::SaveGameToSlot(SettingsSave, SettingsSlot, 0);
}

void UDivestanSaveSubsystem::LoadSettingsInternal()
{
	Settings = FDivestanSettings();

	if (!UGameplayStatics::DoesSaveGameExist(SettingsSlot, 0))
	{
		return;
	}

	if (UDivestanSettingsSave* Save = Cast<UDivestanSettingsSave>(UGameplayStatics::LoadGameFromSlot(SettingsSlot, 0)))
	{
		Settings = Save->Settings;
		SettingsSave = Save;
		UE_LOG(LogDivestan, Log, TEXT("Settings loaded"));
	}
}

void UDivestanSaveSubsystem::ResetWorldState()
{
	LiveState = NewObject<UDivestanSaveGame>(this);
	LiveState->Version = UDivestanSaveGame::CurrentVersion;
	LiveState->Difficulty = Settings.Difficulty;
	LiveState->SavedAt = FDateTime::UtcNow();

	LoadedState = nullptr;
	bHasLoadedState = false;
	CachedSaveLabel.Reset();
	CachedSaveTime = FDateTime();

	// A fresh run overwrites the checkpoint only when the next save happens;
	// delete the stale file so "ادامه" cannot load the old run.
	DeleteSlot(AutoSlot);

	UE_LOG(LogDivestan, Log, TEXT("World state reset for a new game"));
}
