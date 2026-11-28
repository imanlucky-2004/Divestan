#include "DivestanInteractionComponent.h"

#include "DivestanInteractable.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Divestan.h"

UDivestanInteractionComponent::UDivestanInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UDivestanInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
	OnPromptChanged.Broadcast(FText::GetEmpty());
}

void UDivestanInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TraceAccumulator += DeltaTime;
	if (TraceAccumulator < 0.06f)
	{
		return;
	}
	TraceAccumulator = 0.f;
	RefreshFocus();
}

void UDivestanInteractionComponent::RefreshFocus()
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}

	FVector ViewLocation = Owner->GetActorLocation();
	FRotator ViewRotation = Owner->GetActorRotation();

	if (const UCameraComponent* Camera = Owner->FindComponentByClass<UCameraComponent>())
	{
		ViewLocation = Camera->GetComponentLocation();
		ViewRotation = Camera->GetComponentRotation();
	}
	else if (APlayerController* PC = Cast<APlayerController>(Owner->GetInstigatorController()))
	{
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}

	const FVector Start = ViewLocation;
	const FVector End = Start + ViewRotation.Vector() * TraceDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(DivestanInteraction), false, Owner);
	FHitResult Hit;
	const bool bHit = World->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(TraceRadius), Params);

	AActor* NewFocus = nullptr;
	if (bHit && Hit.GetActor() && Hit.GetActor()->Implements<UDivestanInteractable>())
	{
		if (IDivestanInteractable::Execute_CanInteract(Hit.GetActor(), Owner))
		{
			NewFocus = Hit.GetActor();
		}
	}

	if (NewFocus != FocusedActor.Get())
	{
		FocusedActor = NewFocus;
	}

	FText Prompt = FText::GetEmpty();
	if (NewFocus)
	{
		Prompt = IDivestanInteractable::Execute_GetInteractionPrompt(NewFocus, Owner);
	}
	OnPromptChanged.Broadcast(Prompt);
}

void UDivestanInteractionComponent::Interact()
{
	AActor* Owner = GetOwner();
	AActor* Target = FocusedActor.Get();
	if (!Owner || !Target || !Target->Implements<UDivestanInteractable>())
	{
		return;
	}

	if (IDivestanInteractable::Execute_CanInteract(Target, Owner))
	{
		IDivestanInteractable::Execute_Interact(Target, Owner);
		UE_LOG(LogDivestan, Verbose, TEXT("Interacted with %s"), *GetNameSafe(Target));
	}
	RefreshFocus();
}
