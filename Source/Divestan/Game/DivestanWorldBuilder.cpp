#include "DivestanWorldBuilder.h"

#include "DivestanAssets.h"
#include "DivestanDoor.h"
#include "DivestanPickup.h"
#include "DivestanNote.h"
#include "DivestanBrazier.h"
#include "DivestanPuzzleController.h"
#include "DivestanTriggers.h"
#include "DivestanCreatureBase.h"
#include "DivestanSaveSubsystem.h"
#include "DivestanItemDatabase.h"
#include "DivestanGameMode.h"
#include "Divestan.h"

#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"

#include "Engine/World.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ADivestanWorldBuilder::ADivestanWorldBuilder()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void ADivestanWorldBuilder::BeginPlay()
{
	Super::BeginPlay();
	if (bBuildOnBeginPlay)
	{
		// Defer one tick so the game mode, player controller and save subsystem
		// are fully initialized before actors restore their saved flags.
		GetWorldTimerManager().SetTimerForNextTick(this, &ADivestanWorldBuilder::BuildVillage);
	}
}

void ADivestanWorldBuilder::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FlickerTime += DeltaSeconds;

	for (int32 i = 0; i < FlickerLights.Num(); ++i)
	{
		if (UPointLightComponent* Light = FlickerLights[i])
		{
			const float Seed = FlickerSeeds.IsValidIndex(i) ? FlickerSeeds[i] : i * 3.7f;
			const float Noise = FMath::PerlinNoise1D(FlickerTime * 5.5f + Seed);
			Light->SetIntensity(620.f + Noise * 240.f);
		}
	}
}

UStaticMeshComponent* ADivestanWorldBuilder::AddMesh(UStaticMesh* Mesh, const FVector& Center, const FVector& Scale,
	const FRotator& Rotation, const FLinearColor& Color, bool bCollision)
{
	if (!Mesh)
	{
		return nullptr;
	}

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetStaticMesh(Mesh);
	Comp->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	if (bCollision)
	{
		Comp->SetCollisionResponseToAllChannels(ECR_Block);
		Comp->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
	}
	Comp->SetGenerateOverlapEvents(false);
	AddInstanceComponent(Comp);
	Comp->RegisterComponent();
	Comp->SetWorldLocation(Center);
	Comp->SetWorldRotation(Rotation);
	Comp->SetWorldScale3D(Scale);

	if (UMaterialInstanceDynamic* Mat = UDivestanAssets::MakeTintedMaterial(this, Color, 0.92f))
	{
		Comp->SetMaterial(0, Mat);
	}

	return Comp;
}

UStaticMeshComponent* ADivestanWorldBuilder::AddBox(const FVector& Center, const FVector& Size, const FRotator& Rotation,
	const FLinearColor& Color, FName SurfaceTag, bool bCollision)
{
	UStaticMeshComponent* Comp = AddMesh(UDivestanAssets::Cube(), Center, Size / 100.f, Rotation, Color, bCollision);
	if (Comp && !SurfaceTag.IsNone())
	{
		Comp->ComponentTags.Add(SurfaceTag);

		// Prefer the pipeline's textured PBR instances when they exist.
		const TCHAR* InstancePath = nullptr;
		if (SurfaceTag == TEXT("Surface:Stone") || SurfaceTag == TEXT("Surface:Tile"))
		{
			InstancePath = TEXT("/Game/Divestan/Materials/MI_Stone.MI_Stone");
		}
		else if (SurfaceTag == TEXT("Surface:Wood"))
		{
			InstancePath = TEXT("/Game/Divestan/Materials/MI_Wood.MI_Wood");
		}
		else if (SurfaceTag == TEXT("Surface:Mud"))
		{
			InstancePath = TEXT("/Game/Divestan/Materials/MI_Mud.MI_Mud");
		}

		if (InstancePath)
		{
			if (UMaterialInterface* Instance = LoadObject<UMaterialInterface>(nullptr, InstancePath, nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				if (UMaterialInstanceDynamic* Tinted = UMaterialInstanceDynamic::Create(Instance, this))
				{
					Tinted->SetVectorParameterValue(TEXT("Color"), Color);
					Comp->SetMaterial(0, Tinted);
				}
			}
		}
	}
	return Comp;
}

UPointLightComponent* ADivestanWorldBuilder::AddLight(const FVector& Location, const FLinearColor& Color,
	float Intensity, float Radius, bool bShadows)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetMobility(EComponentMobility::Movable);
	AddInstanceComponent(Light);
	Light->RegisterComponent();
	Light->SetWorldLocation(Location);
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(Radius);
	Light->SetLightColor(Color);
	Light->SetCastShadows(bShadows);
	Light->SetVolumetricScatteringIntensity(0.15f);
	return Light;
}

