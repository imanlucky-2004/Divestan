#include "DivestanCreatureBase.h"

#include "DivestanAIController.h"
#include "DivestanCharacter.h"
#include "DivestanHealthComponent.h"
#include "DivestanPlayerController.h"
#include "DivestanAssets.h"
#include "Divestan.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavMesh/RecastNavMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"

ADivestanCreatureBase::ADivestanCreatureBase()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(46.f, 118.f);

	AIControllerClass = ADivestanAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 260.f, 0.f);
	Move->MaxWalkSpeed = PatrolSpeed;
	Move->BrakingDecelerationWalking = 1600.f;
	Move->NavAgentProps.AgentRadius = 46.f;
	Move->NavAgentProps.AgentHeight = 236.f;

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetMobility(EComponentMobility::Movable);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetGenerateOverlapEvents(false);
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, 0.f));
	BodyMesh->SetRelativeScale3D(FVector(0.72f, 0.72f, 2.24f));

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	HeadMesh->SetupAttachment(GetCapsuleComponent());
	HeadMesh->SetMobility(EComponentMobility::Movable);
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeadMesh->SetGenerateOverlapEvents(false);
	HeadMesh->SetRelativeLocation(FVector(18.f, 0.f, 96.f));
	HeadMesh->SetRelativeScale3D(FVector(0.52f, 0.46f, 0.56f));

	LeftArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftArm"));
	LeftArm->SetupAttachment(GetCapsuleComponent());
	LeftArm->SetMobility(EComponentMobility::Movable);
	LeftArm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LeftArm->SetRelativeLocation(FVector(6.f, -44.f, 10.f));
	LeftArm->SetRelativeScale3D(FVector(0.12f, 0.12f, 1.15f));

	RightArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightArm"));
	RightArm->SetupAttachment(GetCapsuleComponent());
	RightArm->SetMobility(EComponentMobility::Movable);
	RightArm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RightArm->SetRelativeLocation(FVector(6.f, 44.f, 10.f));
	RightArm->SetRelativeScale3D(FVector(0.12f, 0.12f, 1.15f));

	EyeGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("EyeGlow"));
	EyeGlow->SetupAttachment(GetCapsuleComponent());
	EyeGlow->SetMobility(EComponentMobility::Movable);
	EyeGlow->SetRelativeLocation(FVector(34.f, 0.f, 102.f));
	EyeGlow->SetIntensity(45.f);
	EyeGlow->SetAttenuationRadius(320.f);
	EyeGlow->SetLightColor(EyeColor);
	EyeGlow->SetCastShadows(false);

	BreathAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("Breath"));
	BreathAudio->SetupAttachment(GetCapsuleComponent());
	BreathAudio->SetRelativeLocation(FVector(10.f, 0.f, 100.f));
	BreathAudio->bAutoActivate = false;
	BreathAudio->bAllowSpatialization = true;
	BreathAudio->bOverrideAttenuation = true;
	BreathAudio->AttenuationOverrides.bAttenuate = true;
	BreathAudio->AttenuationOverrides.bSpatialize = true;
	BreathAudio->AttenuationOverrides.FalloffDistance = 2400.f;
	BreathAudio->AttenuationOverrides.AttenuationShapeExtents = FVector(350.f, 0.f, 0.f);

	CreatureName = NSLOCTEXT("DivestanCreature", "Al", "آل");
}

