#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rules/SFTypes.h"
#include "World/SFInteractable.h"
#include "SFPickup.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/** One stack of items lying on the ground. */
UCLASS(NotPlaceable)
class SHARDFALL_API ASFPickup : public AActor, public ISFInteractable
{
	GENERATED_BODY()

public:
	ASFPickup();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	virtual bool CanInteract(const ASFDelver& Who) const override;
	virtual FString Prompt(const ASFDelver& Who) const override;
	virtual float HoldSeconds() const override { return 0.12f; }
	virtual void Interact(ASFDelver& Who) override;

	/** Server only. Drops a stack on the ground near a point. */
	static ASFPickup* Drop(UWorld* World, const FVector& Near, const FSFItemStack& Item, float Scatter = 90.f);

	UPROPERTY(Replicated)
	FSFItemStack Stack;

private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Shape;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Glow;
};