void ADivestanWorldBuilder::BuildVillage()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UE_LOG(LogDivestan, Log, TEXT("Building the Silent Village..."));

	FMath::SRandInit(RandomSeed);
	FMath::RandInit(RandomSeed);

	// Make sure a navigation volume exists even if the map is empty.
	bool bHasNavBounds = false;
	for (TActorIterator<ANavMeshBoundsVolume> It(World); It; ++It)
	{
		bHasNavBounds = true;
		break;
	}
	if (!bHasNavBounds)
	{
		if (ANavMeshBoundsVolume* Volume = World->SpawnActor<ANavMeshBoundsVolume>(FVector(0.f, 0.f, 200.f), FRotator::ZeroRotator))
		{
			Volume->SetActorScale3D(FVector(90.f, 90.f, 6.f));
			UE_LOG(LogDivestan, Warning, TEXT("No NavMeshBoundsVolume in map; spawned a runtime one."));
		}
	}

	SetupAtmosphere();
	BuildGround();
	BuildLaneProps();
	BuildShrine();
	SpawnGameplayProps();
	EnsurePlayerStart();
	SpawnCreature();

	FTimerHandle NavTimerA;
	FTimerHandle NavTimerB;
	GetWorldTimerManager().SetTimer(NavTimerA, this, &ADivestanWorldBuilder::RebuildNavigation, 1.2f, false);
	GetWorldTimerManager().SetTimer(NavTimerB, this, &ADivestanWorldBuilder::RebuildNavigation, 4.0f, false);

	UE_LOG(LogDivestan, Log, TEXT("Village built."));
}

void ADivestanWorldBuilder::RebuildNavigation()
{
	if (UWorld* World = GetWorld())
	{
		if (UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(World))
		{
			Nav->Build();
			UE_LOG(LogDivestan, Log, TEXT("Navigation rebuilt for procedural geometry."));
		}
	}
}

void ADivestanWorldBuilder::SetupAtmosphere()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Weekly light haze + low fill so silhouettes stay readable
	if (ADirectionalLight* Moon = World->SpawnActor<ADirectionalLight>(FVector(0.f, 0.f, 4000.f), FRotator(-42.f, 148.f, 0.f)))
	{
		if (UDirectionalLightComponent* Comp = Cast<UDirectionalLightComponent>(Moon->GetLightComponent()))
		{
			Comp->SetMobility(EComponentMobility::Movable);
			Comp->SetIntensity(0.7f);
			Comp->SetLightColor(FLinearColor(0.34f, 0.40f, 0.65f));
			Comp->SetCastShadows(true);
			Comp->SetDynamicShadowDistanceMovableLight(7000.f);
		}
	}

	if (ASkyLight* Sky = World->SpawnActor<ASkyLight>(FVector(0.f, 0.f, 800.f), FRotator::ZeroRotator))
	{
		if (USkyLightComponent* Comp = Sky->GetLightComponent())
		{
			Comp->SetMobility(EComponentMobility::Movable);
			Comp->SetIntensity(0.30f);
			Comp->SetLightColor(FLinearColor(0.20f, 0.26f, 0.42f));
			Comp->SetLowerHemisphereColor(FLinearColor(0.05f, 0.05f, 0.07f));
			Comp->bRealTimeCapture = false;
		}
	}

	if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(FVector(0.f, 0.f, -100.f), FRotator::ZeroRotator))
	{
		if (UExponentialHeightFogComponent* Comp = Fog->GetComponent())
		{
			Comp->SetFogDensity(0.055f);
			Comp->SetFogHeightFalloff(0.18f);
			Comp->SetFogInscatteringColor(FLinearColor(0.045f, 0.058f, 0.095f));
			Comp->SetFogMaxOpacity(0.92f);
			Comp->SetStartDistance(180.f);
			Comp->SetVolumetricFog(false);
		}
	}

	// Fixed exposure and a restrained horror grade.
	if (APostProcessVolume* PPV = World->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator))
	{
		PPV->bUnbound = true;
		PPV->Priority = 1.f;
		FPostProcessSettings& S = PPV->Settings;
		S.bOverride_AutoExposureMinBrightness = true;
		S.bOverride_AutoExposureMaxBrightness = true;
		S.AutoExposureMinBrightness = 0.9f;
		S.AutoExposureMaxBrightness = 0.9f;
		S.bOverride_VignetteIntensity = true;
		S.VignetteIntensity = 0.65f;
		S.bOverride_FilmGrainIntensity = true;
		S.FilmGrainIntensity = 0.18f;
		S.bOverride_BloomIntensity = true;
		S.BloomIntensity = 0.35f;
		S.bOverride_ColorSaturation = true;
		S.ColorSaturation = FVector4(0.82f, 0.86f, 0.95f, 1.f);
		S.bOverride_ColorContrast = true;
		S.ColorContrast = FVector4(1.06f, 1.04f, 1.02f, 1.f);
		S.bOverride_SceneFringeIntensity = true;
		S.SceneFringeIntensity = 0.4f;
	}

	// Wind bed. If the audio pipeline has not run, this silently does nothing.
	WindAudio = NewObject<UAudioComponent>(this, TEXT("Wind"));
	WindAudio->SetupAttachment(Root);
	WindAudio->bAutoActivate = false;
	WindAudio->bAllowSpatialization = false;
	WindAudio->RegisterComponent();
	if (USoundBase* Wind = UDivestanAssets::WindLoop())
	{
		WindAudio->SetSound(Wind);
		WindAudio->SetVolumeMultiplier(0.55f);
		WindAudio->Play();
	}
}

