#include "DivestanTriggers.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DivestanGameMode.h"
#include "DivestanPlayerController.h"
#include "DivestanSaveSubsystem.h"
#include "DivestanCharacter.h"
#include "DivestanHealthComponent.h"
#include "DivestanAssets.h"
#include "Divestan.h"
#include "Kismet/GameplayStatics.h"

// ---------------------------------------------------------------------------
// Safe zone
// ---------------------------------------------------------------------------
ADivestanSafeZone::ADivestanSafeZone()
{
	PrimaryActorTick.bCanEverTick = true;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	SetRootComponent(Trigger);
	Trigger->SetBoxExtent(FVector(260.f, 260.f, 140.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetGenerateOverlapEvents(true);

	Lantern = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lantern"));
	Lantern->SetupAttachment(Trigger);
	Lantern->SetMobility(EComponentMobility::Movable);
	Lantern->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	Lantern->SetIntensity(900.f);
	Lantern->SetAttenuationRadius(700.f);
	Lantern->SetLightColor(FLinearColor(1.f, 0.72f, 0.38f));
	Lantern->SetCastShadows(true);

	ZoneName = NSLOCTEXT("DivestanSafeZone", "Default", "پناهگاه");
}

void ADivestanSafeZone::BeginPlay()
{
	Super::BeginPlay();
	if (Trigger)
	{
		Trigger->OnComponentBeginOverlap.AddDynamic(this, &ADivestanSafeZone::OnOverlap);
	}

	// A small visual marker so the safe corner is readable in the dark.
	UStaticMeshComponent* Post = NewObject<UStaticMeshComponent>(this, TEXT("LanternPost"));
	Post->SetupAttachment(Trigger);
	Post->SetStaticMesh(UDivestanAssets::Cylinder());
	Post->SetMobility(EComponentMobility::Movable);
	Post->SetRelativeScale3D(FVector(0.12f, 0.12f, 1.5f));
	Post->SetRelativeLocation(FVector(0.f, 0.f, 75.f));
	Post->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AddInstanceComponent(Post);
	Post->RegisterComponent();
}

void ADivestanSafeZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FlickerTime += DeltaSeconds;
	if (Lantern)
	{
		Lantern->SetIntensity(880.f + FMath::PerlinNoise1D(FlickerTime * 2.2f) * 70.f);
	}
}

void ADivestanSafeZone::OnOverlap(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	ADivestanCharacter* Player = Cast<ADivestanCharacter>(OtherActor);
	if (!Player || GetWorld()->GetTimeSeconds() - LastSaveTime < 20.f)
	{
		return;
	}
	LastSaveTime = GetWorld()->GetTimeSeconds();

	if (UDivestanHealthComponent* Health = Player->GetHealthComponent())
	{
		Health->Heal(HealAmount);
	}

	if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Save->SaveCheckpoint(ZoneName.ToString());
	}

	if (ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->ShowSubtitle(FText::FromString(TEXT("در ") + ZoneName.ToString() + TEXT(" نفسی تازه کردی. پیشرفت ذخیره شد.")), 4.f);
	}
	UE_LOG(LogDivestan, Log, TEXT("Safe zone reached: %s"), *ZoneName.ToString());
}

// ---------------------------------------------------------------------------
// Objective trigger
// ---------------------------------------------------------------------------
ADivestanObjectiveTrigger::ADivestanObjectiveTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	SetRootComponent(Trigger);
	Trigger->SetBoxExtent(FVector(300.f, 300.f, 160.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->SetGenerateOverlapEvents(true);
	Trigger->SetHiddenInGame(true);
}

void ADivestanObjectiveTrigger::BeginPlay()
{
	Super::BeginPlay();
	if (Trigger)
	{
		Trigger->OnComponentBeginOverlap.AddDynamic(this, &ADivestanObjectiveTrigger::OnOverlap);
	}

	if (bOneShot && !FlagKey.IsNone())
	{
		if (const UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
		{
			if (Save->GetFlag(FlagKey))
			{
				Trigger->SetGenerateOverlapEvents(false);
			}
		}
	}
}

void ADivestanObjectiveTrigger::OnOverlap(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (!Cast<ADivestanCharacter>(OtherActor))
	{
		return;
	}

	ADivestanGameMode* GM = Cast<ADivestanGameMode>(UGameplayStatics::GetGameMode(this));
	ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(UGameplayStatics::GetPlayerController(this, 0));

	if (GM && !Objective.IsEmpty())
	{
		GM->SetObjective(Objective);
	}
	if (PC && !Message.IsEmpty())
	{
		PC->ShowSubtitle(Message, 6.f);
	}

	if (bOneShot)
	{
		Trigger->SetGenerateOverlapEvents(false);
		if (!FlagKey.IsNone())
		{
			if (UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
			{
				Save->SetFlag(FlagKey, true);
			}
		}
	}
}
