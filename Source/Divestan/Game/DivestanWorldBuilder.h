#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DivestanTypes.h"
#include "DivestanWorldBuilder.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UStaticMesh;
class UPointLightComponent;
class UAudioComponent;
class ADivestanCreatureBase;
class ADivestanPuzzleController;

/**
 * Builds the whole "Silent Village" slice procedurally at runtime: terrain,
 * mud-brick houses, torches, fog, props, notes, the brazier puzzle and the
 * creature's patrol route. No hand-placed .umap content required.
 */
UCLASS()
class DIVESTAN_API ADivestanWorldBuilder : public AActor
{
	GENERATED_BODY()

public:
	ADivestanWorldBuilder();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World")
	bool bBuildOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World")
	int32 RandomSeed = 1337;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World")
	TSubclassOf<ADivestanCreatureBase> CreatureClass;

	UFUNCTION(BlueprintCallable, Category = "World")
	void BuildVillage();

	UFUNCTION(BlueprintCallable, Category = "World")
	void RebuildNavigation();

protected:
	UStaticMeshComponent* AddBox(const FVector& Center, const FVector& Size, const FRotator& Rotation,
		const FLinearColor& Color, FName SurfaceTag = NAME_None, bool bCollision = true);
	UStaticMeshComponent* AddMesh(UStaticMesh* Mesh, const FVector& Center, const FVector& Scale, const FRotator& Rotation,
		const FLinearColor& Color, bool bCollision = true);
	UPointLightComponent* AddLight(const FVector& Location, const FLinearColor& Color, float Intensity, float Radius, bool bShadows);

	void BuildGround();
	void BuildHouse(const FVector& Center, const FVector2D& Size, float Height, bool bDoorTowardNegativeY,
		const FLinearColor& WallColor, bool bLocked, EDivestanItem RequiredKey, FName DoorName);
	void BuildLaneProps();
	void BuildShrine();
	void SpawnGameplayProps();
	void SpawnCreature();
	void EnsurePlayerStart();
	void SetupAtmosphere();

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TObjectPtr<UAudioComponent> WindAudio;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> FlickerLights;

	UPROPERTY()
	TArray<float> FlickerSeeds;

	UPROPERTY()
	TObjectPtr<ADivestanPuzzleController> Puzzle;

	float FlickerTime = 0.f;
};