void ADivestanWorldBuilder::BuildGround()
{
	// Earth
	AddBox(FVector(0.f, 0.f, -14.f), FVector(11000.f, 11000.f, 28.f), FRotator::ZeroRotator,
		FLinearColor(0.045f, 0.040f, 0.034f), TEXT("Surface:Mud"));

	// Old stone lane
	AddBox(FVector(0.f, 0.f, 1.f), FVector(7600.f, 520.f, 4.f), FRotator::ZeroRotator,
		FLinearColor(0.085f, 0.082f, 0.080f), TEXT("Surface:Stone"));

	// Scattered broken pavers for silhouette variety
	for (int32 i = 0; i < 18; ++i)
	{
		const float X = FMath::FRandRange(-3600.f, 3600.f);
		const float Y = FMath::FRandRange(-260.f, 260.f);
		AddBox(FVector(X, Y, 4.f), FVector(FMath::FRandRange(60.f, 160.f), FMath::FRandRange(40.f, 90.f), 6.f),
			FRotator(0.f, FMath::FRandRange(-30.f, 30.f), 0.f), FLinearColor(0.095f, 0.09f, 0.085f), TEXT("Surface:Stone"));
	}

	// Distant ridges to frame the playable strip
	AddBox(FVector(0.f, -3400.f, 260.f), FVector(9000.f, 500.f, 900.f), FRotator(0.f, 4.f, 0.f),
		FLinearColor(0.030f, 0.028f, 0.026f), TEXT("Surface:Stone"));
	AddBox(FVector(0.f, 3400.f, 300.f), FVector(9000.f, 500.f, 1000.f), FRotator(0.f, -3.f, 0.f),
		FLinearColor(0.030f, 0.028f, 0.026f), TEXT("Surface:Stone"));
}

void ADivestanWorldBuilder::BuildHouse(const FVector& Center, const FVector2D& Size, float Height, bool bDoorTowardNegativeY,
	const FLinearColor& WallColor, bool bLocked, EDivestanItem RequiredKey, FName DoorName)
{
	const float Thickness = 26.f;
	const float Gap = 150.f;
	const float FrontY = bDoorTowardNegativeY ? Center.Y - Size.Y * 0.5f : Center.Y + Size.Y * 0.5f;

	// Floor
	AddBox(FVector(Center.X, Center.Y, 6.f), FVector(Size.X, Size.Y, 12.f), FRotator::ZeroRotator,
		FLinearColor(WallColor.R * 0.7f, WallColor.G * 0.7f, WallColor.B * 0.7f), TEXT("Surface:Stone"));

	// Back wall
	const float BackY = bDoorTowardNegativeY ? Center.Y + Size.Y * 0.5f : Center.Y - Size.Y * 0.5f;
	AddBox(FVector(Center.X, BackY, Height * 0.5f), FVector(Size.X, Thickness, Height), FRotator::ZeroRotator,
		WallColor, TEXT("Surface:Mud"));

	// Side walls
	AddBox(FVector(Center.X - Size.X * 0.5f, Center.Y, Height * 0.5f), FVector(Thickness, Size.Y, Height), FRotator::ZeroRotator,
		WallColor, TEXT("Surface:Mud"));
	AddBox(FVector(Center.X + Size.X * 0.5f, Center.Y, Height * 0.5f), FVector(Thickness, Size.Y, Height), FRotator::ZeroRotator,
		WallColor, TEXT("Surface:Mud"));

	// Front wall with a door gap
	const float Segment = (Size.X - Gap) * 0.5f;
	AddBox(FVector(Center.X - (Gap * 0.5f + Segment * 0.5f), FrontY, Height * 0.5f),
		FVector(Segment, Thickness, Height), FRotator::ZeroRotator, WallColor, TEXT("Surface:Mud"));
	AddBox(FVector(Center.X + (Gap * 0.5f + Segment * 0.5f), FrontY, Height * 0.5f),
		FVector(Segment, Thickness, Height), FRotator::ZeroRotator, WallColor, TEXT("Surface:Mud"));

	// Roof
	AddBox(FVector(Center.X, Center.Y, Height + 12.f), FVector(Size.X + 70.f, Size.Y + 70.f, 24.f), FRotator::ZeroRotator,
		FLinearColor(WallColor.R * 0.55f, WallColor.G * 0.55f, WallColor.B * 0.55f), TEXT("Surface:Mud"));

	// Lintel above the doorway
	if (Height > 250.f)
	{
		AddBox(FVector(Center.X, FrontY, (Height + 230.f) * 0.5f), FVector(Gap, Thickness, Height - 230.f), FRotator::ZeroRotator,
			WallColor, TEXT("Surface:Mud"));
	}

	// Warm interior glow
	AddLight(FVector(Center.X, Center.Y, Height - 80.f), FLinearColor(1.f, 0.55f, 0.24f), 260.f, 520.f, false);

	// A simple table under the light
	AddBox(FVector(Center.X + Size.X * 0.22f, Center.Y + (bDoorTowardNegativeY ? 40.f : -40.f), 78.f),
		FVector(140.f, 80.f, 8.f), FRotator::ZeroRotator, FLinearColor(0.11f, 0.08f, 0.05f), TEXT("Surface:Wood"));
	AddBox(FVector(Center.X + Size.X * 0.22f - 55.f, Center.Y + (bDoorTowardNegativeY ? 40.f : -40.f), 39.f),
		FVector(12.f, 60.f, 78.f), FRotator::ZeroRotator, FLinearColor(0.08f, 0.06f, 0.04f), TEXT("Surface:Wood"));

	// Door
	FTransform DoorTransform(FRotator(0.f, 90.f, 0.f), FVector(Center.X + Gap * 0.5f, FrontY, 0.f));
	ADivestanDoor* Door = GetWorld()->SpawnActorDeferred<ADivestanDoor>(ADivestanDoor::StaticClass(), DoorTransform, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Door)
	{
		Door->DoorWidth = Gap;
		Door->bLocked = bLocked;
		Door->RequiredKey = RequiredKey;
		Door->bEnabled = true;
		Door->Rename(DoorName.IsNone() ? *FString::Printf(TEXT("Door_%d_%d"), FMath::RoundToInt(Center.X), FMath::RoundToInt(Center.Y)) : *DoorName.ToString());
		Door->FinishSpawning(DoorTransform);
	}
}

