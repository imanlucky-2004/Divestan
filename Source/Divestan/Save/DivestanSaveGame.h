#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "DivestanTypes.h"
#include "DivestanSettings.h"
#include "DivestanSaveGame.generated.h"

/** On-disk checkpoint. Version is bumped whenever the layout changes. */
UCLASS()
class DIVESTAN_API UDivestanSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 3;

	UPROPERTY() int32 Version = CurrentVersion;
	UPROPERTY() FString LevelName;
	UPROPERTY() FString CheckpointLabel;
	UPROPERTY() FDateTime SavedAt;

	UPROPERTY() FTransform PlayerTransform = FTransform::Identity;
	UPROPERTY() float Health = 100.f;
	UPROPERTY() float Stamina = 100.f;
	UPROPERTY() float Battery = 100.f;
	UPROPERTY() bool bFlashlightOn = false;
	UPROPERTY() TArray<FDivestanInventoryEntry> Inventory;

	UPROPERTY() EDivestanDifficulty Difficulty = EDivestanDifficulty::Normal;
	UPROPERTY() TMap<FName, bool> Flags;
	UPROPERTY() TMap<FName, int32> Counters;
	UPROPERTY() FString ObjectiveText;
	UPROPERTY() float PlayTimeSeconds = 0.f;
};

UCLASS()
class DIVESTAN_API UDivestanSettingsSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Version = 1;
	UPROPERTY() FDivestanSettings Settings;
};
