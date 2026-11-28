#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DivestanPuzzleController.generated.h"

class ADivestanBrazier;
class ADivestanDoor;

/** Three-brazier order puzzle guarding the crypt gate. */
UCLASS()
class DIVESTAN_API ADivestanPuzzleController : public AActor
{
	GENERATED_BODY()

public:
	ADivestanPuzzleController();

	virtual void BeginPlay() override;

	/** Brazier order indices, e.g. {2,0,1} = middle, left, right. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	TArray<int32> CorrectOrder;

	UPROPERTY(BlueprintReadWrite, Category = "Puzzle")
	TObjectPtr<ADivestanDoor> RewardDoor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	FText SolvedText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	FText ResetText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	FText SolvedObjective;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	FName ProgressKey = TEXT("Brazier_Step");

	UFUNCTION(BlueprintCallable, Category = "Puzzle")
	void RegisterBrazier(ADivestanBrazier* Brazier);

	UFUNCTION(BlueprintCallable, Category = "Puzzle")
	void NotifyLit(ADivestanBrazier* Brazier);

	/** Re-applies saved progress after the procedural level is built. */
	UFUNCTION(BlueprintCallable, Category = "Puzzle")
	void RestoreState();

	UFUNCTION(BlueprintCallable, Category = "Puzzle")
	void ResetPuzzle(bool bShowMessage = true);

	UFUNCTION(BlueprintPure, Category = "Puzzle")
	bool IsSolved() const { return bSolved; }

	UFUNCTION(BlueprintPure, Category = "Puzzle")
	int32 GetStep() const { return Step; }

private:
	void Solve();

	UPROPERTY()
	TArray<TObjectPtr<ADivestanBrazier>> Braziers;

	int32 Step = 0;
	bool bSolved = false;
};
