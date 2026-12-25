#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rules/SFValley.h"
#include "SFValleyActor.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;

USTRUCT()
struct FSFValleySetup
{
	GENERATED_BODY()

	UPROPERTY() int32 Seed = 0;
	UPROPERTY() ESFThreat Threat = ESFThreat::Standard;
	UPROPERTY() ESFCondition Condition = ESFCondition::Clear;
	UPROPERTY() float MachineCountScale = 1.f;
};

/** The ground, walls, sky and light of one delve. Only the seed is sent; everyone builds their own copy. */
UCLASS(NotPlaceable)
class SHARDFALL_API ASFValleyActor : public AActor
{
	GENERATED_BODY()

public:
	ASFValleyActor();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server only. */
	void Setup(const FSFValleySetup& InSetup);

	const FSFValleyPlan& GetPlan() const { return Plan; }

private:
	UFUNCTION()
	void OnRep_ValleySetup();

	void Build();

	UPROPERTY(ReplicatedUsing = OnRep_ValleySetup)
	FSFValleySetup ValleySetup;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY()
	TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY()
	TObjectPtr<USkyAtmosphereComponent> Atmosphere;

	UPROPERTY()
	TObjectPtr<UExponentialHeightFogComponent> Fog;

	FSFValleyPlan Plan;
	bool bBuilt = false;
};