void ADivestanCreatureBase::BeginPlay()
{
	Super::BeginPlay();

	BodyMesh->SetStaticMesh(UDivestanAssets::Cylinder());
	HeadMesh->SetStaticMesh(UDivestanAssets::Sphere());
	LeftArm->SetStaticMesh(UDivestanAssets::Cylinder());
	RightArm->SetStaticMesh(UDivestanAssets::Cylinder());

	if (UMaterialInstanceDynamic* BodyMat = UDivestanAssets::MakeTintedMaterial(this, BodyColor, 0.72f))
	{
		BodyMesh->SetMaterial(0, BodyMat);
		HeadMesh->SetMaterial(0, BodyMat);
		LeftArm->SetMaterial(0, BodyMat);
		RightArm->SetMaterial(0, BodyMat);
	}

	if (EyeGlow)
	{
		EyeGlow->SetLightColor(EyeColor);
	}

	SetActorScale3D(FVector(BodyScale));

	if (BreathAudio)
	{
		if (USoundBase* Breath = UDivestanAssets::CreatureBreathLoop())
		{
			BreathAudio->SetSound(Breath);
			BreathAudio->Play();
		}
	}

	FindPlayer();
	EnterState(ECreatureState::Idle, GetActorLocation());

	UE_LOG(LogDivestan, Log, TEXT("%s woke up at %s (%d patrol points)"),
		*CreatureName.ToString(), *GetActorLocation().ToCompactString(), PatrolPoints.Num());
}

ADivestanCharacter* ADivestanCreatureBase::FindPlayer()
{
	if (!Player || !IsValid(Player))
	{
		Player = Cast<ADivestanCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	}
	return Player;
}

ADivestanAIController* ADivestanCreatureBase::GetCreatureController() const
{
	return Cast<ADivestanAIController>(GetController());
}

void ADivestanCreatureBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!FindPlayer() || Player->bDead)
	{
		if (State != ECreatureState::Idle)
		{
			EnterState(ECreatureState::Idle, GetActorLocation());
		}
		if (BreathAudio && BreathAudio->IsPlaying())
		{
			BreathAudio->SetVolumeMultiplier(0.35f);
		}
		return;
	}

	TickBrain(DeltaSeconds);
	UpdateProceduralAnimation(DeltaSeconds, GetVelocity().Size2D());
}

bool ADivestanCreatureBase::CanSeePlayer() const
{
	if (!Player || Player->bDead || !GetWorld())
	{
		return false;
	}

	const FVector EyeLocation = GetActorLocation() + FVector(0.f, 0.f, 110.f) + GetActorForwardVector() * 22.f;
	const FVector TargetLocation = Player->GetActorLocation() + FVector(0.f, 0.f, 60.f);
	const FVector ToPlayer = TargetLocation - EyeLocation;
	const float Distance = ToPlayer.Size();

	float EffectiveSight = SightRadius;
	if (Player->GetCharacterMovement() && Player->GetCharacterMovement()->IsCrouching())
	{
		EffectiveSight *= 0.78f;
	}
	if (Player->IsFlashlightOn() && bSensitiveToLight)
	{
		EffectiveSight *= 1.18f;
	}

	if (Distance > EffectiveSight || Distance < 1.f)
	{
		return false;
	}

	const FVector Direction = ToPlayer / Distance;
	const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(SightHalfAngle));
	if (FVector::DotProduct(GetActorForwardVector(), Direction) < CosHalfAngle)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(DivestanCreatureSight), false, this);
	Params.AddIgnoredActor(this);
	FHitResult Hit;
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, EyeLocation, TargetLocation, ECC_Visibility, Params);
	if (bBlocked && Hit.GetActor() != Player)
	{
		return false;
	}

	return true;
}

