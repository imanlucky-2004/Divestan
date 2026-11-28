#include "DivestanNote.h"

#include "Components/StaticMeshComponent.h"
#include "DivestanAssets.h"
#include "DivestanPlayerController.h"
#include "DivestanSaveSubsystem.h"
#include "DivestanGameMode.h"
#include "Divestan.h"
#include "Kismet/GameplayStatics.h"

ADivestanNote::ADivestanNote()
{
	PromptText = NSLOCTEXT("DivestanNote", "Read", "خواندن یادداشت");
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetRelativeScale3D(FVector(0.24f, 0.17f, 0.012f));
	Mesh->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));
}

void ADivestanNote::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* Mat = UDivestanAssets::MakeTintedMaterial(this, FLinearColor(0.62f, 0.57f, 0.43f), 0.95f))
	{
		Mesh->SetMaterial(0, Mat);
	}

	if (Title.IsEmpty())
	{
		Title = NSLOCTEXT("DivestanNote", "DefaultTitle", "یادداشت بی‌نام");
	}
}

void ADivestanNote::OnInteract(AActor* Interactor)
{
	if (ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->ShowNote(Title, Body);
	}

	if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Save->SetFlag(FName(*(TEXT("Read_") + GetFName().ToString())), true);
	}

	if (!NewObjective.IsEmpty())
	{
		if (ADivestanGameMode* GM = Cast<ADivestanGameMode>(UGameplayStatics::GetGameMode(this)))
		{
			GM->SetObjective(NewObjective);
		}
	}
}
