#include "DivestanCharacter.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/LocalPlayer.h"

#include "DivestanHealthComponent.h"
#include "DivestanStaminaComponent.h"
#include "DivestanInventoryComponent.h"
#include "DivestanInteractionComponent.h"
#include "DivestanNoiseComponent.h"
#include "DivestanFlashlightComponent.h"
#include "DivestanPlayerController.h"
#include "DivestanThrownStone.h"
#include "DivestanSaveSubsystem.h"
#include "DivestanAssets.h"
#include "Divestan.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

ADivestanCharacter::ADivestanCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(38.f, 92.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 520.f, 0.f);
	Move->MaxWalkSpeed = WalkSpeed;
	Move->MaxWalkSpeedCrouched = CrouchSpeed;
	Move->NavAgentProps.bCanCrouch = true;
	Move->JumpZVelocity = 0.f;
	Move->AirControl = 0.15f;
	Move->BrakingDecelerationWalking = 2200.f;
	Move->SetCrouchedHalfHeight(55.f);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 205.f;
	CameraBoom->SocketOffset = FVector(0.f, 42.f, 62.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 11.f;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraRotationLagSpeed = 18.f;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->ProbeSize = 10.f;
	CameraBoom->CameraLagMaxDistance = 70.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->FieldOfView = 82.f;

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetMobility(EComponentMobility::Movable);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetGenerateOverlapEvents(false);
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -6.f));
	BodyMesh->SetRelativeScale3D(FVector(0.56f, 0.56f, 1.62f));

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(GetCapsuleComponent());
	HeadMesh->SetMobility(EComponentMobility::Movable);
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeadMesh->SetGenerateOverlapEvents(false);
	HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 66.f));
	HeadMesh->SetRelativeScale3D(FVector(0.26f, 0.26f, 0.3f));

	HealthComponent = CreateDefaultSubobject<UDivestanHealthComponent>(TEXT("Health"));
	StaminaComponent = CreateDefaultSubobject<UDivestanStaminaComponent>(TEXT("Stamina"));
	InventoryComponent = CreateDefaultSubobject<UDivestanInventoryComponent>(TEXT("Inventory"));
	InteractionComponent = CreateDefaultSubobject<UDivestanInteractionComponent>(TEXT("Interaction"));
	NoiseComponent = CreateDefaultSubobject<UDivestanNoiseComponent>(TEXT("Noise"));
	FlashlightComponent = CreateDefaultSubobject<UDivestanFlashlightComponent>(TEXT("Flashlight"));

	// ---- Input actions are code assets, so no .uasset is required ----------
	MoveAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Move"));
	MoveAction->ValueType = EInputActionValueType::Axis2D;

	LookAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Look"));
	LookAction->ValueType = EInputActionValueType::Axis2D;

	SprintAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Sprint"));
	SprintAction->ValueType = EInputActionValueType::Boolean;

	CrouchAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Crouch"));
	CrouchAction->ValueType = EInputActionValueType::Boolean;

	SlowWalkAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_SlowWalk"));
	SlowWalkAction->ValueType = EInputActionValueType::Boolean;

	InteractAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Interact"));
	InteractAction->ValueType = EInputActionValueType::Boolean;

	FlashlightAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Flashlight"));
	FlashlightAction->ValueType = EInputActionValueType::Boolean;

	InventoryAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Inventory"));
	InventoryAction->ValueType = EInputActionValueType::Boolean;

	ThrowAction = CreateDefaultSubobject<UInputAction>(TEXT("IA_Throw"));
	ThrowAction->ValueType = EInputActionValueType::Boolean;

	DefaultMappingContext = CreateDefaultSubobject<UInputMappingContext>(TEXT("IMC_Default"));
}

void ADivestanCharacter::BeginPlay()
{
	Super::BeginPlay();

	EnsureMappingContext();

	if (BodyMesh)
	{
		BodyMesh->SetStaticMesh(UDivestanAssets::Cylinder());
		if (UMaterialInstanceDynamic* Mat = UDivestanAssets::MakeTintedMaterial(this, FLinearColor(0.07f, 0.065f, 0.06f), 0.95f))
		{
			BodyMesh->SetMaterial(0, Mat);
			RuntimeMaterials.Add(Mat);
		}
	}
	if (HeadMesh)
	{
		HeadMesh->SetStaticMesh(UDivestanAssets::Sphere());
		if (UMaterialInstanceDynamic* Mat = UDivestanAssets::MakeTintedMaterial(this, FLinearColor(0.16f, 0.13f, 0.10f), 0.85f))
		{
			HeadMesh->SetMaterial(0, Mat);
			RuntimeMaterials.Add(Mat);
		}
	}

	if (HealthComponent)
	{
		HealthComponent->OnDied.AddDynamic(this, &ADivestanCharacter::HandleDeath);
	}

	// The player always carries a small emergency dose; everything else is found.
	if (InventoryComponent)
	{
		InventoryComponent->AddItem(EDivestanItem::Medicine, 1);
	}

	UE_LOG(LogDivestan, Log, TEXT("Player spawned at %s"), *GetActorLocation().ToCompactString());
}

