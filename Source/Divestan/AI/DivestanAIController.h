#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "DivestanAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Hearing;
class ADivestanCreatureBase;

/** Perception + navigation wrapper for the creature. */
UCLASS()
class DIVESTAN_API ADivestanAIController : public AAIController
{
	GENERATED_BODY()

public:
	ADivestanAIController();

	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	void ConfigureHearing(float Range, float LoseSightAge);

	UFUNCTION()
	void HandlePerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UAIPerceptionComponent> Perception;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	TWeakObjectPtr<ADivestanCreatureBase> Creature;
};
