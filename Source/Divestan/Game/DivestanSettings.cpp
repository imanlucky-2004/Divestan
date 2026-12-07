#include "DivestanSettings.h"

#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Divestan.h"

namespace
{
	void SetCVarFloat(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Var->Set(Value, ECVF_SetByGameSetting);
		}
	}

	void SetCVarInt(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Var->Set(Value, ECVF_SetByGameSetting);
		}
	}
}

void UDivestanSettingsLibrary::ApplyGraphicsPreset(EDivestanGraphicsPreset Preset)
{
	UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Settings)
	{
		return;
	}

	// Engine scalability only accepts 0..3, so Cinematic maps to Epic plus extra cvars.
	const int32 Level = FMath::Clamp(static_cast<int32>(Preset), 0, 3);
	Settings->SetViewDistanceQuality(Level);
	Settings->SetAntiAliasingQuality(Level);
	Settings->SetPostProcessingQuality(Level);
	Settings->SetShadowQuality(Level);
	Settings->SetGlobalIlluminationQuality(Level);
	Settings->SetReflectionQuality(Level);
	Settings->SetTextureQuality(Level);
	Settings->SetVisualEffectQuality(Level);
	Settings->SetFoliageQuality(Level);
	Settings->SetShadingQuality(Level);

	// Divestan-specific render budget. Screen percentage is the main lever on
	// laptops with 2 GB of VRAM.
	static const float ScreenPercent[] = { 58.f, 72.f, 85.f, 100.f, 100.f };
	static const float ShadowRes[] = { 512.f, 1024.f, 1536.f, 2048.f, 4096.f };
	static const int32 ShadowCascades[] = { 1, 2, 2, 3, 4 };
	static const int32 VolumetricFog[] = { 0, 0, 0, 1, 1 };
	static const int32 LightShafts[] = { 0, 0, 1, 1, 1 };

	const int32 Index = FMath::Clamp(static_cast<int32>(Preset), 0, 4);
	SetCVarFloat(TEXT("r.ScreenPercentage"), ScreenPercent[Index]);
	SetCVarFloat(TEXT("r.Shadow.MaxResolution"), ShadowRes[Index]);
	SetCVarInt(TEXT("r.Shadow.CSM.MaxCascades"), ShadowCascades[Index]);
	SetCVarInt(TEXT("r.VolumetricFog"), VolumetricFog[Index]);
	SetCVarInt(TEXT("r.LightShafts"), LightShafts[Index]);
	SetCVarInt(TEXT("r.Streaming.PoolSize"), Index <= 1 ? 512 : (Index <= 2 ? 768 : 1024));
	SetCVarInt(TEXT("r.AntiAliasingMethod"), Index == 0 ? 1 : 2); // FXAA on low, TAA above
	// Virtual Shadow Maps stay off on the target laptop GPU (Pascal can stall).
	SetCVarInt(TEXT("r.Shadow.Virtual.Enable"), 0);

	Settings->ApplySettings(false);
	UE_LOG(LogDivestan, Log, TEXT("Graphics preset set to %d"), Index);
}

void UDivestanSettingsLibrary::ApplyAll(const FDivestanSettings& Settings)
{
	if (UGameUserSettings* GUS = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		GUS->SetScreenResolution(FIntPoint(Settings.ResolutionX, Settings.ResolutionY));
		const bool bForceFullscreen = FParse::Param(FCommandLine::Get(), TEXT("fullscreen"));
		GUS->SetFullscreenMode((Settings.bFullscreen || bForceFullscreen) ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
		GUS->SetVSyncEnabled(Settings.bVSync);
		GUS->SetFrameRateLimit(static_cast<float>(FMath::Max(30, Settings.FrameLimit)));
		GUS->ApplyResolutionSettings(false);
	}

	ApplyGraphicsPreset(Settings.Preset);

	if (Settings.FrameLimit > 0)
	{
		SetCVarInt(TEXT("t.MaxFPS"), Settings.FrameLimit);
	}
}

FText UDivestanSettingsLibrary::GetPresetName(EDivestanGraphicsPreset Preset)
{
	switch (Preset)
	{
	case EDivestanGraphicsPreset::Low:       return NSLOCTEXT("DivestanSettings", "Low", "کم");
	case EDivestanGraphicsPreset::Medium:    return NSLOCTEXT("DivestanSettings", "Medium", "متوسط");
	case EDivestanGraphicsPreset::High:      return NSLOCTEXT("DivestanSettings", "High", "زیاد");
	case EDivestanGraphicsPreset::Epic:      return NSLOCTEXT("DivestanSettings", "Epic", "حماسی");
	case EDivestanGraphicsPreset::Cinematic: return NSLOCTEXT("DivestanSettings", "Cinematic", "سینمایی");
	default:                                 return NSLOCTEXT("DivestanSettings", "Unknown", "نامشخص");
	}
}
