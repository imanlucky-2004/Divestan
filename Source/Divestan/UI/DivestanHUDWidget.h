#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DivestanHUDWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UBorder;
class ADivestanCharacter;

/** Minimal, readable survival HUD with Persian/RTL text. */
UCLASS()
class DIVESTAN_API UDivestanHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	void ShowSubtitle(const FText& Text, float Duration);
	void SetObjective(const FText& Text);
	void FlashDamage(float Amount);

protected:
	UPROPERTY() TObjectPtr<UProgressBar> HealthBar;
	UPROPERTY() TObjectPtr<UProgressBar> StaminaBar;
	UPROPERTY() TObjectPtr<UTextBlock> HealthText;
	UPROPERTY() TObjectPtr<UTextBlock> BatteryText;
	UPROPERTY() TObjectPtr<UTextBlock> PromptText;
	UPROPERTY() TObjectPtr<UTextBlock> ObjectiveText;
	UPROPERTY() TObjectPtr<UTextBlock> SubtitleText;
	UPROPERTY() TObjectPtr<UTextBlock> HintText;
	UPROPERTY() TObjectPtr<UBorder> SubtitlePanel;
	UPROPERTY() TObjectPtr<UBorder> PromptPanel;
	UPROPERTY() TObjectPtr<UBorder> DamageVignette;

private:
	float SubtitleTimer = 0.f;
	float DamageAlpha = 0.f;
	float LastHealth = -1.f;
	TWeakObjectPtr<ADivestanCharacter> CachedCharacter;
};
