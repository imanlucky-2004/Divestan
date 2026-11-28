#include "DivestanPickup.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DivestanAssets.h"
#include "DivestanInventoryComponent.h"
#include "DivestanItemDatabase.h"
#include "DivestanSaveSubsystem.h"
#include "DivestanPlayerController.h"
#include "Divestan.h"
#include "Kismet/GameplayStatics.h"

ADivestanPickup::ADivestanPickup()
{
	PromptText = NSLOCTEXT("DivestanPickup", "Pickup", "برداشتن");
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void ADivestanPickup::BeginPlay()
{
	Super::BeginPlay();
	ApplyVisuals();

	if (const UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		if (!bKeepInWorld && Save->GetFlag(FName(*(TEXT("Picked_") + GetFName().ToString()))))
		{
			Destroy();
			return;
		}
	}

	const UDivestanItemDatabase* DB = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanItemDatabase>() : nullptr;
	if (DB)
	{
		PromptText = FText::FromString(TEXT("برداشتن ") + DB->GetDisplayName(Item).ToString());
	}
}

void ADivestanPickup::ApplyVisuals()
{
	const UDivestanItemDatabase* DB = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanItemDatabase>() : nullptr;
	const FLinearColor Color = DB ? DB->GetColor(Item) : FLinearColor(0.8f, 0.7f, 0.4f, 1.f);

	if (UMaterialInstanceDynamic* Mat = UDivestanAssets::MakeTintedMaterial(this, Color, 0.55f, Item == EDivestanItem::Battery ? 0.4f : 0.f))
	{
		Mesh->SetMaterial(0, Mat);
	}

	switch (Item)
	{
	case EDivestanItem::Battery:
		Mesh->SetStaticMesh(UDivestanAssets::Cylinder());
		Mesh->SetRelativeScale3D(FVector(0.09f, 0.09f, 0.2f));
		break;
	case EDivestanItem::Medicine:
		Mesh->SetStaticMesh(UDivestanAssets::Sphere());
		Mesh->SetRelativeScale3D(FVector(0.12f));
		break;
	case EDivestanItem::KeyVillage:
	case EDivestanItem::KeyCrypt:
		Mesh->SetStaticMesh(UDivestanAssets::Cube());
		Mesh->SetRelativeScale3D(FVector(0.16f, 0.05f, 0.02f));
		break;
	case EDivestanItem::Stone:
		Mesh->SetStaticMesh(UDivestanAssets::Sphere());
		Mesh->SetRelativeScale3D(FVector(0.11f));
		break;
	case EDivestanItem::Note:
		Mesh->SetStaticMesh(UDivestanAssets::Cube());
		Mesh->SetRelativeScale3D(FVector(0.2f, 0.14f, 0.01f));
		break;
	default:
		Mesh->SetStaticMesh(UDivestanAssets::Cube());
		Mesh->SetRelativeScale3D(FVector(0.14f));
		break;
	}

	Glow = NewObject<UPointLightComponent>(this, TEXT("Glow"));
	Glow->SetMobility(EComponentMobility::Movable);
	Glow->AttachToComponent(Mesh, FAttachmentTransformRules::KeepRelativeTransform);
	Glow->SetRelativeLocation(FVector(0.f, 0.f, 25.f));
	Glow->SetIntensity(28.f);
	Glow->SetAttenuationRadius(140.f);
	Glow->SetLightColor(Color);
	Glow->SetCastShadows(false);
	Glow->RegisterComponent();
}

void ADivestanPickup::OnInteract(AActor* Interactor)
{
	if (!Interactor)
	{
		return;
	}

	UDivestanInventoryComponent* Inventory = Interactor->FindComponentByClass<UDivestanInventoryComponent>();
	if (!Inventory)
	{
		return;
	}

	const int32 Added = Inventory->AddItem(Item, Count);
	if (Added <= 0)
	{
		ShowSubtitle(NSLOCTEXT("DivestanPickup", "Full", "جایی برای این نیست. کیف کوچک‌تر از طمع است."));
		return;
	}

	const UDivestanItemDatabase* DB = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanItemDatabase>() : nullptr;
	const FText Name = DB ? DB->GetDisplayName(Item) : FText::FromString(TEXT("آیتم"));
	ShowSubtitle(FText::FromString(TEXT("برداشتی: ") + Name.ToString()));

	PlayLocalSound(UDivestanAssets::Impact(), 0.5f, 1.25f);

	if (!bKeepInWorld)
	{
		if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
		{
			Save->SetFlag(FName(*(TEXT("Picked_") + GetFName().ToString())), true);
		}
		Destroy();
	}
}