void ADivestanCharacter::EnsureMappingContext()
{
	if (bMappingBuilt || !DefaultMappingContext)
	{
		return;
	}
	bMappingBuilt = true;

	UInputMappingContext* Ctx = DefaultMappingContext;

	// WASD -> 2D axis (X = right, Y = forward)
	{
		FEnhancedActionKeyMapping& W = Ctx->MapKey(MoveAction, EKeys::W);
		W.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Ctx));
	}
	{
		FEnhancedActionKeyMapping& S = Ctx->MapKey(MoveAction, EKeys::S);
		S.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Ctx));
		S.Modifiers.Add(NewObject<UInputModifierNegate>(Ctx));
	}
	{
		FEnhancedActionKeyMapping& A = Ctx->MapKey(MoveAction, EKeys::A);
		A.Modifiers.Add(NewObject<UInputModifierNegate>(Ctx));
	}
	Ctx->MapKey(MoveAction, EKeys::D);

	Ctx->MapKey(LookAction, EKeys::Mouse2D);

	Ctx->MapKey(SprintAction, EKeys::LeftShift);
	Ctx->MapKey(CrouchAction, EKeys::LeftControl);
	Ctx->MapKey(CrouchAction, EKeys::C);
	Ctx->MapKey(SlowWalkAction, EKeys::LeftAlt);
	Ctx->MapKey(InteractAction, EKeys::E);
	Ctx->MapKey(FlashlightAction, EKeys::F);
	Ctx->MapKey(InventoryAction, EKeys::Tab);
	Ctx->MapKey(ThrowAction, EKeys::Q);
}

void ADivestanCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	EnsureMappingContext();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->ClearAllMappings();
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void ADivestanCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogDivestan, Error, TEXT("Enhanced Input component missing. Check DefaultInput.ini."));
		return;
	}

	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ADivestanCharacter::MoveInput);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ADivestanCharacter::LookInput);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &ADivestanCharacter::SprintPressed);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &ADivestanCharacter::SprintReleased);
	Input->BindAction(CrouchAction, ETriggerEvent::Started, this, &ADivestanCharacter::CrouchPressed);
	Input->BindAction(SlowWalkAction, ETriggerEvent::Started, this, &ADivestanCharacter::SlowWalkPressed);
	Input->BindAction(SlowWalkAction, ETriggerEvent::Completed, this, &ADivestanCharacter::SlowWalkReleased);
	Input->BindAction(InteractAction, ETriggerEvent::Started, this, &ADivestanCharacter::InteractPressed);
	Input->BindAction(FlashlightAction, ETriggerEvent::Started, this, &ADivestanCharacter::FlashlightPressed);
	Input->BindAction(InventoryAction, ETriggerEvent::Started, this, &ADivestanCharacter::InventoryPressed);
	Input->BindAction(ThrowAction, ETriggerEvent::Started, this, &ADivestanCharacter::ThrowPressed);
}

void ADivestanCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bDead)
	{
		return;
	}

	UpdateMovementState(DeltaSeconds);
}

void ADivestanCharacter::UpdateMovementState(float DeltaSeconds)
{
	const bool bMoving = GetVelocity().SizeSquared2D() > 100.f;
	const bool bWantsSprint = bSprinting && !bIsCrouched && bMoving && StaminaComponent && !StaminaComponent->IsExhausted();

	if (bSprinting && !bWantsSprint)
	{
		bSprinting = false;
	}

	float TargetSpeed = WalkSpeed;
	if (bIsCrouched)
	{
		TargetSpeed = CrouchSpeed;
	}
	else if (bWantsSprint)
	{
		TargetSpeed = RunSpeed;
		if (StaminaComponent)
		{
			StaminaComponent->SetDraining(true);
			StaminaComponent->Drain(StaminaComponent->SpringDrainPerSecond * DeltaSeconds);
		}
	}
	else if (bSlowWalking)
	{
		TargetSpeed = SlowWalkSpeed;
	}

	if (StaminaComponent)
	{
		StaminaComponent->SetDraining(bWantsSprint);
	}

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = TargetSpeed;
		Move->MaxWalkSpeedCrouched = CrouchSpeed;
	}

	if (NoiseComponent)
	{
		const float Stealth = bIsCrouched ? 0.45f : (bSlowWalking ? 0.4f : (bWantsSprint ? 1.2f : 0.82f));
		NoiseComponent->SetStealthMultiplier(Stealth);
	}
}

