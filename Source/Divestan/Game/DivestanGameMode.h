#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DivestanGameMode.generated.h"

class ADivestanWorldBuilder;

/** Single-player flow: procedural world, checkpoints, difficulty, objectives. */
UCLASS()
class DIVESTAN_API ADivestanGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADivestanGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	UFUNCTION(BlueprintPure, Category = "Divestan")
	bool ShouldShowMainMenu() const;

	UFUNCTION(BlueprintCallable, Category = "Divestan")
	void SetObjective(const FText& NewObjective);

	UFUNCTION(BlueprintPure, Category = "Divestan")
	FText GetObjective() const { return CurrentObjective; }

	UFUNCTION(BlueprintCallable, Category = "Divestan")
	void RequestCheckpoint(const FString& Label);

	UFUNCTION(BlueprintCallable, Category = "Divestan")
	void StartNewGameSequence();

	UFUNCTION()
	void HandleSaveNotice(FText Message);

protected:
	void ApplyLoadedStateDeferred();
	void ShowIntro();

	UPROPERTY()
	TObjectPtr<ADivestanWorldBuilder> WorldBuilder;

	UPROPERTY()
	FText CurrentObjective;

	FTimerHandle ApplyStateTimer;
	float PendingPlayTime = 0.f;
	float StatsAccumulator = 0.f;
	int32 StatsFrames = 0;
	float StatsWorstFrameMs = 0.f;
	bool bIntroShown = false;
};
