#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "DivestanInteractable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UDivestanInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Anything the player can focus and use: doors, drawers, pickups, notes,
 * braziers, safe zones. Blueprints can implement it too.
 */
class DIVESTAN_API IDivestanInteractable
{
	GENERATED_BODY()

public:
	/** Text shown in the HUD when focused. Return an empty text to hide the prompt. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FText GetInteractionPrompt(AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool CanInteract(AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void Interact(AActor* Interactor);
};