void ADivestanCharacter::MoveInput(const FInputActionValue& Value)
{
	if (bDead || !Controller)
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix Rotation(YawRotation);

	AddMovementInput(Rotation.GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(Rotation.GetUnitAxis(EAxis::Y), Axis.X);
}

void ADivestanCharacter::LookInput(const FInputActionValue& Value)
{
	if (bDead)
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	float Sensitivity = LookSensitivity;
	bool bInvert = false;

	if (const UGameInstance* GI = GetGameInstance())
	{
		if (const UDivestanSaveSubsystem* Save = GI->GetSubsystem<UDivestanSaveSubsystem>())
		{
			Sensitivity *= Save->GetSettings().MouseSensitivity;
			bInvert = Save->GetSettings().bInvertY;
		}
	}

	AddControllerYawInput(Axis.X * Sensitivity);
	AddControllerPitchInput(Axis.Y * Sensitivity * (bInvert ? -1.f : 1.f));
}

void ADivestanCharacter::SprintPressed()
{
	if (StaminaComponent && !StaminaComponent->IsExhausted() && !bIsCrouched)
	{
		bSprinting = true;
	}
}

void ADivestanCharacter::SprintReleased()
{
	bSprinting = false;
}

void ADivestanCharacter::CrouchPressed()
{
	if (bDead)
	{
		return;
	}
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		bSprinting = false;
		Crouch();
	}
}

void ADivestanCharacter::SlowWalkPressed()
{
	bSlowWalking = true;
	bSprinting = false;
}

void ADivestanCharacter::SlowWalkReleased()
{
	bSlowWalking = false;
}

void ADivestanCharacter::InteractPressed()
{
	if (InteractionComponent && !bDead)
	{
		InteractionComponent->Interact();
	}
}

void ADivestanCharacter::FlashlightPressed()
{
	if (FlashlightComponent && !bDead)
	{
		FlashlightComponent->Toggle();
	}
}

void ADivestanCharacter::InventoryPressed()
{
	if (ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(GetController()))
	{
		PC->ToggleInventory();
	}
}

void ADivestanCharacter::ThrowPressed()
{
	ThrowStone();
}

void ADivestanCharacter::ThrowStone()
{
	if (bDead || !InventoryComponent || !InventoryComponent->HasItem(EDivestanItem::Stone))
	{
		return;
	}

	InventoryComponent->RemoveItem(EDivestanItem::Stone, 1);

	const FVector CameraLocation = FollowCamera ? FollowCamera->GetComponentLocation() : GetActorLocation();
	const FRotator CameraRotation = FollowCamera ? FollowCamera->GetComponentRotation() : GetActorRotation();
	const FVector SpawnLocation = CameraLocation + CameraRotation.Vector() * 70.f;
	const FVector Velocity = CameraRotation.Vector() * 1550.f + FVector(0.f, 0.f, 120.f);

	if (UWorld* World = GetWorld())
	{
		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.Instigator = this;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (ADivestanThrownStone* Stone = World->SpawnActor<ADivestanThrownStone>(ADivestanThrownStone::StaticClass(), SpawnLocation, CameraRotation, Params))
		{
			Stone->Launch(Velocity, NoiseComponent);
		}
	}
}

float ADivestanCharacter::GetNoiseLoudness() const
{
	return NoiseComponent ? NoiseComponent->LastLoudness : 0.f;
}

bool ADivestanCharacter::IsFlashlightOn() const
{
	return FlashlightComponent && FlashlightComponent->IsOn();
}

void ADivestanCharacter::HandleDeath(AActor* Killer)
{
	if (bDead)
	{
		return;
	}
	bDead = true;
	bSprinting = false;

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->DisableMovement();
	}
	if (FlashlightComponent)
	{
		FlashlightComponent->SetOn(false);
	}

	UE_LOG(LogDivestan, Warning, TEXT("Player died. Killer: %s"), *GetNameSafe(Killer));

	if (ADivestanPlayerController* PC = Cast<ADivestanPlayerController>(GetController()))
	{
		PC->HandlePlayerDeath(Killer);
	}
}
