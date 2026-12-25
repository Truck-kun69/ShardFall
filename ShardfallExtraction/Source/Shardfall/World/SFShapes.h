#pragma once

#include "CoreMinimal.h"
#include "Rules/SFValley.h"

class AActor;
class UMaterialInterface;
class UObject;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

enum class ESFCollision : uint8
{
	None,
	/** Stops everything. */
	Solid,
	/** Only bullets and pings hit it. */
	Body,
};

/** The placeholder art: engine primitives in flat colours. */
namespace SFShapes
{
	UStaticMesh* Mesh(ESFShape Shape);
	UMaterialInterface* Material(const UObject* Context, const FLinearColor& Color);
	/** Adds one primitive to an actor while the game is running. Size is in cm. */
	UStaticMeshComponent* Add(AActor* Actor, USceneComponent* Parent, ESFShape Shape, const FVector& Location, const FVector& Size,
		const FLinearColor& Color, ESFCollision Collision = ESFCollision::None, const FRotator& Rotation = FRotator::ZeroRotator, FName Name = NAME_None);
	void SetColor(UStaticMeshComponent* Component, const FLinearColor& Color);
}
