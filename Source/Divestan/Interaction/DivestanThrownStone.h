#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DivestanThrownStone.generated.h"

class UStaticMeshComponent;
class UProjectileMovementComponent;
class UDivestanNoiseComponent;

/** A thrown stone: physics arc, then a loud one-shot noise event on impact. */
UCLASS()
class DIVESTAN_API ADivestanThrownStone : public AActor
{
	GENERATED_BODY()

public:
	ADivestanThrownStone();

	virtual void BeginPlay() override;

	void Launch(const FVector& Velocity, UDivestanNoiseComponent* InThrowerNoise);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stone")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stone")
	TObjectPtr<UProjectileMovementComponent> Projectile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stone")
	float ImpactLoudness = 2.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stone")
	float ImpactNoiseRange = 3200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stone")
	float LifeSeconds = 12.f;

private:
	UFUNCTION()
	void OnImpact(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	TWeakObjectPtr<UDivestanNoiseComponent> ThrowerNoise;
	TWeakObjectPtr<AActor> Thrower;
	bool bImpacted = false;
};
