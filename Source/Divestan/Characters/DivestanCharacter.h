#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DivestanTypes.h"
#include "DivestanCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UInputAction;
class UInputMappingContext;
class UDivestanHealthComponent;
class UDivestanStaminaComponent;
class UDivestanInventoryComponent;
class UDivestanInteractionComponent;
class UDivestanNoiseComponent;
class UDivestanFlashlightComponent;
class UMaterialInterface;
struct FInputActionValue;

/**
 * The player: close third-person camera, walk/run/crouch/slow-walk, flashlight,
 * interaction and a limited inventory. All input assets are generated in C++.
 */
UCLASS()
class DIVESTAN_API ADivestanCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ADivestanCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PawnClientRestart() override;

	// ---- Components --------------------------------------------------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|Body")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|Body")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|Components")
	TObjectPtr<UDivestanHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|Components")
	TObjectPtr<UDivestanStaminaComponent> StaminaComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|Components")
	TObjectPtr<UDivestanInventoryComponent> InventoryComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|Components")
	TObjectPtr<UDivestanInteractionComponent> InteractionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|Components")
	TObjectPtr<UDivestanNoiseComponent> NoiseComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|Components")
	TObjectPtr<UDivestanFlashlightComponent> FlashlightComponent;

	// ---- Tuning ------------------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Divestan|Movement")
	float WalkSpeed = 195.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Divestan|Movement")
	float RunSpeed = 420.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Divestan|Movement")
	float CrouchSpeed = 115.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Divestan|Movement")
	float SlowWalkSpeed = 85.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Divestan|Movement")
	float LookSensitivity = 1.f;

	// ---- State -------------------------------------------------------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|State")
	bool bSprinting = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|State")
	bool bSlowWalking = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Divestan|State")
	bool bDead = false;

	// ---- Getters -----------------------------------------------------------
	UFUNCTION(BlueprintPure, Category = "Divestan")
	UDivestanHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UFUNCTION(BlueprintPure, Category = "Divestan")
	UDivestanStaminaComponent* GetStaminaComponent() const { return StaminaComponent; }

	UFUNCTION(BlueprintPure, Category = "Divestan")
	UDivestanInventoryComponent* GetInventoryComponent() const { return InventoryComponent; }

	UFUNCTION(BlueprintPure, Category = "Divestan")
	UDivestanInteractionComponent* GetInteractionComponent() const { return InteractionComponent; }

	UFUNCTION(BlueprintPure, Category = "Divestan")
	UDivestanNoiseComponent* GetNoiseComponent() const { return NoiseComponent; }

	UFUNCTION(BlueprintPure, Category = "Divestan")
	UDivestanFlashlightComponent* GetFlashlightComponent() const { return FlashlightComponent; }

	UFUNCTION(BlueprintPure, Category = "Divestan")
	bool IsFlashlightOn() const;

	UFUNCTION(BlueprintCallable, Category = "Divestan")
	void ThrowStone();

	/** Called by the health component. */
	UFUNCTION()
	void HandleDeath(AActor* Killer);

	UFUNCTION(BlueprintPure, Category = "Divestan")
	float GetNoiseLoudness() const;

protected:
	void EnsureMappingContext();
	void MoveInput(const FInputActionValue& Value);
	void LookInput(const FInputActionValue& Value);
	void SprintPressed();
	void SprintReleased();
	void CrouchPressed();
	void SlowWalkPressed();
	void SlowWalkReleased();
	void InteractPressed();
	void FlashlightPressed();
	void InventoryPressed();
	void ThrowPressed();

	void UpdateMovementState(float DeltaSeconds);

	UPROPERTY(EditDefaultsOnly, Category = "Divestan|Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Divestan|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Divestan|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Divestan|Input")
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(EditDefaultsOnly, Category = "Divestan|Input")
	TObjectPtr<UInputAction> CrouchAction;

	UPROPERTY(EditDefaultsOnly, Category = "Divestan|Input")
	TObjectPtr<UInputAction> SlowWalkAction;

	UPROPERTY(EditDefaultsOnly, Category = "Divestan|Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, Category = "Divestan|Input")
	TObjectPtr<UInputAction> FlashlightAction;

	UPROPERTY(EditDefaultsOnly, Category = "Divestan|Input")
	TObjectPtr<UInputAction> InventoryAction;

	UPROPERTY(EditDefaultsOnly, Category = "Divestan|Input")
	TObjectPtr<UInputAction> ThrowAction;

private:
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> RuntimeMaterials;
	bool bMappingBuilt = false;
};
