#include "World/SFShapes.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "World/SFRegistry.h"

namespace SFShapes
{
	UStaticMesh* Mesh(ESFShape Shape)
	{
		const TCHAR* Path = TEXT("/Engine/BasicShapes/Cube.Cube");
		switch (Shape)
		{
		case ESFShape::Cylinder: Path = TEXT("/Engine/BasicShapes/Cylinder.Cylinder"); break;
		case ESFShape::Cone: Path = TEXT("/Engine/BasicShapes/Cone.Cone"); break;
		case ESFShape::Sphere: Path = TEXT("/Engine/BasicShapes/Sphere.Sphere"); break;
		default: break;
		}
		return LoadObject<UStaticMesh>(nullptr, Path);
	}

	UMaterialInterface* Material(const UObject* Context, const FLinearColor& Color)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		USFRegistry* Registry = USFRegistry::Get(Context);
		if (!Registry || !Base)
		{
			return Base;
		}
		const FColor Bytes = Color.ToFColor(true);
		const uint32 Key = (static_cast<uint32>(Bytes.R) << 16) | (static_cast<uint32>(Bytes.G) << 8) | static_cast<uint32>(Bytes.B);
		if (const TObjectPtr<UMaterialInstanceDynamic>* Found = Registry->Materials.Find(Key))
		{
			return *Found;
		}
		UMaterialInstanceDynamic* Fresh = UMaterialInstanceDynamic::Create(Base, Registry);
		Fresh->SetVectorParameterValue(TEXT("Color"), Color);
		Registry->Materials.Add(Key, Fresh);
		return Fresh;
	}

	UStaticMeshComponent* Add(AActor* Actor, USceneComponent* Parent, ESFShape Shape, const FVector& Location, const FVector& Size,
		const FLinearColor& Color, ESFCollision Collision, const FRotator& Rotation, FName Name)
	{
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(Actor, Name);
		Component->SetupAttachment(Parent);
		Component->SetStaticMesh(Mesh(Shape));
		Component->SetMaterial(0, Material(Actor, Color));
		Component->SetRelativeLocationAndRotation(Location, Rotation);
		// The engine's primitives are all 100 cm across.
		Component->SetRelativeScale3D(Size / 100.0);
		switch (Collision)
		{
		case ESFCollision::Solid:
			Component->SetCollisionProfileName(TEXT("BlockAll"));
			break;
		case ESFCollision::Body:
			Component->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Component->SetCollisionObjectType(ECC_Pawn);
			Component->SetCollisionResponseToAllChannels(ECR_Ignore);
			Component->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			break;
		default:
			Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			break;
		}
		Component->SetCanEverAffectNavigation(false);
		Component->RegisterComponent();
		return Component;
	}

	void SetColor(UStaticMeshComponent* Component, const FLinearColor& Color)
	{
		if (Component)
		{
			Component->SetMaterial(0, Material(Component, Color));
		}
	}
}
