// Shared enums, structs and delegates for Divestan.
#pragma once

#include "CoreMinimal.h"
#include "DivestanTypes.generated.h"

class AActor;

/** Every pickup / quest item the vertical slice knows about. */
UENUM(BlueprintType)
enum class EDivestanItem : uint8
{
	None		UMETA(DisplayName = "هیچ"),
	Battery		UMETA(DisplayName = "باتری چراغ‌قوه"),
	Medicine	UMETA(DisplayName = "شربت درمان"),
	Lockpick	UMETA(DisplayName = "ابزار قفل"),
	KeyVillage	UMETA(DisplayName = "کلید خانهٔ بزرگ"),
	KeyCrypt	UMETA(DisplayName = "کلید دخمه"),
	Stone		UMETA(DisplayName = "سنگ پرتابی"),
	OilFlask	UMETA(DisplayName = "کوزهٔ روغن"),
	Note		UMETA(DisplayName = "یادداشت")
};

UENUM(BlueprintType)
enum class EDivestanDifficulty : uint8
{
	Story		UMETA(DisplayName = "داستان"),
	Normal		UMETA(DisplayName = "معمولی"),
	Nightmare	UMETA(DisplayName = "کابوس")
};

/** Brain states of a creature. Mirrors the design document (section 9). */
UENUM(BlueprintType)
enum class ECreatureState : uint8
{
	Idle			UMETA(DisplayName = "انتظار"),
	Patrol			UMETA(DisplayName = "گشت‌زنی"),
	Investigate		UMETA(DisplayName = "بررسی صدا"),
	Chase			UMETA(DisplayName = "تعقیب"),
	Search			UMETA(DisplayName = "جست‌وجو"),
	Attack			UMETA(DisplayName = "حمله"),
	Return			UMETA(DisplayName = "بازگشت")
};

/** Static description of an item. Populated by UDivestanItemDatabase. */
USTRUCT(BlueprintType)
struct FDivestanItemDef
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Item")
	EDivestanItem Item = EDivestanItem::None;

	UPROPERTY(BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Item")
	FText Description;

	UPROPERTY(BlueprintReadOnly, Category = "Item")
	int32 MaxStack = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Item")
	bool bConsumable = false;

	UPROPERTY(BlueprintReadOnly, Category = "Item")
	FLinearColor Color = FLinearColor(0.68f, 0.62f, 0.48f, 1.f);
};

USTRUCT(BlueprintType)
struct FDivestanInventoryEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	EDivestanItem Item = EDivestanItem::None;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 Count = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDivestanHealthChanged, float, Current, float, Max);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDivestanDied, AActor*, Killer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDivestanStaminaChanged, float, Current, float, Max);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDivestanInventoryChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDivestanBatteryChanged, float, Current, float, Max);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDivestanPromptChanged, FText, Prompt);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDivestanSubtitleEvent, FText, Text);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDivestanObjectiveEvent, FText, Objective);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDivestanCreatureStateEvent, ECreatureState, State, float, Distance);
