#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DivestanTriggers.generated.h"

class UBoxComponent;
class UPointLightComponent;

/** A warm, safe corner: autosaves, heals a little and steadies the heartbeat. */
UCLASS()
class DIVESTAN_API ADivestanSafeZone : public AActor
{
	GENERATED_BODY()

public:
	ADivestanSafeZone();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SafeZone")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SafeZone")
	TObjectPtr<UPointLightComponent> Lantern;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SafeZone")
	FText ZoneName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SafeZone")
	float HealAmount = 25.f;

protected:
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	float LastSaveTime = -100.f;
	float FlickerTime = 0.f;
	bool bPlayerInside = false;
};

/** One-shot narrative trigger: pushes a new objective and a subtitle. */
UCLASS()
class DIVESTAN_API ADivestanObjectiveTrigger : public AActor
{
	GENERATED_BODY()

public:
	ADivestanObjectiveTrigger();

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trigger")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger", meta = (MultiLine = true))
	FText Objective;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger", meta = (MultiLine = true))
	FText Message;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger")
	bool bOneShot = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trigger")
	FName FlagKey;

protected:
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
