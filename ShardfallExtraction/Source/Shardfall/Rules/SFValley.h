#pragma once

#include "Rules/SFTypes.h"

enum class ESFShape : uint8 { Cube, Cylinder, Cone, Sphere };

/** One primitive in the valley. Size is in cm. */
struct FSFBlock
{
	ESFShape Shape = ESFShape::Cube;
	FVector Location = FVector::ZeroVector;
	FRotator Rotation = FRotator::ZeroRotator;
	FVector Size = FVector(100.0);
	FLinearColor Color = FLinearColor::White;
	bool bSolid = true;
};

struct FSFSite
{
	FString Name;
	FVector Location = FVector::ZeroVector;
	float Radius = 1500.f;
};

struct FSFContainerSpot
{
	FVector Location = FVector::ZeroVector;
	float Yaw = 0.f;
	ESFLootTable Table = ESFLootTable::Household;
};

struct FSFMachineSpot
{
	FVector Location = FVector::ZeroVector;
	ESFMachineKind Kind = ESFMachineKind::Skitter;
};

struct FSFGateSpot
{
	FVector Location = FVector::ZeroVector;
	ESFGateKind Kind = ESFGateKind::Sanctuary;
};

/** Everything needed to build one valley. The same seed always gives the same plan. */
struct FSFValleyPlan
{
	TArray<FSFBlock> Blocks;
	TArray<FSFSite> Sites;
	TArray<FSFContainerSpot> Containers;
	TArray<FSFMachineSpot> Machines;
	TArray<FSFGateSpot> Gates;
	TArray<FVector> Starts;
};

namespace SFValley
{
	/** The valley is a square this far from the middle to each wall. */
	constexpr float HalfSize = 12000.f;

	FSFValleyPlan Plan(int32 Seed, ESFThreat Threat, ESFCondition Condition, float MachineCountScale);
}