void ADivestanCreatureBase::TickBrain(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	StateTimer += DeltaSeconds;

	// If navigation data is unavailable (empty map, runtime volume), fall back
	// to direct steering so the prototype stays playable.
	if (bDirectMove && State != ECreatureState::Idle && State != ECreatureState::Attack)
	{
		const FVector Direction = (DirectMoveTarget - GetActorLocation()).GetSafeNormal2D();
		if (!Direction.IsNearlyZero())
		{
			AddMovementInput(Direction, 1.f);
		}
	}

	const bool bSees = CanSeePlayer();

	if (bSees)
	{
		float Rate = DetectionBuildRate;
		if (Player->GetCharacterMovement() && Player->GetCharacterMovement()->IsCrouching())
		{
			Rate *= 0.62f;
		}
		if (Player->IsFlashlightOn() && bSensitiveToLight)
		{
			Rate *= 1.22f;
		}

		Detection = FMath::Clamp(Detection + Rate * DeltaSeconds, 0.f, 1.f);
		LastSeenTime = Now;
		LastKnownPlayerLocation = Player->GetActorLocation();

		if (Detection >= 1.f && State != ECreatureState::Chase && State != ECreatureState::Attack)
		{
			EnterState(ECreatureState::Chase, LastKnownPlayerLocation);
		}
	}
	else
	{
		Detection = FMath::Clamp(Detection - DetectionDecayRate * DeltaSeconds, 0.f, 1.f);
	}

	if (State == ECreatureState::Chase && !bSees && (Now - LastSeenTime) > LoseSightTime)
	{
		EnterState(ECreatureState::Search, LastKnownPlayerLocation);
	}

	if (State == ECreatureState::Attack && !bAttackPending && Now >= NextAttackTime)
	{
		EnterState(bSees ? ECreatureState::Chase : ECreatureState::Search, LastKnownPlayerLocation);
	}

	switch (State)
	{
	case ECreatureState::Idle:
	{
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			Move->MaxWalkSpeed = 0.f;
		}
		if (bSees && Detection > 0.05f)
		{
			if (ADivestanAIController* AI = GetCreatureController())
			{
				AI->SetFocus(Player);
			}
		}
		if (StateTimer > IdleTime)
		{
			EnterState(PatrolPoints.Num() > 0 ? ECreatureState::Patrol : ECreatureState::Idle, GetActorLocation());
		}
		break;
	}
	case ECreatureState::Patrol:
	{
		if (PatrolPoints.Num() == 0)
		{
			EnterState(ECreatureState::Idle, GetActorLocation());
			break;
		}

		const FVector Point = PatrolPoints[PatrolIndex];
		MoveToTarget(Point);

		const float Dist = FVector::Dist2D(GetActorLocation(), Point);
		if (Dist < 130.f)
		{
			if (StateTimer > 1.6f)
			{
				PatrolIndex = (PatrolIndex + 1) % PatrolPoints.Num();
				StateTimer = 0.f;
			}
		}
		if (bSees && Detection > 0.35f)
		{
			// Stare at the player before committing; this is the player's warning.
			if (ADivestanAIController* AI = GetCreatureController())
			{
				AI->SetFocus(Player);
			}
		}
		break;
	}
	case ECreatureState::Investigate:
	{
		MoveToTarget(LastKnownPlayerLocation);
		if (FVector::Dist2D(GetActorLocation(), LastKnownPlayerLocation) < 160.f || StateTimer > 9.f)
		{
			EnterState(ECreatureState::Search, LastKnownPlayerLocation);
		}
		break;
	}
	case ECreatureState::Search:
	{
		if (SearchEndTime <= 0.f)
		{
			SearchEndTime = Now + SearchTime;
			PickSearchPoint();
		}

		if (Now >= SearchEndTime)
		{
			LastKnownPlayerLocation = FVector::ZeroVector;
			EnterState(ECreatureState::Return, GetActorLocation());
			break;
		}

		if (StateTimer > 2.2f)
		{
			StateTimer = 0.f;
			PickSearchPoint();
		}
		break;
	}
	case ECreatureState::Chase:
	{
		if (bSees)
		{
			LastKnownPlayerLocation = Player->GetActorLocation();
		}
		MoveToTarget(LastKnownPlayerLocation);

		if (ADivestanAIController* AI = GetCreatureController())
		{
			AI->SetFocus(Player);
		}

		const float Dist = FVector::Dist(GetActorLocation(), Player->GetActorLocation());
		if (Dist <= AttackRange && bSees && Now >= NextAttackTime)
		{
			EnterState(ECreatureState::Attack, Player->GetActorLocation());
		}
		break;
	}
	case ECreatureState::Attack:
	{
		if (UCharacterMovementComponent* Move = GetCharacterMovement())
		{
			Move->StopMovementImmediately();
		}
		if (ADivestanAIController* AI = GetCreatureController())
		{
			AI->SetFocus(Player);
		}
		break;
	}
	case ECreatureState::Return:
	{
		if (PatrolPoints.Num() == 0)
		{
			EnterState(ECreatureState::Idle, GetActorLocation());
			break;
		}

		int32 Nearest = 0;
		float Best = TNumericLimits<float>::Max();
		for (int32 i = 0; i < PatrolPoints.Num(); ++i)
		{
			const float D = FVector::DistSquared2D(GetActorLocation(), PatrolPoints[i]);
			if (D < Best)
			{
				Best = D;
				Nearest = i;
			}
		}
		PatrolIndex = Nearest;
		MoveToTarget(PatrolPoints[Nearest]);

		if (FVector::Dist2D(GetActorLocation(), PatrolPoints[Nearest]) < 150.f || StateTimer > 20.f)
		{
			PatrolIndex = (Nearest + 1) % PatrolPoints.Num();
			EnterState(ECreatureState::Patrol, GetActorLocation());
		}
		break;
	}
	default:
		break;
	}

	if (Detection > 0.55f && State == ECreatureState::Patrol && !bSees)
	{
		// Something is wrong; growl faintly so the player knows they were heard.
		if (FMath::FRand() < DeltaSeconds * 0.25f)
		{
			PlayGrowl(0.35f, 0.85f);
		}
	}
}

