#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DivestanTypes.h"
#include "DivestanFlashlightComponent.generated.h"

class USpotLightComponent;

UCLASS(ClassGroup = (Divestan), meta = (BlueprintSpawnableComponent))
class DIVESTAN_API UDivestanFlashlightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDivestanFlashlightComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight")
	float MaxBattery = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flashlight")
	float Battery = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight")
	float DrainPerSecond = 1.1f;

	/** Below this battery level the beam starts to fail, giving a fair warning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight")
	float FlickerThreshold = 22.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight")
	float BaseIntensity = 16000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Flashlight")
	float BeamRadius = 2400.f;

	UPROPERTY(BlueprintAssignable, Category = "Flashlight")
	FDivestanBatteryChanged OnBatteryChanged;

	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void Toggle();

	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void SetOn(bool bNewOn);

	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void AddBattery(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void RestoreState(bool bInOn, float InBattery);

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	bool IsOn() const { return bOn && Battery > 0.f; }

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	float GetBatteryPercent() const { return MaxBattery > 0.f ? FMath::Clamp(Battery / MaxBattery, 0.f, 1.f) : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Flashlight")
	USpotLightComponent* GetLight() const { return Light; }

private:
	void UpdateLightVisibility();
	void PlayClick();

	UPROPERTY()
	TObjectPtr<USpotLightComponent> Light;

	bool bOn = false;
	float FlickerTime = 0.f;
	float LastClickTime = -10.f;
};
