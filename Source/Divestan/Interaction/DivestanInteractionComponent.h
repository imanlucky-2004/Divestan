#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DivestanTypes.h"
#include "DivestanInteractionComponent.generated.h"

/**
 * Camera-based focus + interaction. Traces on a timer, caches the focused
 * interactable and broadcasts prompt changes to the HUD.
 */
UCLASS(ClassGroup = (Divestan), meta = (BlueprintSpawnableComponent))
class DIVESTAN_API UDivestanInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDivestanInteractionComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	float TraceDistance = 320.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	float TraceRadius = 8.f;

	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FDivestanPromptChanged OnPromptChanged;

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void Interact();

	UFUNCTION(BlueprintPure, Category = "Interaction")
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

private:
	void RefreshFocus();

	TWeakObjectPtr<AActor> FocusedActor;
	float TraceAccumulator = 0.f;
};
