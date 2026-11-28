#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DivestanInteractable.h"
#include "DivestanInteractableActor.generated.h"

class UStaticMeshComponent;

/** Shared implementation for every usable prop in the village. */
UCLASS(Abstract)
class DIVESTAN_API ADivestanInteractableActor : public AActor, public IDivestanInteractable
{
	GENERATED_BODY()

public:
	ADivestanInteractableActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FText PromptText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FText DeniedText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bEnabled = true;

	// ---- IDivestanInteractable ---------------------------------------------
	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	/** Blueprint hook for level-specific reactions. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Interaction")
	void BP_OnInteract(AActor* Interactor);

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void ShowSubtitle(const FText& Text, float Duration = 4.f) const;

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void PlayLocalSound(class USoundBase* Sound, float Volume = 1.f, float Pitch = 1.f) const;

protected:
	virtual void OnInteract(AActor* Interactor);
	virtual void BeginPlay() override;
};
