#include "DivestanAssets.h"

#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Sound/SoundBase.h"
#include "Fonts/FontFace.h"
#include "Styling/CoreStyle.h"
#include "Divestan.h"

namespace
{
	const TCHAR* CubePath   = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* CylPath    = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* SpherePath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* ConePath   = TEXT("/Engine/BasicShapes/Cone.Cone");
	const TCHAR* PlanePath  = TEXT("/Engine/BasicShapes/Plane.Plane");
	const TCHAR* BasicMatPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
	const TCHAR* MasterMatPath = TEXT("/Game/Divestan/Materials/M_DivestanMaster.M_DivestanMaster");

	template <typename T>
	T* LoadCached(const TCHAR* Path)
	{
		if (!Path || !*Path)
		{
			return nullptr;
		}
		return LoadObject<T>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
}

UStaticMesh* UDivestanAssets::Cube()   { return LoadCached<UStaticMesh>(CubePath); }
UStaticMesh* UDivestanAssets::Cylinder(){ return LoadCached<UStaticMesh>(CylPath); }
UStaticMesh* UDivestanAssets::Sphere() { return LoadCached<UStaticMesh>(SpherePath); }
UStaticMesh* UDivestanAssets::Cone()   { return LoadCached<UStaticMesh>(ConePath); }
UStaticMesh* UDivestanAssets::Plane()  { return LoadCached<UStaticMesh>(PlanePath); }

UMaterialInterface* UDivestanAssets::MasterMaterial()
{
	return LoadCached<UMaterialInterface>(MasterMatPath);
}

UMaterialInstanceDynamic* UDivestanAssets::MakeTintedMaterial(UObject* Outer, const FLinearColor& Color, float Roughness, float Metallic)
{
	UMaterialInterface* Base = MasterMaterial();
	if (!Base)
	{
		Base = LoadCached<UMaterialInterface>(BasicMatPath);
	}
	if (!Base)
	{
		return nullptr;
	}

	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, Outer);
	if (MID)
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetScalarParameterValue(TEXT("Roughness"), Roughness);
		MID->SetScalarParameterValue(TEXT("Metallic"), Metallic);
		MID->SetVectorParameterValue(TEXT("Emissive"), FLinearColor::Black);
	}
	return MID;
}

USoundBase* UDivestanAssets::Sound(const TCHAR* PackagePath)
{
	return LoadCached<USoundBase>(PackagePath);
}

USoundBase* UDivestanAssets::WindLoop()         { return Sound(TEXT("/Game/Divestan/Audio/SW_Wind_Loop.SW_Wind_Loop")); }
USoundBase* UDivestanAssets::HeartbeatLoop()    { return Sound(TEXT("/Game/Divestan/Audio/SW_Heartbeat_Loop.SW_Heartbeat_Loop")); }
USoundBase* UDivestanAssets::CreatureBreathLoop(){ return Sound(TEXT("/Game/Divestan/Audio/SW_Creature_Breath_Loop.SW_Creature_Breath_Loop")); }
USoundBase* UDivestanAssets::Footstep()         { return Sound(TEXT("/Game/Divestan/Audio/SW_Footstep.SW_Footstep")); }
USoundBase* UDivestanAssets::TorchLoop()        { return Sound(TEXT("/Game/Divestan/Audio/SW_Torch_Loop.SW_Torch_Loop")); }
USoundBase* UDivestanAssets::Growl()            { return Sound(TEXT("/Game/Divestan/Audio/SW_Creature_Growl.SW_Creature_Growl")); }
USoundBase* UDivestanAssets::Impact()           { return Sound(TEXT("/Game/Divestan/Audio/SW_Impact.SW_Impact")); }

UFontFace* UDivestanAssets::PersianFontFace()
{
	static const TCHAR* Candidates[] =
	{
		TEXT("/Game/Divestan/UI/Fonts/Vazirmatn-Regular.Vazirmatn-Regular"),
		TEXT("/Game/Divestan/UI/Fonts/FF_Vazirmatn.FF_Vazirmatn"),
		TEXT("/Game/Divestan/UI/Fonts/Vazirmatn_Regular.Vazirmatn_Regular")
	};

	for (const TCHAR* Path : Candidates)
	{
		if (UFontFace* Face = LoadCached<UFontFace>(Path))
		{
			return Face;
		}
	}
	return nullptr;
}

FSlateFontInfo UDivestanAssets::PersianFont(float Size, bool bBold)
{
	if (bBold)
	{
		if (UFontFace* Bold = LoadCached<UFontFace>(TEXT("/Game/Divestan/UI/Fonts/Vazirmatn-Bold.Vazirmatn-Bold")))
		{
			return FSlateFontInfo(Bold, Size);
		}
	}

	if (UFontFace* Face = PersianFontFace())
	{
		return FSlateFontInfo(Face, Size);
	}

	// Last-resort fallback: engine font. Persian glyphs will be missing, but the
	// game remains readable in Latin until the content pipeline imports the font.
	return FCoreStyle::GetDefaultFontStyle("Regular", FMath::Max(8.f, Size));
}
