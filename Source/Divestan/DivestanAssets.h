// Central, null-safe asset lookups.
//
// The project is asset-light on purpose: it must boot from an empty map and be
// fully playable using engine primitives plus whatever the optional content
// pipeline has imported. Every accessor falls back gracefully.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Fonts/SlateFontInfo.h"
#include "DivestanAssets.generated.h"

class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USoundBase;
class UFontFace;

UCLASS()
class DIVESTAN_API UDivestanAssets : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Engine basic shapes (always available in a packaged build). */
	static UStaticMesh* Cube();
	static UStaticMesh* Cylinder();
	static UStaticMesh* Sphere();
	static UStaticMesh* Cone();
	static UStaticMesh* Plane();

	/** Opt-in PBR master material produced by Tools/build_content.py. */
	static UMaterialInterface* MasterMaterial();

	/** Simple tinted dynamic material on top of the master material (or BasicShapeMaterial fallback). */
	static UMaterialInstanceDynamic* MakeTintedMaterial(UObject* Outer, const FLinearColor& Color, float Roughness = 0.9f, float Metallic = 0.f);

	static USoundBase* Sound(const TCHAR* PackagePath);
	static USoundBase* WindLoop();
	static USoundBase* HeartbeatLoop();
	static USoundBase* CreatureBreathLoop();
	static USoundBase* Footstep();
	static USoundBase* TorchLoop();
	static USoundBase* Growl();
	static USoundBase* Impact();

	static UFontFace* PersianFontFace();
	static FSlateFontInfo PersianFont(float Size, bool bBold = false);
};