void ADivestanCreatureBase::EnterState(ECreatureState NewState, const FVector& Target)
{
	if (State == NewState)
	{
		return;
	}

	State = NewState;
	StateTimer = 0.f;

	if (ADivestanAIController* AI = GetCreatureController())
	{
		if (NewState != ECreatureState::Chase && NewState != ECreatureState::Attack)
		{
			AI->ClearFocus(EAIFocusPriority::Gameplay);
		}
	}

	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (Move)
	{
		switch (NewState)
		{
		case ECreatureState::Chase:       Move->MaxWalkSpeed = ChaseSpeed; break;
		case ECreatureState::Investigate: Move->MaxWalkSpeed = InvestigateSpeed; break;
		case ECreatureState::Search:      Move->MaxWalkSpeed = InvestigateSpeed; break;
		case ECreatureState::Return:      Move->MaxWalkSpeed = PatrolSpeed; break;
		case ECreatureState::Patrol:      Move->MaxWalkSpeed = PatrolSpeed; break;
		case ECreatureState::Attack:      Move->MaxWalkSpeed = 0.f; break;
		default:                          Move->MaxWalkSpeed = PatrolSpeed; break;
		}
	}

	switch (NewState)
	{
	case ECreatureState::Chase:
		PlayGrowl(0.9f, 0.72f);
		break;
	case ECreatureState::Investigate:
		PlayGrowl(0.4f, 0.9f);
		break;
	case ECreatureState::Attack:
		StartAttack();
		break;
	case ECreatureState::Search:
		SearchEndTime = 0.f;
		break;
	default:
		break;
	}

	UE_LOG(LogDivestan, Verbose, TEXT("%s -> state %s"), *GetNameSafe(this), *GetStateText().ToString());
}

void ADivestanCreatureBase::MoveToTarget(const FVector& Target)
{
	if (ADivestanAIController* AI = GetCreatureController())
	{
		// Avoid re-issuing the same path every frame.
		if (!bDirectMove && FVector::DistSquared(DirectMoveTarget, Target) < 400.f && AI->GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			return;
		}

		DirectMoveTarget = Target;

		FAIMoveRequest Request(Target);
		Request.SetUsePathfinding(true);
		Request.SetAcceptanceRadius(70.f);
		Request.SetAllowPartialPath(true);
		Request.SetProjectGoalLocation(true);
		const FPathFollowingRequestResult Result = AI->MoveTo(Request);
		bDirectMove = (Result.Code == EPathFollowingRequestResult::Failed);
	}
	else
	{
		DirectMoveTarget = Target;
		bDirectMove = true;
	}
}

