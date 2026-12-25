#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rules/SFTypes.h"
#include "SFField.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/** Something that stays in one place for a while: fire, smoke, a barrier, a decoy or an incoming strike. */
UCLASS(NotPlaceable)
class SHARDFALL_API ASFField : public AActor
{
	GENERATED_BODY()

public:
	ASFField();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Server only. Damage is per second for fire and total for strikes. */
	static ASFField* Place(UWorld* World, ESFFieldKind InKind, const FVector& Location, float Yaw, float InRadius, float InSeconds, float InDamage, AActor* Causer);

	UPROPERTY(Replicated)
	ESFFieldKind Kind = ESFFieldKind::Fire;

	UPROPERTY(Replicated)
	float Radius = 300.f;

	UPROPERTY(Replicated)
	float Seconds = 8.f;

private:
	void Pulse();
	void Strike();

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Glow;

	TWeakObjectPtr<AActor> Source;
	float Damage = 0.f;
	float Age = 0.f;
	float NextPulse = 0.f;
	bool bStruck = false;
};
