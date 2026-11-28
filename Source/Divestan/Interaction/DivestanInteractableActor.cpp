#include "DivestanInteractableActor.h"

#include "Components/StaticMeshComponent.h"
#include "DivestanAssets.h"
#include "DivestanPlayerController.h"
#include "Divestan.h"
#include "Kismet/GameplayStatics.h"

ADivestanInteractableActor::ADivestanInteractableActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetStaticMesh(UDivestanAssets::Cube());
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToAllChannels(ECR_Block);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(true);
}

void ADivestanInteractableActor::BeginPlay()
{
	Super::BeginPlay();
	if (PromptText.IsEmpty())
	{
		PromptText = NSLOCTEXT("DivestanInteraction", "Use", "استفاده");
	}
}

FText ADivestanInteractableActor::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
	return bEnabled ? PromptText : FText::GetEmpty();
}

bool ADivestanInteractableActor::CanInteract_Implementation(AActor* Interactor) const
{
	return bEnabled && IsValid(Interactor);
}

void ADivestanInteractableActor::Interact_Implementation(AActor* Interactor)
{
	OnInteract(Interactor);
	BP_OnInteract(Interactor);
}

void ADivestanInteractableActor::OnInteract(AActor* Interactor)
{
}

void ADivestanInteractableActor::ShowSubtitle(const FText& Text, float Duration) const
{
	if (const ADivestanInteractableActor* Self = this)
	{
		if (ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(UGameplayStatics::GetPlayerController(Self, 0)))
		{
			PC->ShowSubtitle(Text, Duration);
		}
	}
}

void ADivestanInteractableActor::PlayLocalSound(USoundBase* Sound, float Volume, float Pitch) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), Volume, Pitch);
	}
}
