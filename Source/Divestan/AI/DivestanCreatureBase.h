#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DivestanTypes.h"
#include "DivestanCreatureBase.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UAudioComponent;
class ADivestanCharacter;
class ADivestanAIController;

/**
 * Data-driven monster brain.
 *
 * Implements the ten states of the design document: idle, patrol, hear, inspect,
 * see, chase, search, return, attack and environment reaction (light/noise).
 * The player is never omniscient to the AI: every transition is backed by a
 * sense event.
 */
UCLASS()
class DIVESTAN_API ADivestanCreatureBase : public ACharacter
{
	GENERATED_BODY()

public:
	ADivestanCreatureBase();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// ---- Identity / look ---------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Identity")
	FText CreatureName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Identity")
	FLinearColor BodyColor = FLinearColor(0.035f, 0.03f, 0.03f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Identity")
	FLinearColor EyeColor = FLinearColor(0.9f, 0.16f, 0.05f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Identity")
	float BodyScale = 1.f;

	// ---- Senses ------------------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Senses")
	float SightRadius = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Senses")
	float SightHalfAngle = 55.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Senses")
	float HearingRange = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Senses")
	float HearingSensitivity = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Senses")
	float LoseSightTime = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Senses")
	bool bSensitiveToLight = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Senses")
	float DetectionBuildRate = 1.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Senses")
	float DetectionDecayRate = 0.5f;

	// ---- Movement ----------------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Movement")
	float PatrolSpeed = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Movement")
	float InvestigateSpeed = 205.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Movement")
	float ChaseSpeed = 345.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Movement")
	float SearchTime = 9.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Movement")
	float SearchRadius = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Movement")
	float IdleTime = 3.5f;

	// ---- Combat ------------------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Combat")
	float AttackRange = 230.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Combat")
	float AttackWindup = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Combat")
	float AttackDamage = 32.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Creature|Combat")
	float AttackCooldown = 2.1f;

	// ---- Route / runtime ---------------------------------------------------
	UPROPERTY(BlueprintReadOnly, Category = "Creature|Runtime")
	TArray<FVector> PatrolPoints;

	UPROPERTY(BlueprintReadOnly, Category = "Creature|Runtime")
	ECreatureState State = ECreatureState::Idle;

	UPROPERTY(BlueprintReadOnly, Category = "Creature|Runtime")
	float Detection = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Creature|Visual")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Creature|Visual")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Creature|Visual")
	TObjectPtr<UStaticMeshComponent> LeftArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Creature|Visual")
	TObjectPtr<UStaticMeshComponent> RightArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Creature|Visual")
	TObjectPtr<UPointLightComponent> EyeGlow;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Creature|Audio")
	TObjectPtr<UAudioComponent> BreathAudio;

	// ---- API ---------------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category = "Creature")
	void AddPatrolPoint(const FVector& Point);

	UFUNCTION(BlueprintCallable, Category = "Creature")
	void ApplyDifficulty(EDivestanDifficulty Difficulty);

	/** Called by the AI controller when the hearing sense fires. */
	void OnHeardNoise(const FVector& Location, float Loudness, AActor* Source);

	UFUNCTION(BlueprintPure, Category = "Creature")
	ECreatureState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Creature")
	float GetDetection() const { return Detection; }

	UFUNCTION(BlueprintPure, Category = "Creature")
	bool IsChasing() const { return State == ECreatureState::Chase || State == ECreatureState::Attack; }

	FText GetStateText() const;

protected:
	void TickBrain(float DeltaSeconds);
	bool CanSeePlayer() const;

	void EnterState(ECreatureState NewState, const FVector& Target);
	void MoveToTarget(const FVector& Target);
	void UpdateProceduralAnimation(float DeltaSeconds, float Speed);
	void PlayGrowl(float Volume, float Pitch);
	void StartAttack();
	void PerformAttack();
	void FinishAttack();
	void PickSearchPoint();

	ADivestanCharacter* FindPlayer();
	ADivestanAIController* GetCreatureController() const;

	UPROPERTY()
	TObjectPtr<ADivestanCharacter> Player;

	FVector LastKnownPlayerLocation = FVector::ZeroVector;
	float LastSeenTime = -1000.f;
	float LastHeardTime = -1000.f;
	float StateTimer = 0.f;
	float SearchEndTime = 0.f;
	float NextAttackTime = 0.f;
	float AnimTime = 0.f;
	int32 PatrolIndex = 0;
	bool bAttackPending = false;
	bool bDirectMove = false;
	FVector DirectMoveTarget = FVector::ZeroVector;
	FTimerHandle AttackTimer;

	FVector BodyBaseLocation = FVector::ZeroVector;
	float BaseBodyZ = 0.f;
};
