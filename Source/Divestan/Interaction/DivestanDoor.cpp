#include "DivestanDoor.h"

#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "DivestanAssets.h"
#include "DivestanInventoryComponent.h"
#include "DivestanItemDatabase.h"
#include "DivestanSaveSubsystem.h"
#include "DivestanPlayerController.h"
#include "Divestan.h"
#include "Kismet/GameplayStatics.h"

ADivestanDoor::ADivestanDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	SetRootComponent(Hinge);

	Mesh->SetupAttachment(Hinge);
	Mesh->SetRelativeLocation(FVector(0.f, DoorWidth * 0.5f, 115.f));
	Mesh->SetRelativeScale3D(FVector(0.09f, DoorWidth / 100.f, 2.3f));
	Mesh->SetStaticMesh(UDivestanAssets::Cube());

	PromptText = NSLOCTEXT("DivestanDoor", "Open", "باز کردن");
	LockedText = NSLOCTEXT("DivestanDoor", "Locked", "قفل است. کلیدی می‌خواهد.");
}

void ADivestanDoor::BeginPlay()
{
	Super::BeginPlay();

	ClosedRotation = GetActorRotation();

	Mesh->SetRelativeLocation(FVector(0.f, DoorWidth * 0.5f, 115.f));
	Mesh->SetRelativeScale3D(FVector(0.09f, DoorWidth / 100.f, 2.3f));

	if (UMaterialInstanceDynamic* Mat = UDivestanAssets::MakeTintedMaterial(this, FLinearColor(0.10f, 0.075f, 0.05f), 0.9f))
	{
		Mesh->SetMaterial(0, Mat);
	}

	if (const UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		if (Save->GetFlag(FName(*(TEXT("Door_") + GetFName().ToString() + TEXT("_Open")))))
		{
			bLocked = false;
			SetOpen(true, true);
		}
	}
}

FText ADivestanDoor::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
	if (!bEnabled)
	{
		return FText::GetEmpty();
	}
	if (bLocked)
	{
		return NSLOCTEXT("DivestanDoor", "TryOpen", "باز کردن (قفل است)");
	}
	return bOpen ? NSLOCTEXT("DivestanDoor", "Close", "بستن") : NSLOCTEXT("DivestanDoor", "Open", "باز کردن");
}

void ADivestanDoor::OnInteract(AActor* Interactor)
{
	if (!Interactor)
	{
		return;
	}

	if (bLocked)
	{
		UDivestanInventoryComponent* Inventory = Interactor->FindComponentByClass<UDivestanInventoryComponent>();
		if (!Inventory || !Inventory->HasItem(RequiredKey))
		{
			ShowSubtitle(LockedText, 3.f);
			PlayLocalSound(UDivestanAssets::Impact(), 0.8f, 0.55f);
			return;
		}

		bLocked = false;
		if (bConsumeKey)
		{
			Inventory->RemoveItem(RequiredKey, 1);
		}

		const UDivestanItemDatabase* DB = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanItemDatabase>() : nullptr;
		ShowSubtitle(DB
			? FText::FromString(TEXT("قفل با ") + DB->GetDisplayName(RequiredKey).ToString() + TEXT(" باز شد."))
			: NSLOCTEXT("DivestanDoor", "Unlocked", "قفل باز شد."));
		PlayLocalSound(UDivestanAssets::Impact(), 0.7f, 1.3f);

		if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
		{
			Save->SetFlag(FName(*(TEXT("DoorUnlocked_") + GetFName().ToString())), true);
		}
	}

	SetOpen(!bOpen);
}

void ADivestanDoor::SetOpen(bool bNewOpen, bool bInstant)
{
	bOpen = bNewOpen;
	TargetAngle = bOpen ? OpenAngle : 0.f;
	SetActorTickEnabled(!bInstant);

	if (bInstant)
	{
		CurrentAngle = TargetAngle;
		SetActorRotation(ClosedRotation + FRotator(0.f, CurrentAngle, 0.f));
	}

	if (bOpen)
	{
		if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
		{
			Save->SetFlag(FName(*(TEXT("Door_") + GetFName().ToString() + TEXT("_Open"))), true);
		}
		PlayLocalSound(UDivestanAssets::Impact(), 0.5f, 0.45f);
	}
}

void ADivestanDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	CurrentAngle = FMath::FInterpTo(CurrentAngle, TargetAngle, DeltaSeconds, 4.5f);
	SetActorRotation(ClosedRotation + FRotator(0.f, CurrentAngle, 0.f));

	if (FMath::IsNearlyEqual(CurrentAngle, TargetAngle, 0.15f))
	{
		CurrentAngle = TargetAngle;
		SetActorRotation(ClosedRotation + FRotator(0.f, CurrentAngle, 0.f));
		SetActorTickEnabled(false);
	}
}
