#pragma once

#include "CoreMinimal.h"
#include "Interaction/DivestanInteractableActor.h"
#include "DivestanNote.generated.h"

/** A readable page. The full text is shown in a dedicated RTL panel. */
UCLASS()
class DIVESTAN_API ADivestanNote : public ADivestanInteractableActor
{
	GENERATED_BODY()

public:
	ADivestanNote();

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Note", meta = (MultiLine = true))
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Note", meta = (MultiLine = true))
	FText Body;

	/** Optional objective pushed to the HUD the first time it is read. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Note")
	FText NewObjective;

protected:
	virtual void OnInteract(AActor* Interactor) override;
};