void ADivestanCreatureBase::OnHeardNoise(const FVector& Location, float Loudness, AActor* Source)
{
	UWorld* World = GetWorld();
	if (!World || !Player)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	if (Now - LastHeardTime < 0.35f)
	{
		return;
	}
	LastHeardTime = Now;

	if (State == ECreatureState::Attack)
	{
		return;
	}

	if (State == ECreatureState::Chase)
	{
		// While chasing, only a very loud distraction away from the player works.
		if (Loudness > 1.6f && FVector::Dist(Location, Player->GetActorLocation()) > 400.f)
		{
			LastKnownPlayerLocation = Location;
		}
		return;
	}

	if (Loudness * HearingSensitivity < 0.22f)
	{
		return;
	}

	const FVector Jitter(FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-90.f, 90.f), 0.f);
	LastKnownPlayerLocation = Location + Jitter;
	EnterState(ECreatureState::Investigate, LastKnownPlayerLocation);
	UE_LOG(LogDivestan, Verbose, TEXT("%s heard noise %.2f at %s"), *GetNameSafe(this), Loudness, *Location.ToCompactString());
}

void ADivestanCreatureBase::PickSearchPoint()
{
	FNavLocation Result;
	if (UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(GetWorld()))
	{
		if (Nav->GetRandomReachablePointInRadius(LastKnownPlayerLocation, SearchRadius, Result))
		{
			MoveToTarget(Result.Location);
			return;
		}
	}
	MoveToTarget(LastKnownPlayerLocation);
}

void ADivestanCreatureBase::StartAttack()
{
	if (bAttackPending || !Player)
	{
		return;
	}
	bAttackPending = true;
	PlayGrowl(1.f, 0.55f);

	// Long, readable wind-up. The player can break line of sight and escape.
	GetWorldTimerManager().SetTimer(AttackTimer, this, &ADivestanCreatureBase::PerformAttack, AttackWindup, false);
}

void ADivestanCreatureBase::PerformAttack()
{
	bAttackPending = false;

	if (!Player || Player->bDead)
	{
		EnterState(ECreatureState::Idle, GetActorLocation());
		return;
	}

	const float Dist = FVector::Dist(GetActorLocation(), Player->GetActorLocation());
	const FVector ToPlayer = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	const bool bInFront = FVector::DotProduct(GetActorForwardVector(), ToPlayer) > 0.2f;

	if (Dist <= AttackRange * 1.15f && bInFront)
	{
		if (UDivestanHealthComponent* Health = Player->GetHealthComponent())
		{
			Health->ApplyDamage(AttackDamage, this);
		}
		if (USoundBase* Impact = UDivestanAssets::Impact())
		{
			UGameplayStatics::PlaySoundAtLocation(this, Impact, Player->GetActorLocation(), 1.f, 0.55f);
		}
		if (ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(Player->GetController()))
		{
			PC->ShowSubtitle(NSLOCTEXT("DivestanCreature", "Hit", "چنگال‌هایش پوستت را می‌شکافد!"), 2.5f);
		}
		UE_LOG(LogDivestan, Warning, TEXT("%s hit the player for %.0f"), *GetNameSafe(this), AttackDamage);
	}

	NextAttackTime = GetWorld()->GetTimeSeconds() + AttackCooldown;
	EnterState(CanSeePlayer() ? ECreatureState::Chase : ECreatureState::Search, LastKnownPlayerLocation);
}

void ADivestanCreatureBase::FinishAttack()
{
	bAttackPending = false;
	NextAttackTime = GetWorld()->GetTimeSeconds() + AttackCooldown;
}

