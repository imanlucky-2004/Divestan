#include "DivestanBrazier.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DivestanPuzzleController.h"
#include "DivestanAssets.h"
#include "DivestanSaveSubsystem.h"
#include "Divestan.h"

ADivestanBrazier::ADivestanBrazier()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	PromptText = NSLOCTEXT("DivestanBrazier", "Light", "افروختن آتشدان");
}

void ADivestanBrazier::BeginPlay()
{
	Super::BeginPlay();

	Mesh->SetStaticMesh(UDivestanAssets::Cylinder());
	Mesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 0.55f));
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, 27.f));

	if (UMaterialInstanceDynamic* Mat = UDivestanAssets::MakeTintedMaterial(this, FLinearColor(0.16f, 0.13f, 0.10f), 0.85f, 0.5f))
	{
		Mesh->SetMaterial(0, Mat);
	}

	Flame = NewObject<UStaticMeshComponent>(this, TEXT("Flame"));
	Flame->SetupAttachment(Mesh);
	Flame->SetMobility(EComponentMobility::Movable);
	Flame->SetStaticMesh(UDivestanAssets::Cone());
	Flame->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	Flame->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.45f));
	Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Flame->SetCastShadow(false);
	Flame->RegisterComponent();

	if (UMaterialInstanceDynamic* FlameMat = UDivestanAssets::MakeTintedMaterial(this, FLinearColor(1.f, 0.4f, 0.08f), 0.4f))
	{
		FlameMat->SetVectorParameterValue(TEXT("Emissive"), FLinearColor(1.f, 0.42f, 0.08f) * 8.f);
		Flame->SetMaterial(0, FlameMat);
	}

	FireLight = NewObject<UPointLightComponent>(this, TEXT("FireLight"));
	FireLight->SetupAttachment(Mesh);
	FireLight->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	FireLight->SetMobility(EComponentMobility::Movable);
	FireLight->SetIntensity(1800.f);
	FireLight->SetAttenuationRadius(900.f);
	FireLight->SetLightColor(FLinearColor(1.f, 0.55f, 0.2f));
	FireLight->SetCastShadows(false);
	FireLight->RegisterComponent();

	if (const UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		if (Save->GetFlag(FName(*(TEXT("Brazier_") + GetFName().ToString() + TEXT("_Lit")))))
		{
			LightUp(false);
		}
	}

	if (!bLit)
	{
		Extinguish();
	}
}

FText ADivestanBrazier::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
	return bLit ? NSLOCTEXT("DivestanBrazier", "Lit", "آتشدان روشن است") : PromptText;
}

void ADivestanBrazier::OnInteract(AActor* Interactor)
{
	if (bLit)
	{
		return;
	}
	LightUp(true);
}

void ADivestanBrazier::LightUp(bool bNotifyPuzzle)
{
	bLit = true;
	SetActorTickEnabled(true);
	if (Flame)
	{
		Flame->SetVisibility(true);
	}
	if (FireLight)
	{
		FireLight->SetVisibility(true);
		FireLight->SetIntensity(1800.f);
	}

	if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Save->SetFlag(FName(*(TEXT("Brazier_") + GetFName().ToString() + TEXT("_Lit"))), true);
	}

	if (bNotifyPuzzle && Puzzle)
	{
		Puzzle->NotifyLit(this);
	}
}

void ADivestanBrazier::Extinguish()
{
	bLit = false;
	SetActorTickEnabled(false);
	if (Flame)
	{
		Flame->SetVisibility(false);
	}
	if (FireLight)
	{
		FireLight->SetVisibility(false);
	}
	if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Save->SetFlag(FName(*(TEXT("Brazier_") + GetFName().ToString() + TEXT("_Lit"))), false);
	}
}

void ADivestanBrazier::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bLit || !FireLight)
	{
		return;
	}

	FlickerTime += DeltaSeconds;
	const float Noise = FMath::PerlinNoise1D(FlickerTime * 6.5f + OrderIndex * 13.f);
	FireLight->SetIntensity(1750.f + Noise * 450.f);
	if (Flame)
	{
		Flame->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.45f + Noise * 0.06f));
	}
}
