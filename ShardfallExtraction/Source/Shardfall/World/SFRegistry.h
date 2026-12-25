#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SFRegistry.generated.h"

class ASFDelver;
class ASFField;
class ASFMachine;
class UMaterialInstanceDynamic;
class USoundAttenuation;

/** Quick lists of what's in the world, and the few questions everything asks about it. */
UCLASS()
class SHARDFALL_API USFRegistry : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static USFRegistry* Get(const UObject* Context);

	TArray<TWeakObjectPtr<AActor>> Interactables;
	TArray<TWeakObjectPtr<ASFDelver>> Delvers;
	TArray<TWeakObjectPtr<ASFMachine>> Machines;
	TArray<TWeakObjectPtr<ASFField>> Fields;

	/** Shared so that every block of one colour can be drawn together. */
	UPROPERTY()
	TMap<uint32, TObjectPtr<UMaterialInstanceDynamic>> Materials;

	UPROPERTY()
	TObjectPtr<USoundAttenuation> Attenuation;

	/** True if walls and smoke leave a clear line between two points. */
	bool CanSee(const FVector& From, const FVector& To) const;

	/** Server only. Tells machines within Radius that something happened here. */
	void Noise(const FVector& Location, float Radius);

	/** Server only. Hurts everything on the chosen sides that isn't behind a wall. */
	void Blast(const FVector& Center, float Radius, float Damage, AActor* Causer, bool bHurtDelvers, bool bHurtMachines, float StunSeconds = 0.f);
};
