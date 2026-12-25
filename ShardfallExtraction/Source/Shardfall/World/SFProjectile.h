#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFProjectile.generated.h"

class UProjectileMovementComponent;
class USphereComponent;

UENUM()
enum class ESFPayload : uint8 { Frag, Shock, Smoke, Fire, Decoy, Ward, Shell, WitchFire, MachineBolt };

/** Anything that flies: thrown gadgets, launcher shells and Malakor's bolts. */
UCLASS(NotPlaceable)
class SHARDFALL_API ASFProjectile : public AActor
{
	GENERATED_BODY()

public:
	ASFProjectile();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	/** Server only. */
	static ASFProjectile* Launch(UWorld* World, ESFPayload InPayload, const FVector& From, const FVector& Velocity, APawn* Shooter, float InDamage = 0.f, float InRadius = 0.f);
	/** Works out which payload a gadget item throws. Returns false for anything else. */
	static bool PayloadFor(FName Gadget, ESFPayload& OutPayload);

private:
	UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

	void GoOff();
	bool HasFuse() const { return Payload == ESFPayload::Frag || Payload == ESFPayload::Shock; }

	UPROPERTY(Replicated)
	ESFPayload Payload = ESFPayload::Frag;

	UPROPERTY()
	TObjectPtr<USphereComponent> Sphere;

	UPROPERTY()
	TObjectPtr<UProjectileMovementComponent> Movement;

	float Damage = 0.f;
	float Radius = 0.f;
	bool bGone = false;
};
