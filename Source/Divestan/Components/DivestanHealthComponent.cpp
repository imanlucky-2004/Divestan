#include "DivestanHealthComponent.h"
#include "Divestan.h"
#include "GameFramework/Actor.h"

UDivestanHealthComponent::UDivestanHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UDivestanHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentHealth = MaxHealth;
	bDead = false;
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

void UDivestanHealthComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bDead || !bCanRegenerate || CurrentHealth >= MaxHealth)
	{
		return;
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - LastDamageTime >= RegenDelay)
	{
		Heal(RegenPerSecond * DeltaTime);
	}
}

void UDivestanHealthComponent::ApplyDamage(float Amount, AActor* Causer)
{
	if (bDead || bInvulnerable || Amount <= 0.f)
	{
		return;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth - Amount, 0.f, MaxHealth);
	LastDamageTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

	UE_LOG(LogDivestan, Verbose, TEXT("%s took %.1f damage (%.1f/%.1f)"),
		*GetNameSafe(GetOwner()), Amount, CurrentHealth, MaxHealth);

	if (CurrentHealth <= 0.f)
	{
		bDead = true;
		OnDied.Broadcast(Causer);
	}
}

void UDivestanHealthComponent::Heal(float Amount)
{
	if (bDead || Amount <= 0.f)
	{
		return;
	}
	const float Previous = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.f, MaxHealth);
	if (!FMath::IsNearlyEqual(Previous, CurrentHealth))
	{
		OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
	}
}

void UDivestanHealthComponent::RestoreState(float InHealth)
{
	bDead = false;
	CurrentHealth = FMath::Clamp(InHealth, 1.f, MaxHealth);
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}
