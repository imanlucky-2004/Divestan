#pragma once

#include "CoreMinimal.h"
#include "Interaction/DivestanInteractableActor.h"
#include "DivestanBrazier.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class ADivestanPuzzleController;

/** An oil brazier. The shrine gate opens only when they are lit in the right order. */
UCLASS()
class DIVESTAN_API ADivestanBrazier : public ADivestanInteractableActor
{
	GENERATED_BODY()

public:
	ADivestanBrazier();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Brazier")
	int32 OrderIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Brazier")
	TObjectPtr<ADivestanPuzzleController> Puzzle;

	UPROPERTY(BlueprintReadOnly, Category = "Brazier")
	TObjectPtr<UPointLightComponent> FireLight;

	UPROPERTY(BlueprintReadOnly, Category = "Brazier")
	TObjectPtr<UStaticMeshComponent> Flame;

	UFUNCTION(BlueprintCallable, Category = "Brazier")
	void LightUp(bool bNotifyPuzzle);

	UFUNCTION(BlueprintCallable, Category = "Brazier")
	void Extinguish();

	UFUNCTION(BlueprintPure, Category = "Brazier")
	bool IsLit() const { return bLit; }

protected:
	virtual void OnInteract(AActor* Interactor) override;

private:
	bool bLit = false;
	float FlickerTime = 0.f;
};