void ADivestanCreatureBase::UpdateProceduralAnimation(float DeltaSeconds, float Speed)
{
	AnimTime += DeltaSeconds;

	const bool bMoving = Speed > 15.f;
	const float Bob = bMoving ? FMath::Sin(AnimTime * 7.5f) * 5.f : FMath::Sin(AnimTime * 1.4f) * 1.2f;

	if (BodyMesh)
	{
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, Bob));
	}
	if (HeadMesh)
	{
		const float HeadTilt = FMath::Sin(AnimTime * 1.1f) * (State == ECreatureState::Chase ? 10.f : 3.f);
		HeadMesh->SetRelativeRotation(FRotator(HeadTilt, bMoving ? FMath::Sin(AnimTime * 7.5f) * 4.f : 0.f, 0.f));
	}
	if (LeftArm && RightArm)
	{
		const float Sway = bMoving ? FMath::Sin(AnimTime * 7.5f) * 26.f : FMath::Sin(AnimTime * 1.3f) * 5.f;
		LeftArm->SetRelativeRotation(FRotator(Sway, 0.f, -6.f));
		RightArm->SetRelativeRotation(FRotator(-Sway, 0.f, 6.f));
	}
	if (EyeGlow)
	{
		EyeGlow->SetIntensity(35.f + Detection * 150.f + FMath::PerlinNoise1D(AnimTime * 2.6f) * 12.f);
	}
	if (BreathAudio && BreathAudio->IsPlaying())
	{
		const float TargetVolume = State == ECreatureState::Chase ? 1.35f : (State == ECreatureState::Attack ? 1.6f : 0.7f);
		BreathAudio->SetVolumeMultiplier(FMath::FInterpTo(BreathAudio->VolumeMultiplier, TargetVolume, DeltaSeconds, 2.5f));
	}
}

void ADivestanCreatureBase::PlayGrowl(float Volume, float Pitch)
{
	if (USoundBase* Growl = UDivestanAssets::Growl())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Growl, GetActorLocation(), Volume, Pitch);
	}
}

void ADivestanCreatureBase::AddPatrolPoint(const FVector& Point)
{
	PatrolPoints.Add(Point);
}

void ADivestanCreatureBase::ApplyDifficulty(EDivestanDifficulty Difficulty)
{
	float SpeedScale = 1.f;
	float DamageScale = 1.f;
	float SenseScale = 1.f;

	switch (Difficulty)
	{
	case EDivestanDifficulty::Story:
		SpeedScale = 0.78f;
		DamageScale = 0.6f;
		SenseScale = 0.85f;
		break;
	case EDivestanDifficulty::Nightmare:
		SpeedScale = 1.12f;
		DamageScale = 1.4f;
		SenseScale = 1.12f;
		break;
	default:
		break;
	}

	PatrolSpeed *= SpeedScale;
	InvestigateSpeed *= SpeedScale;
	ChaseSpeed *= SpeedScale;
	AttackDamage *= DamageScale;
	SightRadius *= SenseScale;
	HearingRange *= SenseScale;
	DetectionBuildRate *= SenseScale;
}

FText ADivestanCreatureBase::GetStateText() const
{
	switch (State)
	{
	case ECreatureState::Idle:        return NSLOCTEXT("DivestanCreature", "S_Idle", "انتظار");
	case ECreatureState::Patrol:      return NSLOCTEXT("DivestanCreature", "S_Patrol", "گشت‌زنی");
	case ECreatureState::Investigate: return NSLOCTEXT("DivestanCreature", "S_Investigate", "بررسی صدا");
	case ECreatureState::Chase:       return NSLOCTEXT("DivestanCreature", "S_Chase", "تعقیب");
	case ECreatureState::Search:      return NSLOCTEXT("DivestanCreature", "S_Search", "جست‌وجو");
	case ECreatureState::Attack:      return NSLOCTEXT("DivestanCreature", "S_Attack", "حمله");
	case ECreatureState::Return:      return NSLOCTEXT("DivestanCreature", "S_Return", "بازگشت");
	default:                          return FText::GetEmpty();
	}
}
