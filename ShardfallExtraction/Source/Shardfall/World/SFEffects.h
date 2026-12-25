#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFEffects.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

UENUM()
enum class ESFSound : uint8 { Shot, HeavyShot, Explosion, Hit, Crit, Pickup, Dry, Reload, Alarm, Gate, Stomp, Heal, Zap, Hurt, Search, Count };

/** One thing that happened, shown and heard the same way by everyone. */
UENUM()
enum class ESFCue : uint8 { Explosion, Shock, Fire, Smoke, Alarm, Stomp, MachineDown, GateCalled, GateOpen, Heal, Pickup, Search, Zap };

/** A flash that swells, fades and removes itself. Never replicated; every machine makes its own. */
UCLASS(NotPlaceable)
class SHARDFALL_API ASFFlash : public AActor
{
	GENERATED_BODY()

public:
	ASFFlash();
	virtual void Tick(float DeltaSeconds) override;

	void SetupBurst(float InRadius, const FLinearColor& Color, float InSeconds);
	void SetupBeam(const FVector& From, const FVector& To, float Width, const FLinearColor& Color, float InSeconds);

private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Shape;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	float Radius = 0.f;
	float Seconds = 0.2f;
	float Age = 0.f;
	bool bBeam = false;
};

namespace SFEffects
{
	void Burst(UWorld* World, const FVector& Location, float Radius, const FLinearColor& Color, float Seconds = 0.25f);
	void Beam(UWorld* World, const FVector& From, const FVector& To, float Width, const FLinearColor& Color, float Seconds = 0.07f);
	void PlayAt(UWorld* World, ESFSound Sound, const FVector& Location, float Volume = 1.f, float Pitch = 1.f);
	/** Played flat in the player's ears: hit ticks, pickups, menu clicks. */
	void PlayFlat(UWorld* World, ESFSound Sound, float Volume = 1.f, float Pitch = 1.f);
	void ShowCue(UWorld* World, ESFCue Cue, const FVector& Location, float Radius);
}
