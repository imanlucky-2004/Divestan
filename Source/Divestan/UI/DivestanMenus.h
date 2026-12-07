#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DivestanSettings.h"
#include "DivestanMenus.generated.h"

class UTextBlock;
class UVerticalBox;

UCLASS()
class DIVESTAN_API UDivestanPauseWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;

	UFUNCTION() void OnResume();
	UFUNCTION() void OnSave();
	UFUNCTION() void OnSettings();
	UFUNCTION() void OnLoadCheckpoint();
	UFUNCTION() void OnQuit();

protected:
	UPROPERTY() TObjectPtr<UTextBlock> StatusText;
	UPROPERTY() TObjectPtr<UVerticalBox> ButtonBox;
};

UCLASS()
class DIVESTAN_API UDivestanInventoryWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;

	UFUNCTION() void OnUseMedicine();
	UFUNCTION() void OnUseBattery();
	UFUNCTION() void OnClose();

protected:
	void Rebuild();
	UPROPERTY() TObjectPtr<UVerticalBox> ItemBox;
	UPROPERTY() TObjectPtr<UTextBlock> CapacityText;
	UPROPERTY() TObjectPtr<UTextBlock> EmptyText;
};

UCLASS()
class DIVESTAN_API UDivestanNoteWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;

	void SetContent(const FText& InTitle, const FText& InBody);

	UFUNCTION() void OnClose();

protected:
	UPROPERTY() TObjectPtr<UTextBlock> TitleText;
	UPROPERTY() TObjectPtr<UTextBlock> BodyText;
	FText PendingTitle;
	FText PendingBody;
};

UCLASS()
class DIVESTAN_API UDivestanDeathWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;

	void SetCause(const FText& InCause);

	UFUNCTION() void OnRetry();
	UFUNCTION() void OnLoadLastSave();
	UFUNCTION() void OnSettings();
	UFUNCTION() void OnQuit();

protected:
	UPROPERTY() TObjectPtr<UTextBlock> CauseText;
	FText PendingCause;
};

UCLASS()
class DIVESTAN_API UDivestanMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;

	UFUNCTION() void OnNewGame();
	UFUNCTION() void OnContinue();
	UFUNCTION() void OnSettings();
	UFUNCTION() void OnQuit();

protected:
	UPROPERTY() TObjectPtr<UTextBlock> ContinueHint;
};

UCLASS()
class DIVESTAN_API UDivestanSettingsWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;

	UFUNCTION() void OnClose();

	UFUNCTION() void OnPresetNext();
	UFUNCTION() void OnPresetPrev();
	UFUNCTION() void OnResolutionNext();
	UFUNCTION() void OnResolutionPrev();
	UFUNCTION() void OnDifficultyNext();
	UFUNCTION() void OnSubtitleToggle();
	UFUNCTION() void OnInvertToggle();
	UFUNCTION() void OnSensitivityDown();
	UFUNCTION() void OnSensitivityUp();
	UFUNCTION() void OnVolumeDown();
	UFUNCTION() void OnVolumeUp();
	UFUNCTION() void OnVSyncToggle();
	UFUNCTION() void OnFrameLimitNext();

protected:
	void RefreshLabels();
	void Store();
	FText EnabledText(bool bEnabled) const;

	UPROPERTY() TObjectPtr<UTextBlock> PresetValue;
	UPROPERTY() TObjectPtr<UTextBlock> ResolutionValue;
	UPROPERTY() TObjectPtr<UTextBlock> DifficultyValue;
	UPROPERTY() TObjectPtr<UTextBlock> SubtitleValue;
	UPROPERTY() TObjectPtr<UTextBlock> InvertValue;
	UPROPERTY() TObjectPtr<UTextBlock> SensitivityValue;
	UPROPERTY() TObjectPtr<UTextBlock> VolumeValue;
	UPROPERTY() TObjectPtr<UTextBlock> VSyncValue;
	UPROPERTY() TObjectPtr<UTextBlock> FrameLimitValue;

	FDivestanSettings Working;
};
