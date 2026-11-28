#pragma once

#include "CoreMinimal.h"
#include "Interaction/DivestanInteractableActor.h"
#include "DivestanTypes.h"
#include "DivestanDoor.generated.h"

class USceneComponent;

/** Hinged door with optional key lock. Open state is persisted by flag. */
UCLASS()
class DIVESTAN_API ADivestanDoor : public ADivestanInteractableActor
{
	GENERATED_BODY()

public:
	ADivestanDoor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<USceneComponent> Hinge;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	bool bLocked = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	EDivestanItem RequiredKey = EDivestanItem::KeyVillage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	bool bConsumeKey = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float DoorWidth = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float OpenAngle = -100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	FText LockedText;

	UFUNCTION(BlueprintCallable, Category = "Door")
	void SetOpen(bool bNewOpen, bool bInstant = false);

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsOpen() const { return bOpen; }

protected:
	virtual void OnInteract(AActor* Interactor) override;

private:
	bool bOpen = false;
	float CurrentAngle = 0.f;
	float TargetAngle = 0.f;
	FRotator ClosedRotation = FRotator::ZeroRotator;
};
