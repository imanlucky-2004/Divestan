#include "DivestanInventoryComponent.h"

#include "DivestanItemDatabase.h"
#include "DivestanHealthComponent.h"
#include "DivestanFlashlightComponent.h"
#include "Divestan.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Actor.h"

UDivestanInventoryComponent::UDivestanInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDivestanInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	OnInventoryChanged.Broadcast();
}

UDivestanItemDatabase* UDivestanInventoryComponent::GetDatabase() const
{
	if (const UWorld* World = GetWorld())
	{
		if (UGameInstance* GI = World->GetGameInstance())
		{
			return GI->GetSubsystem<UDivestanItemDatabase>();
		}
	}
	return nullptr;
}

FDivestanInventoryEntry* UDivestanInventoryComponent::FindEntry(EDivestanItem Item)
{
	return Entries.FindByPredicate([Item](const FDivestanInventoryEntry& E) { return E.Item == Item; });
}

const FDivestanInventoryEntry* UDivestanInventoryComponent::FindEntry(EDivestanItem Item) const
{
	return Entries.FindByPredicate([Item](const FDivestanInventoryEntry& E) { return E.Item == Item; });
}

int32 UDivestanInventoryComponent::AddItem(EDivestanItem Item, int32 Count)
{
	if (Item == EDivestanItem::None || Count <= 0)
	{
		return 0;
	}

	const UDivestanItemDatabase* DB = GetDatabase();
	const int32 MaxStack = DB ? FMath::Max(1, DB->GetDefinition(Item).MaxStack) : 99;

	FDivestanInventoryEntry* Existing = FindEntry(Item);
	if (Existing)
	{
		const int32 Space = MaxStack - Existing->Count;
		const int32 Added = FMath::Clamp(Count, 0, Space);
		Existing->Count += Added;
		if (Added > 0)
		{
			OnInventoryChanged.Broadcast();
		}
		return Added;
	}

	if (IsFull())
	{
		return 0;
	}

	FDivestanInventoryEntry NewEntry;
	NewEntry.Item = Item;
	NewEntry.Count = FMath::Clamp(Count, 0, MaxStack);
	if (NewEntry.Count <= 0)
	{
		return 0;
	}
	Entries.Add(NewEntry);
	OnInventoryChanged.Broadcast();
	return NewEntry.Count;
}

int32 UDivestanInventoryComponent::RemoveItem(EDivestanItem Item, int32 Count)
{
	if (Count <= 0)
	{
		return 0;
	}

	FDivestanInventoryEntry* Existing = FindEntry(Item);
	if (!Existing)
	{
		return 0;
	}

	const int32 Removed = FMath::Min(Count, Existing->Count);
	Existing->Count -= Removed;
	if (Existing->Count <= 0)
	{
		Entries.RemoveAll([Item](const FDivestanInventoryEntry& E) { return E.Item == Item; });
	}
	OnInventoryChanged.Broadcast();
	return Removed;
}

bool UDivestanInventoryComponent::UseItem(EDivestanItem Item)
{
	if (GetItemCount(Item) <= 0)
	{
		return false;
	}

	AActor* Owner = GetOwner();
	switch (Item)
	{
	case EDivestanItem::Medicine:
	{
		if (UDivestanHealthComponent* Health = Owner ? Owner->FindComponentByClass<UDivestanHealthComponent>() : nullptr)
		{
			Health->Heal(35.f);
			RemoveItem(Item, 1);
			return true;
		}
		return false;
	}
	case EDivestanItem::Battery:
	{
		if (UDivestanFlashlightComponent* Flashlight = Owner ? Owner->FindComponentByClass<UDivestanFlashlightComponent>() : nullptr)
		{
			Flashlight->AddBattery(40.f);
			RemoveItem(Item, 1);
			return true;
		}
		return false;
	}
	default:
		return false;
	}
}

int32 UDivestanInventoryComponent::GetItemCount(EDivestanItem Item) const
{
	const FDivestanInventoryEntry* Entry = FindEntry(Item);
	return Entry ? Entry->Count : 0;
}

bool UDivestanInventoryComponent::HasItem(EDivestanItem Item, int32 Count) const
{
	return GetItemCount(Item) >= Count;
}

void UDivestanInventoryComponent::RestoreEntries(const TArray<FDivestanInventoryEntry>& InEntries)
{
	Entries = InEntries;
	OnInventoryChanged.Broadcast();
}
