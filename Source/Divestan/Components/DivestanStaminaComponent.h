#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DivestanTypes.h"
#include "DivestanStaminaComponent.generated.h"

UCLASS(ClassGroup = (Divestan), meta = (BlueprintSpawnableComponent))
class DIVESTAN_API UDivestanStaminaComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDivestanStaminaComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float MaxStamina = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stamina")
	float CurrentStamina = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float SpringDrainPerSecond = 17.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float RegenPerSecond = 11.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float RegenDelay = 1.35f;

	/** Below this value the player cannot start a sprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float ExhaustedThreshold = 8.f;

	UPROPERTY(BlueprintAssignable, Category = "Stamina")
	FDivestanStaminaChanged OnStaminaChanged;

	UFUNCTION(BlueprintCallable, Category = "Stamina")
	void Drain(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Stamina")
	bool TryConsume(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Stamina")
	void Restore(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Stamina")
	void RestoreState(float InStamina);

	UFUNCTION(BlueprintPure, Category = "Stamina")
	float GetStaminaPercent() const { return MaxStamina > 0.f ? FMath::Clamp(CurrentStamina / MaxStamina, 0.f, 1.f) : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Stamina")
	bool IsExhausted() const { return CurrentStamina <= ExhaustedThreshold; }

	/** True while the owner is intentionally draining (stops regen). */
	UFUNCTION(BlueprintCallable, Category = "Stamina")
	void SetDraining(bool bNewDraining) { bDraining = bNewDraining; if (bDraining) { LastDrainTime = NowSeconds(); } }

private:
	float NowSeconds() const;
	float LastDrainTime = -1000.f;
	bool bDraining = false;
};