void ADivestanWorldBuilder::BuildLaneProps()
{
	// Torches
	const float TorchX[] = { -2900.f, -2100.f, -1300.f, -500.f, 300.f, 1100.f, 1900.f, 2600.f };
	for (int32 i = 0; i < 8; ++i)
	{
		const float Y = (i % 2 == 0) ? -430.f : 430.f;
		const FVector Base(TorchX[i], Y, 0.f);

		AddMesh(UDivestanAssets::Cylinder(), Base + FVector(0.f, 0.f, 85.f), FVector(0.10f, 0.10f, 1.7f),
			FRotator::ZeroRotator, FLinearColor(0.07f, 0.055f, 0.04f), true);

		UStaticMeshComponent* Flame = AddMesh(UDivestanAssets::Cone(), Base + FVector(0.f, 0.f, 192.f),
			FVector(0.12f, 0.12f, 0.26f), FRotator::ZeroRotator, FLinearColor(1.f, 0.45f, 0.1f), false);
		if (Flame)
		{
			if (UMaterialInstanceDynamic* FlameMat = Cast<UMaterialInstanceDynamic>(Flame->GetMaterial(0)))
			{
				FlameMat->SetVectorParameterValue(TEXT("Emissive"), FLinearColor(1.f, 0.42f, 0.08f) * 10.f);
			}
		}

		UPointLightComponent* Light = AddLight(Base + FVector(0.f, 0.f, 215.f), FLinearColor(1.f, 0.55f, 0.22f), 700.f, 1000.f, false);
		FlickerLights.Add(Light);
		FlickerSeeds.Add(i * 4.13f);
	}

	// Well
	AddMesh(UDivestanAssets::Cylinder(), FVector(220.f, -560.f, 40.f), FVector(1.5f, 1.5f, 0.8f),
		FRotator::ZeroRotator, FLinearColor(0.10f, 0.10f, 0.105f), true);
	AddMesh(UDivestanAssets::Cylinder(), FVector(220.f, -560.f, 95.f), FVector(1.3f, 1.3f, 0.2f),
		FRotator::ZeroRotator, FLinearColor(0.02f, 0.02f, 0.025f), false);

	// Barrels and crates
	for (int32 i = 0; i < 7; ++i)
	{
		const FVector P(FMath::FRandRange(-2200.f, 2600.f), (i % 2 ? 1.f : -1.f) * FMath::FRandRange(330.f, 420.f), 55.f);
		AddMesh(UDivestanAssets::Cylinder(), P, FVector(0.38f, 0.38f, 0.8f), FRotator::ZeroRotator,
			FLinearColor(0.09f, 0.065f, 0.04f), true);
	}

	// Abandoned cart silhouette
	AddBox(FVector(-1750.f, 380.f, 70.f), FVector(220.f, 110.f, 30.f), FRotator(0.f, 18.f, 0.f),
		FLinearColor(0.09f, 0.065f, 0.045f), TEXT("Surface:Wood"));
}

