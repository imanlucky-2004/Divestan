#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Fonts/SlateFontInfo.h"
#include "DivestanTypes.h"
#include "DivestanSettings.generated.h"

/** Five shipped graphics levels, as required by the design document. */
UENUM(BlueprintType)
enum class EDivestanGraphicsPreset : uint8
{
	Low			UMETA(DisplayName = "کم"),
	Medium		UMETA(DisplayName = "متوسط"),
	High		UMETA(DisplayName = "زیاد"),
	Epic		UMETA(DisplayName = "حماسی"),
	Cinematic	UMETA(DisplayName = "سینمایی")
};

USTRUCT(BlueprintType)
struct FDivestanSettings
{
	GENERATED_BODY()

	UPROPERTY() EDivestanGraphicsPreset Preset = EDivestanGraphicsPreset::Medium;
	UPROPERTY() int32 ResolutionX = 1280;
	UPROPERTY() int32 ResolutionY = 720;
	UPROPERTY() bool bFullscreen = false;
	UPROPERTY() bool bVSync = false;
	UPROPERTY() int32 FrameLimit = 60;
	UPROPERTY() float MouseSensitivity = 1.f;
	UPROPERTY() bool bInvertY = false;
	UPROPERTY() float MasterVolume = 0.9f;
	UPROPERTY() bool bSubtitles = true;
	UPROPERTY() EDivestanDifficulty Difficulty = EDivestanDifficulty::Normal;
};

/** Applies the settings to the engine. Safe to call every time a value changes. */
UCLASS()
class DIVESTAN_API UDivestanSettingsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Divestan|Settings")
	static void ApplyGraphicsPreset(EDivestanGraphicsPreset Preset);

	UFUNCTION(BlueprintCallable, Category = "Divestan|Settings")
	static void ApplyAll(const FDivestanSettings& Settings);

	UFUNCTION(BlueprintPure, Category = "Divestan|Settings")
	static FText GetPresetName(EDivestanGraphicsPreset Preset);
};
