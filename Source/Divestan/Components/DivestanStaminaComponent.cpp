#include "DivestanStaminaComponent.h"
#include "Engine/World.h"

UDivestanStaminaComponent::UDivestanStaminaComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UDivestanStaminaComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentStamina = MaxStamina;
	OnStaminaChanged.Broadcast(CurrentStamina, MaxStamina);
}

float UDivestanStaminaComponent::NowSeconds() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
}

void UDivestanStaminaComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bDraining || CurrentStamina >= MaxStamina)
	{
		return;
	}

	if (NowSeconds() - LastDrainTime >= RegenDelay)
	{
		Restore(RegenPerSecond * DeltaTime);
	}
}

void UDivestanStaminaComponent::Drain(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}
	CurrentStamina = FMath::Clamp(CurrentStamina - Amount, 0.f, MaxStamina);
	LastDrainTime = NowSeconds();
	OnStaminaChanged.Broadcast(CurrentStamina, MaxStamina);
}

bool UDivestanStaminaComponent::TryConsume(float Amount)
{
	if (CurrentStamina < Amount)
	{
		return false;
	}
	Drain(Amount);
	return true;
}

void UDivestanStaminaComponent::Restore(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}
	const float Previous = CurrentStamina;
	CurrentStamina = FMath::Clamp(CurrentStamina + Amount, 0.f, MaxStamina);
	if (!FMath::IsNearlyEqual(Previous, CurrentStamina))
	{
		OnStaminaChanged.Broadcast(CurrentStamina, MaxStamina);
	}
}

void UDivestanStaminaComponent::RestoreState(float InStamina)
{
	CurrentStamina = FMath::Clamp(InStamina, 0.f, MaxStamina);
	bDraining = false;
	OnStaminaChanged.Broadcast(CurrentStamina, MaxStamina);
}
