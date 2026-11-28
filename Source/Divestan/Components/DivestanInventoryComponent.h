#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DivestanTypes.h"
#include "DivestanInventoryComponent.generated.h"

class UDivestanItemDatabase;

UCLASS(ClassGroup = (Divestan), meta = (BlueprintSpawnableComponent))
class DIVESTAN_API UDivestanInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDivestanInventoryComponent();

	virtual void BeginPlay() override;

	/** Number of distinct item stacks the player can carry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 Capacity = 10;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FDivestanInventoryChanged OnInventoryChanged;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Items")
	int32 AddItem(EDivestanItem Item, int32 Count = 1);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Items")
	int32 RemoveItem(EDivestanItem Item, int32 Count = 1);

	/** Uses a consumable and applies its effect to the owner. */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Items")
	bool UseItem(EDivestanItem Item);

	UFUNCTION(BlueprintPure, Category = "Inventory|Items")
	int32 GetItemCount(EDivestanItem Item) const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Items")
	bool HasItem(EDivestanItem Item, int32 Count = 1) const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Items")
	bool IsFull() const { return Entries.Num() >= Capacity; }

	const TArray<FDivestanInventoryEntry>& GetEntries() const { return Entries; }

	UFUNCTION(BlueprintPure, Category = "Inventory|Items")
	int32 GetUsedSlots() const { return Entries.Num(); }

	/** Used by the save system. */
	void RestoreEntries(const TArray<FDivestanInventoryEntry>& InEntries);
	const TArray<FDivestanInventoryEntry>& GetSaveEntries() const { return Entries; }

private:
	UDivestanItemDatabase* GetDatabase() const;
	FDivestanInventoryEntry* FindEntry(EDivestanItem Item);
	const FDivestanInventoryEntry* FindEntry(EDivestanItem Item) const;

	UPROPERTY()
	TArray<FDivestanInventoryEntry> Entries;
};
