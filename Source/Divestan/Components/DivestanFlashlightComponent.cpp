#include "DivestanFlashlightComponent.h"

#include "Components/SpotLightComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "DivestanAssets.h"
#include "Divestan.h"

UDivestanFlashlightComponent::UDivestanFlashlightComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UDivestanFlashlightComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	Light = NewObject<USpotLightComponent>(Owner, TEXT("DivestanFlashlightSpot"));
	if (Light)
	{
		Light->SetMobility(EComponentMobility::Movable);

		if (UCameraComponent* Camera = Owner->FindComponentByClass<UCameraComponent>())
		{
			Light->SetupAttachment(Camera);
		}
		else
		{
			Light->SetupAttachment(Owner->GetRootComponent());
		}

		Light->SetRelativeLocation(FVector(18.f, 14.f, -10.f));
		Light->SetIntensity(BaseIntensity);
		Light->SetAttenuationRadius(BeamRadius);
		Light->SetInnerConeAngle(13.f);
		Light->SetOuterConeAngle(30.f);
		Light->SetLightColor(FLinearColor(1.f, 0.91f, 0.76f));
		Light->SetCastShadows(true);
		Light->SetVolumetricScatteringIntensity(0.4f);
		Light->RegisterComponent();
	}

	UpdateLightVisibility();
	OnBatteryChanged.Broadcast(Battery, MaxBattery);
}

void UDivestanFlashlightComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bOn && Battery > 0.f)
	{
		Battery = FMath::Max(0.f, Battery - DrainPerSecond * DeltaTime);
		OnBatteryChanged.Broadcast(Battery, MaxBattery);

		if (Battery <= 0.f)
		{
			SetOn(false);
			return;
		}
	}

	if (Light && bOn)
	{
		FlickerTime += DeltaTime;
		float Scale = 1.f;
		if (Battery < FlickerThreshold)
		{
			const float Severity = 1.f - (Battery / FMath::Max(1.f, FlickerThreshold));
			const float Noise = FMath::PerlinNoise1D(FlickerTime * 8.f);
			Scale = FMath::Clamp(1.f - Severity * 0.85f + Noise * Severity * 0.6f, 0.05f, 1.f);
		}
		Light->SetIntensity(BaseIntensity * Scale);
	}
}

void UDivestanFlashlightComponent::Toggle()
{
	SetOn(!bOn);
}

void UDivestanFlashlightComponent::SetOn(bool bNewOn)
{
	const bool bDesired = bNewOn && Battery > 0.f;
	if (bDesired == bOn)
	{
		return;
	}
	bOn = bDesired;
	UpdateLightVisibility();
	PlayClick();

	if (bOn && Light)
	{
		Light->SetIntensity(BaseIntensity);
	}
}

void UDivestanFlashlightComponent::AddBattery(float Amount)
{
	Battery = FMath::Clamp(Battery + FMath::Max(0.f, Amount), 0.f, MaxBattery);
	OnBatteryChanged.Broadcast(Battery, MaxBattery);
	UE_LOG(LogDivestan, Log, TEXT("Battery recharged to %.0f/%.0f"), Battery, MaxBattery);
}

void UDivestanFlashlightComponent::RestoreState(bool bInOn, float InBattery)
{
	Battery = FMath::Clamp(InBattery, 0.f, MaxBattery);
	bOn = bInOn && Battery > 0.f;
	UpdateLightVisibility();
	OnBatteryChanged.Broadcast(Battery, MaxBattery);
}

void UDivestanFlashlightComponent::UpdateLightVisibility()
{
	if (Light)
	{
		Light->SetVisibility(bOn, true);
		Light->SetCastShadows(bOn);
	}
}

void UDivestanFlashlightComponent::PlayClick()
{
	if (const UWorld* World = GetWorld())
	{
		if (GetWorld()->GetTimeSeconds() - LastClickTime < 0.15f)
		{
			return;
		}
		LastClickTime = GetWorld()->GetTimeSeconds();
		if (USoundBase* Click = UDivestanAssets::Impact())
		{
			UGameplayStatics::PlaySoundAtLocation(World, Click, GetOwner()->GetActorLocation(), 0.25f, 1.6f);
		}
	}
}
