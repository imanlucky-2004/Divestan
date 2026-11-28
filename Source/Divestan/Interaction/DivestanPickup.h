#pragma once

#include "CoreMinimal.h"
#include "Interaction/DivestanInteractableActor.h"
#include "DivestanTypes.h"
#include "DivestanPickup.generated.h"

class UPointLightComponent;

/** A world item: battery, medicine, key, stone... Restores its collected state. */
UCLASS()
class DIVESTAN_API ADivestanPickup : public ADivestanInteractableActor
{
	GENERATED_BODY()

public:
	ADivestanPickup();

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	EDivestanItem Item = EDivestanItem::Battery;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	int32 Count = 1;

	/** Quest items are never destroyed on pickup. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	bool bKeepInWorld = false;

protected:
	virtual void OnInteract(AActor* Interactor) override;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Glow;

	void ApplyVisuals();
};
