// Item definitions live in code so the project never depends on a DataTable
// asset to boot. A DataTable can override them later.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DivestanTypes.h"
#include "DivestanItemDatabase.generated.h"

UCLASS()
class DIVESTAN_API UDivestanItemDatabase : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "Divestan|Items")
	FDivestanItemDef GetDefinition(EDivestanItem Item) const;

	UFUNCTION(BlueprintPure, Category = "Divestan|Items")
	FText GetDisplayName(EDivestanItem Item) const;

	UFUNCTION(BlueprintPure, Category = "Divestan|Items")
	FLinearColor GetColor(EDivestanItem Item) const;

private:
	UPROPERTY()
	TArray<FDivestanItemDef> Definitions;
};
