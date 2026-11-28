#include "DivestanNoiseComponent.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Actor.h"
#include "Perception/AISense_Hearing.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "DivestanAssets.h"
#include "Divestan.h"

UDivestanNoiseComponent::UDivestanNoiseComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UDivestanNoiseComponent::BeginPlay()
{
	Super::BeginPlay();
	if (AActor* Owner = GetOwner())
	{
		Movement = Owner->FindComponentByClass<UCharacterMovementComponent>();
	}
	UpdateSurface();
}

void UDivestanNoiseComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}

	Accumulator += DeltaTime;
	if (Accumulator < StepInterval)
	{
		return;
	}
	Accumulator = 0.f;

	if (!Movement || !Movement->IsMovingOnGround())
	{
		return;
	}

	const float Speed = Owner->GetVelocity().Size2D();
	if (Speed < MinSpeedToMakeNoise)
	{
		return;
	}

	UpdateSurface();

	const bool bCrouching = Movement->IsCrouching();
	const float Loudness = ComputeMovementLoudness(Speed, bCrouching);

	UAISense_Hearing::ReportNoiseEvent(World, Owner->GetActorLocation(), Loudness, Owner, HearingRange, TEXT("Footstep"));
	PlayFootstep(Loudness);

	// Surface-specific pacing: stone halls echo, mud and grass swallow steps.
	const float StepScale = FMath::Clamp(420.f / FMath::Max(60.f, Speed), 0.55f, 1.6f);
	StepInterval = FMath::Clamp(0.42f * StepScale * (bCrouching ? 1.25f : 1.f), 0.28f, 0.75f);
}

void UDivestanNoiseComponent::UpdateSurface()
{
	AActor* Owner = GetOwner();
	if (!Owner || !GetWorld())
	{
		return;
	}

	FHitResult Hit;
	const FVector Start = Owner->GetActorLocation();
	const FVector End = Start - FVector(0.f, 0.f, 200.f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DivestanNoiseSurface), false, Owner);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (const UPrimitiveComponent* Comp = Hit.GetComponent())
		{
			for (const FName& Tag : Comp->ComponentTags)
			{
				FString TagString = Tag.ToString();
				if (TagString.StartsWith(TEXT("Surface:")))
				{
					CurrentSurface = FName(*TagString.RightChop(8));
					break;
				}
			}
		}
	}

	if (CurrentSurface == TEXT("Stone") || CurrentSurface == TEXT("Tile"))
	{
		SurfaceMultiplier = 1.35f;
	}
	else if (CurrentSurface == TEXT("Wood"))
	{
		SurfaceMultiplier = 1.2f;
	}
	else if (CurrentSurface == TEXT("Grass") || CurrentSurface == TEXT("Leaves"))
	{
		SurfaceMultiplier = 0.6f;
	}
	else if (CurrentSurface == TEXT("Water"))
	{
		SurfaceMultiplier = 1.5f;
	}
	else
	{
		SurfaceMultiplier = 0.95f;
	}
}

float UDivestanNoiseComponent::ComputeMovementLoudness(float Speed, bool bCrouching) const
{
	float Loudness = FMath::Clamp(Speed / 380.f, 0.12f, 1.45f);
	Loudness *= SurfaceMultiplier;
	Loudness *= StealthMultiplier;
	if (bCrouching)
	{
		Loudness *= 0.4f;
	}
	LastLoudness = Loudness;
	return FMath::Clamp(Loudness, 0.05f, 2.f);
}

void UDivestanNoiseComponent::EmitNoise(float Loudness, FVector Location, float Range, FName Tag)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	UAISense_Hearing::ReportNoiseEvent(World, Location, FMath::Max(0.1f, Loudness), GetOwner(), FMath::Max(100.f, Range), Tag);
	UE_LOG(LogDivestan, Verbose, TEXT("Noise '%s' loudness %.2f at %s"), *Tag.ToString(), Loudness, *Location.ToCompactString());
}

void UDivestanNoiseComponent::PlayFootstep(float Loudness)
{
	UWorld* World = GetWorld();
	if (!World || !GetOwner())
	{
		return;
	}

	USoundBase* Step = UDivestanAssets::Footstep();
	if (!Step)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	if (Now - LastStepSoundTime < 0.15f)
	{
		return;
	}
	LastStepSoundTime = Now;

	const float Volume = FMath::Clamp(0.28f + Loudness * 0.4f, 0.2f, 1.f);
	const float Pitch = FMath::FRandRange(0.92f, 1.08f);
	UGameplayStatics::PlaySoundAtLocation(World, Step, GetOwner()->GetActorLocation(), Volume, Pitch);
}
