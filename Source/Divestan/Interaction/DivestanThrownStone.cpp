#include "DivestanThrownStone.h"

#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "DivestanNoiseComponent.h"
#include "DivestanAssets.h"
#include "Divestan.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ADivestanThrownStone::ADivestanThrownStone()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stone"));
	SetRootComponent(Mesh);
	Mesh->SetStaticMesh(UDivestanAssets::Sphere());
	Mesh->SetWorldScale3D(FVector(0.16f));
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Mesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	Mesh->SetNotifyRigidBodyCollision(true);
	Mesh->SetSimulatePhysics(true);

	Projectile = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Projectile"));
	Projectile->UpdatedComponent = Mesh;
	Projectile->InitialSpeed = 1400.f;
	Projectile->MaxSpeed = 2200.f;
	Projectile->bRotationFollowsVelocity = true;
	Projectile->bShouldBounce = true;
	Projectile->Bounciness = 0.25f;
	Projectile->ProjectileGravityScale = 0.85f;
	Projectile->bAutoActivate = false;
}

void ADivestanThrownStone::BeginPlay()
{
	Super::BeginPlay();

	if (Mesh)
	{
		if (UMaterialInstanceDynamic* Mat = UDivestanAssets::MakeTintedMaterial(this, FLinearColor(0.22f, 0.22f, 0.24f), 0.8f))
		{
			Mesh->SetMaterial(0, Mat);
		}
		Mesh->OnComponentHit.AddDynamic(this, &ADivestanThrownStone::OnImpact);
	}

	SetLifeSpan(LifeSeconds);
}

void ADivestanThrownStone::Launch(const FVector& Velocity, UDivestanNoiseComponent* InThrowerNoise)
{
	ThrowerNoise = InThrowerNoise;
	Thrower = GetOwner();

	if (Mesh)
	{
		Mesh->SetSimulatePhysics(false);
		Mesh->SetSimulatePhysics(true);
		Mesh->SetPhysicsLinearVelocity(Velocity);
	}
	if (Projectile)
	{
		Projectile->Velocity = Velocity;
		Projectile->Activate(true);
	}
}

void ADivestanThrownStone::OnImpact(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bImpacted)
	{
		return;
	}
	bImpacted = true;

	if (UDivestanNoiseComponent* Noise = ThrowerNoise.Get())
	{
		Noise->EmitNoise(ImpactLoudness, Hit.ImpactPoint, ImpactNoiseRange, TEXT("ThrownStone"));
	}
	if (USoundBase* Sound = UDivestanAssets::Impact())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Hit.ImpactPoint, 0.9f, 0.8f);
	}

	UE_LOG(LogDivestan, Verbose, TEXT("Stone hit %s"), *GetNameSafe(OtherActor));

	// Let the stone settle, then fade out.
	SetLifeSpan(4.f);
}