void ADivestanWorldBuilder::BuildShrine()
{
	// Platform
	AddBox(FVector(3480.f, 0.f, 8.f), FVector(1400.f, 1700.f, 16.f), FRotator::ZeroRotator,
		FLinearColor(0.075f, 0.075f, 0.08f), TEXT("Surface:Stone"));

	// Gate wall with a 340-wide opening
	const float Gap = 340.f;
	const float WallY = 1650.f;
	const float Segment = (WallY - Gap) * 0.5f;
	AddBox(FVector(3200.f, -(Gap * 0.5f + Segment * 0.5f), 280.f), FVector(90.f, Segment, 560.f), FRotator::ZeroRotator,
		FLinearColor(0.085f, 0.08f, 0.078f), TEXT("Surface:Stone"));
	AddBox(FVector(3200.f, (Gap * 0.5f + Segment * 0.5f), 280.f), FVector(90.f, Segment, 560.f), FRotator::ZeroRotator,
		FLinearColor(0.085f, 0.08f, 0.078f), TEXT("Surface:Stone"));
	AddBox(FVector(3200.f, 0.f, 600.f), FVector(120.f, WallY, 90.f), FRotator::ZeroRotator,
		FLinearColor(0.07f, 0.068f, 0.066f), TEXT("Surface:Stone"));

	// Columns
	for (const float Y : { -620.f, 620.f })
	{
		AddMesh(UDivestanAssets::Cylinder(), FVector(3340.f, Y, 190.f), FVector(0.55f, 0.55f, 3.8f),
			FRotator::ZeroRotator, FLinearColor(0.095f, 0.09f, 0.085f), true);
		AddBox(FVector(3340.f, Y, 395.f), FVector(110.f, 110.f, 24.f), FRotator::ZeroRotator,
			FLinearColor(0.11f, 0.10f, 0.09f), TEXT("Surface:Stone"));
	}

	// Corridor behind the gate
	AddBox(FVector(3700.f, 0.f, 6.f), FVector(900.f, 340.f, 12.f), FRotator::ZeroRotator,
		FLinearColor(0.05f, 0.048f, 0.046f), TEXT("Surface:Stone"));
	AddBox(FVector(3700.f, -170.f, 240.f), FVector(900.f, 20.f, 480.f), FRotator::ZeroRotator,
		FLinearColor(0.05f, 0.048f, 0.046f), TEXT("Surface:Stone"));
	AddBox(FVector(3700.f, 170.f, 240.f), FVector(900.f, 20.f, 480.f), FRotator::ZeroRotator,
		FLinearColor(0.05f, 0.048f, 0.046f), TEXT("Surface:Stone"));
	AddBox(FVector(3700.f, 0.f, 485.f), FVector(900.f, 380.f, 20.f), FRotator::ZeroRotator,
		FLinearColor(0.045f, 0.043f, 0.042f), TEXT("Surface:Stone"));
	AddLight(FVector(3560.f, 0.f, 260.f), FLinearColor(0.35f, 0.5f, 0.9f), 180.f, 600.f, false);

	// Gate door (reward of the puzzle, also openable with the crypt key)
	FTransform GateTransform(FRotator::ZeroRotator, FVector(3200.f, 0.f, 0.f));
	ADivestanDoor* Gate = GetWorld()->SpawnActorDeferred<ADivestanDoor>(ADivestanDoor::StaticClass(), GateTransform, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Gate)
	{
		Gate->DoorWidth = Gap;
		Gate->bLocked = true;
		Gate->RequiredKey = EDivestanItem::KeyCrypt;
		Gate->LockedText = NSLOCTEXT("DivestanWorld", "GateLocked", "درِ دخمه با نقشی سیاه قفل شده است.");
		Gate->Rename(TEXT("ShrineGate"));
		Gate->FinishSpawning(GateTransform);
	}

	// Puzzle controller
	Puzzle = GetWorld()->SpawnActor<ADivestanPuzzleController>(ADivestanPuzzleController::StaticClass(),
		FVector(2950.f, 0.f, 0.f), FRotator::ZeroRotator);
	if (Puzzle)
	{
		Puzzle->CorrectOrder = { 1, 2, 0 };
		Puzzle->RewardDoor = Gate;
		Puzzle->SolvedObjective = NSLOCTEXT("DivestanWorld", "PuzzleObj", "درِ دخمه گشوده شد. به تاریکی پایین برو.");
	}

	// Three braziers, right-to-left reading order is 0..2
	for (int32 i = 0; i < 3; ++i)
	{
		FTransform BrazierTransform(FRotator::ZeroRotator, FVector(2900.f, -350.f + i * 350.f, 0.f));
		ADivestanBrazier* Brazier = GetWorld()->SpawnActorDeferred<ADivestanBrazier>(ADivestanBrazier::StaticClass(), BrazierTransform,
			this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Brazier)
		{
			Brazier->OrderIndex = i;
			Brazier->Puzzle = Puzzle;
			Brazier->Rename(*FString::Printf(TEXT("Brazier_%d"), i));
			Brazier->FinishSpawning(BrazierTransform);
			if (Puzzle)
			{
				Puzzle->RegisterBrazier(Brazier);
			}
		}
	}

	if (Puzzle)
	{
		Puzzle->RestoreState();
	}

	// Stone tablet with the riddle
	FTransform NoteTransform(FRotator(0.f, 0.f, 0.f), FVector(2980.f, -700.f, 120.f));
	ADivestanNote* Note = GetWorld()->SpawnActorDeferred<ADivestanNote>(ADivestanNote::StaticClass(), NoteTransform, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Note)
	{
		Note->Mesh->SetWorldScale3D(FVector(0.9f, 0.7f, 0.06f));
		Note->Title = NSLOCTEXT("DivestanWorld", "TabletTitle", "سنگ‌نوشتهٔ دروازه");
		Note->Body = NSLOCTEXT("DivestanWorld", "TabletBody",
			"سه آتشدان، سه نگهبان خواب‌آلود.\n\n"
			"نخست آتشِ میان، که راه را می‌بیند.\n"
			"سپس آتشِ راست، که راه را می‌شمارد.\n"
			"و آخر آتشِ چپ، که راه را می‌بندد.\n\n"
			"هر که ترتیب را نداند، شعله‌ها را خاموش می‌بیند و شب دوباره از نو آغاز می‌شود.");
		Note->NewObjective = NSLOCTEXT("DivestanWorld", "TabletObjective", "سه آتشدان را به ترتیب سنگ‌نوشته برافروز.");
		Note->Rename(TEXT("Note_Tablet"));
		Note->FinishSpawning(NoteTransform);
	}

	// Ending trigger inside the crypt
	FTransform EndTransform(FRotator::ZeroRotator, FVector(3850.f, 0.f, 100.f));
	ADivestanObjectiveTrigger* EndTrigger = GetWorld()->SpawnActorDeferred<ADivestanObjectiveTrigger>(
		ADivestanObjectiveTrigger::StaticClass(), EndTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (EndTrigger)
	{
		EndTrigger->Trigger->SetBoxExtent(FVector(220.f, 150.f, 140.f));
		EndTrigger->Objective = NSLOCTEXT("DivestanWorld", "EndObjective", "پایان نمونهٔ اولیه — ادامهٔ داستان در نسخهٔ کامل.");
		EndTrigger->Message = NSLOCTEXT("DivestanWorld", "EndMessage", "پایین‌تر، جایی که هوا سنگین می‌شود، صدایی شبیه نفس کشیدن زمین می‌آید...");
		EndTrigger->FlagKey = TEXT("ReachedCrypt");
		EndTrigger->Rename(TEXT("Trigger_CryptEnd"));
		EndTrigger->FinishSpawning(EndTransform);
	}
}

void ADivestanWorldBuilder::SpawnGameplayProps()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// ---- Houses ----------------------------------------------------------
	struct FHouseDef
	{
		FVector Center;
		FVector2D Size;
		float Height;
		bool bDoorNegativeY;
		bool bLocked;
		EDivestanItem Key;
		FName Name;
		FLinearColor Color;
	};

	const FHouseDef Houses[] =
	{
		{ FVector(-2400.f, -800.f, 0.f), { 760.f, 640.f }, 340.f, true,  false, EDivestanItem::None,     TEXT("House_Safe"),    FLinearColor(0.15f, 0.115f, 0.082f) },
		{ FVector(-1300.f,  800.f, 0.f), { 700.f, 620.f }, 320.f, false, false, EDivestanItem::None,     TEXT("House_Baker"),   FLinearColor(0.17f, 0.13f, 0.095f) },
		{ FVector( -350.f, -800.f, 0.f), { 720.f, 640.f }, 330.f, true,  false, EDivestanItem::None,     TEXT("House_Elder"),   FLinearColor(0.14f, 0.11f, 0.08f) },
		{ FVector(  650.f,  800.f, 0.f), { 780.f, 660.f }, 360.f, false, true,  EDivestanItem::KeyVillage, TEXT("House_Locked"), FLinearColor(0.19f, 0.145f, 0.10f) },
		{ FVector( 1750.f, -800.f, 0.f), { 700.f, 620.f }, 320.f, true,  false, EDivestanItem::None,     TEXT("House_Weaver"),  FLinearColor(0.15f, 0.12f, 0.09f) },
		{ FVector( 2550.f,  800.f, 0.f), { 720.f, 640.f }, 330.f, false, false, EDivestanItem::None,     TEXT("House_Empty"),   FLinearColor(0.13f, 0.105f, 0.08f) },
	};

	for (const FHouseDef& House : Houses)
	{
		BuildHouse(House.Center, House.Size, House.Height, House.bDoorNegativeY, House.Color, House.bLocked, House.Key, House.Name);
	}

	// ---- Safe zone in the first house -----------------------------------
	if (ADivestanSafeZone* Safe = World->SpawnActor<ADivestanSafeZone>(ADivestanSafeZone::StaticClass(),
		FVector(-2400.f, -800.f, 110.f), FRotator::ZeroRotator))
	{
		Safe->ZoneName = NSLOCTEXT("DivestanWorld", "SafeName", "خانهٔ چراغ‌دار");
	}

	// ---- Pickups ---------------------------------------------------------
	auto SpawnPickup = [this, World](EDivestanItem Item, int32 Count, const FVector& Location, const TCHAR* Name, bool bKeep = false)
	{
		FTransform Transform(FRotator::ZeroRotator, Location);
		ADivestanPickup* Pickup = World->SpawnActorDeferred<ADivestanPickup>(ADivestanPickup::StaticClass(), Transform, this, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Pickup)
		{
			Pickup->Item = Item;
			Pickup->Count = Count;
			Pickup->bKeepInWorld = bKeep;
			Pickup->Rename(Name);
			Pickup->FinishSpawning(Transform);
		}
	};

	SpawnPickup(EDivestanItem::Battery, 1, FVector(-3120.f, 360.f, 62.f), TEXT("Pickup_Battery_Road"));
	SpawnPickup(EDivestanItem::Battery, 1, FVector(-1310.f, 790.f, 120.f), TEXT("Pickup_Battery_Baker"));
	SpawnPickup(EDivestanItem::Battery, 1, FVector(2650.f, 300.f, 62.f), TEXT("Pickup_Battery_Shrine"));

	SpawnPickup(EDivestanItem::Medicine, 1, FVector(-2320.f, -790.f, 120.f), TEXT("Pickup_Medicine_Safe"));
	SpawnPickup(EDivestanItem::Medicine, 1, FVector(1810.f, -790.f, 120.f), TEXT("Pickup_Medicine_Weaver"));

	SpawnPickup(EDivestanItem::Lockpick, 1, FVector(-1260.f, 735.f, 120.f), TEXT("Pickup_Lockpick_Baker"));

	SpawnPickup(EDivestanItem::KeyVillage, 1, FVector(-180.f, -745.f, 96.f), TEXT("Pickup_KeyVillage"));
	SpawnPickup(EDivestanItem::KeyCrypt, 1, FVector(822.f, 760.f, 96.f), TEXT("Pickup_KeyCrypt"));

	SpawnPickup(EDivestanItem::Stone, 3, FVector(-3050.f, -420.f, 30.f), TEXT("Pickup_Stones_Road"));
	SpawnPickup(EDivestanItem::Stone, 2, FVector(2050.f, 420.f, 30.f), TEXT("Pickup_Stones_Shrine"));
	SpawnPickup(EDivestanItem::OilFlask, 2, FVector(2880.f, 640.f, 30.f), TEXT("Pickup_Oil_Shrine"));

	// ---- Notes -----------------------------------------------------------
	auto SpawnNote = [this, World](const FVector& Location, const TCHAR* Name, const FText& Title, const FText& Body, const FText& Objective = FText::GetEmpty())
	{
		FTransform Transform(FRotator(0.f, 0.f, 0.f), Location);
		ADivestanNote* Note = World->SpawnActorDeferred<ADivestanNote>(ADivestanNote::StaticClass(), Transform, this, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Note)
		{
			Note->Title = Title;
			Note->Body = Body;
			Note->NewObjective = Objective;
			Note->Rename(Name);
			Note->FinishSpawning(Transform);
		}
	};

	SpawnNote(FVector(-3130.f, 250.f, 63.f), TEXT("Note_Start"),
		NSLOCTEXT("DivestanWorld", "NoteStartTitle", "تکه‌ای از دفتر دهدار"),
		NSLOCTEXT("DivestanWorld", "NoteStartBody",
			"باران که بند آمد، همه رفتند. گفتند از کوه صدایی می‌آید که مثل ساییدن سنگ بر سنگ است.\n\n"
			"من نرفتم. چراغ‌ها را روشن گذاشتم تا اگر کسی برگشت، راه را گم نکند.\n\n"
			"اگر این را می‌خوانی، چراغ‌قوه‌ات را کم‌مصرف کن. بعضی چیزها نور را دوست دارند، بعضی دیگر... نور را می‌شنوند."),
		NSLOCTEXT("DivestanWorld", "NoteStartObj", "روستا را بگرد؛ کلید خانهٔ بزرگ را پیدا کن."));

	SpawnNote(FVector(-1310.f, 810.f, 63.f), TEXT("Note_Baker"),
		NSLOCTEXT("DivestanWorld", "NoteBakerTitle", "نامهٔ نانوا"),
		NSLOCTEXT("DivestanWorld", "NoteBakerBody",
			"تنور سرد است. سه شب است که کسی برای نان نیامده.\n\n"
			"دخترم می‌گفت در تاریکی، جلوی خانهٔ بزرگ، چیزی ایستاده که نفس نمی‌کشد.\n"
			"من که چیزی ندیدم؛ فقط وقتی چراغ را خاموش کردم، شنیدم که چیزی نفس کشید.\n\n"
			"کلید خانهٔ بزرگ را زیر سنگِ کنار چاه گذاشته‌ام. اگر برگشتم، می‌دانم کجاست."));

	SpawnNote(FVector(-285.f, -760.f, 100.f), TEXT("Note_Elder"),
		NSLOCTEXT("DivestanWorld", "NoteElderTitle", "وصیت پیر ده"),
		NSLOCTEXT("DivestanWorld", "NoteElderBody",
			"درِ دخمه را با آتش می‌گشایند، نه با کلید. کلید فقط برای آن است که کسی زودتر از موعد پایین نرود.\n\n"
			"اگر شعله‌ها را به ترتیبِ سنگ‌نوشته روشن کنی، در به تو روی خوش نشان می‌دهد.\n"
			"اگر نه، شعله‌ها را می‌بلعد و باید از نو شروع کنی.\n\n"
			"و اگر صدای دویدن شنیدی، ندوید. بدو که فقط وقتی می‌دوی، می‌فهمد کجایی."),
		NSLOCTEXT("DivestanWorld", "NoteElderObj", "کلید دخمه در خانهٔ بزرگ است یا راهی از دل سه آتشدان می‌گذرد."));

	SpawnNote(FVector(-2400.f, -700.f, 120.f), TEXT("Note_Safe"),
		NSLOCTEXT("DivestanWorld", "NoteSafeTitle", "یادداشت روی دیوار"),
		NSLOCTEXT("DivestanWorld", "NoteSafeBody",
			"این خانه هنوز بوی نان می‌دهد.\n\n"
			"هر بار که به اینجا برگردی، نفسی تازه می‌کنی و پیشرفتت ذخیره می‌شود.\n"
			"در تاریکی، «خانهٔ چراغ‌دار» را با نور زردش پیدا کن."));

	// ---- Objective triggers ---------------------------------------------
	FTransform EntranceTransform(FRotator::ZeroRotator, FVector(-2600.f, 0.f, 110.f));
	ADivestanObjectiveTrigger* Entrance = World->SpawnActorDeferred<ADivestanObjectiveTrigger>(
		ADivestanObjectiveTrigger::StaticClass(), EntranceTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Entrance)
	{
		Entrance->Trigger->SetBoxExtent(FVector(260.f, 700.f, 220.f));
		Entrance->Objective = NSLOCTEXT("DivestanWorld", "EntranceObjective", "روستا را بگرد؛ کلید خانهٔ بزرگ یا راهی به دخمه پیدا کن.");
		Entrance->Message = NSLOCTEXT("DivestanWorld", "EntranceMessage", "روستای خاموش. هیچ سگی پارس نمی‌کند. هیچ چراغی جز یکی، در دور دست، روشن نیست.");
		Entrance->FlagKey = TEXT("EnteredVillage");
		Entrance->Rename(TEXT("Trigger_Entrance"));
		Entrance->FinishSpawning(EntranceTransform);
	}
}

