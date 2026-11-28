#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DivestanTypes.h"
#include "DivestanNoiseComponent.generated.h"

class UCharacterMovementComponent;

/**
 * Converts player movement into AI-audible noise events.
 *
 * Loudness is derived from speed, stance and floor surface, and reported through
 * the engine hearing sense so any AIController with a hearing config reacts.
 */
UCLASS(ClassGroup = (Divestan), meta = (BlueprintSpawnableComponent))
class DIVESTAN_API UDivestanNoiseComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDivestanNoiseComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Noise")
	float StepInterval = 0.42f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Noise")
	float MinSpeedToMakeNoise = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Noise")
	float HearingRange = 2200.f;

	/** 0 = silent, 1 = normal, >1 = deliberately loud. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Noise")
	float LastLoudness = 0.f;

	UPROPERTY(BlueprintAssignable, Category = "Noise")
	FDivestanPromptChanged OnStealthChanged;

	/** Crouch / slow-walk modifier pushed by the character. */
	UFUNCTION(BlueprintCallable, Category = "Noise")
	void SetStealthMultiplier(float InMultiplier) { StealthMultiplier = FMath::Clamp(InMultiplier, 0.f, 1.f); }

	/** Extra loud one-shot noise (thrown stone, breaking object, ...). */
	UFUNCTION(BlueprintCallable, Category = "Noise")
	void EmitNoise(float Loudness, FVector Location, float Range, FName Tag = TEXT("Distraction"));

	UFUNCTION(BlueprintPure, Category = "Noise")
	float GetSurfaceNoiseMultiplier() const { return SurfaceMultiplier; }

private:
	void UpdateSurface();
	float ComputeMovementLoudness(float Speed, bool bCrouching) const;
	void PlayFootstep(float Loudness);

	UPROPERTY()
	TObjectPtr<UCharacterMovementComponent> Movement;

	FName CurrentSurface = TEXT("Mud");
	float SurfaceMultiplier = 1.f;
	float StealthMultiplier = 1.f;
	float Accumulator = 0.f;
	float LastStepSoundTime = -10.f;
};
