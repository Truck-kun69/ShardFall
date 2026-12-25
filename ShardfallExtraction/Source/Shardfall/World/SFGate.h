#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rules/SFRules.h"
#include "World/SFInteractable.h"
#include "SFGate.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/** The way home. Call it, hold out while it charges, then stand inside while it's open. */
UCLASS(NotPlaceable)
class SHARDFALL_API ASFGate : public AActor, public ISFInteractable
{
	GENERATED_BODY()

public:
	ASFGate();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	virtual bool CanInteract(const ASFDelver& Who) const override;
	virtual FString Prompt(const ASFDelver& Who) const override;
	virtual float HoldSeconds() const override { return 1.5f; }
	virtual void Interact(ASFDelver& Who) override;

	FString GateName() const;
	FString StatusText() const;
	FLinearColor GateColor() const;

	/** Stand this close while the gate is open to leave. */
	static constexpr float EscapeRadius = 430.f;
	static constexpr float EscapeSeconds = 2.5f;

	UPROPERTY(Replicated)
	ESFGateKind Kind = ESFGateKind::Sanctuary;

	UPROPERTY(Replicated)
	ESFGateState GateState = ESFGateState::Idle;

private:
	void ServerTick(float DeltaSeconds);

	/** Server clock time when the current state ends. */
	UPROPERTY(Replicated)
	double StateEndsAt = 0.0;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Ring;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Beacon;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Glow;

	FSFGateLogic Logic;
	float NextHum = 0.f;
};