void ADivestanWorldBuilder::EnsurePlayerStart()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), FVector(-3350.f, 0.f, 130.f), FRotator(0.f, 0.f, 0.f), Params);
	UE_LOG(LogDivestan, Log, TEXT("No PlayerStart found; spawned default start."));
}

void ADivestanWorldBuilder::SpawnCreature()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UClass* Class = CreatureClass ? CreatureClass.Get() : ADivestanCreatureBase::StaticClass();

	FTransform SpawnTransform(FRotator(0.f, 180.f, 0.f), FVector(2350.f, 140.f, 130.f));
	ADivestanCreatureBase* Creature = World->SpawnActorDeferred<ADivestanCreatureBase>(Class, SpawnTransform, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Creature)
	{
		return;
	}

	Creature->CreatureName = NSLOCTEXT("DivestanWorld", "CreatureName", "آل");
	Creature->BodyScale = 1.05f;
	Creature->BodyColor = FLinearColor(0.028f, 0.024f, 0.022f);
	Creature->EyeColor = FLinearColor(0.95f, 0.18f, 0.05f);
	Creature->PatrolSpeed = 135.f;
	Creature->InvestigateSpeed = 205.f;
	Creature->ChaseSpeed = 340.f;
	Creature->SightRadius = 1450.f;
	Creature->HearingRange = 3000.f;
	Creature->AttackDamage = 32.f;
	Creature->Rename(TEXT("Creature_Al"));
	Creature->FinishSpawning(SpawnTransform);

	Creature->AddPatrolPoint(FVector(-1900.f, 0.f, 130.f));
	Creature->AddPatrolPoint(FVector(-700.f, 180.f, 130.f));
	Creature->AddPatrolPoint(FVector(500.f, 0.f, 130.f));
	Creature->AddPatrolPoint(FVector(1700.f, -180.f, 130.f));
	Creature->AddPatrolPoint(FVector(500.f, -260.f, 130.f));
	Creature->AddPatrolPoint(FVector(-700.f, 260.f, 130.f));

	if (const UDivestanSaveSubsystem* Save = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDivestanSaveSubsystem>() : nullptr)
	{
		Creature->ApplyDifficulty(Save->GetSettings().Difficulty);
	}

	UE_LOG(LogDivestan, Log, TEXT("Creature spawned with patrol route."));
}
