#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/GameStateBase.h"
#include "Rules/SFTypes.h"
#include "World/SFEffects.h"
#include "SFGameState.generated.h"

class ASFValleyActor;

struct FSFMessage
{
	FString Text;
	double At = 0.0;
};

struct FSFPing
{
	FVector Location = FVector::ZeroVector;
	FString Who;
	double At = 0.0;
};

/** What every player can see about the delve: the clock, the weather, messages, pings and effects. */
UCLASS()
class SHARDFALL_API ASFGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static ASFGameState* Get(const UObject* Context);
	/** Server only. Shows a message to everyone. */
	static void Announce(const UObject* Context, const FString& Text);
	/** Server only. Plays an effect for everyone. */
	static void PlayCue(const UObject* Context, ESFCue Cue, const FVector& Location, float Radius);

	float SecondsLeft() const;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastMessage(const FString& Text);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastCue(ESFCue Cue, FVector_NetQuantize Location, float Radius);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPing(FVector_NetQuantize Location, const FString& Who);

	UPROPERTY(Replicated)
	ESFRaidPhase Phase = ESFRaidPhase::Hideout;

	UPROPERTY(Replicated)
	ESFCondition Condition = ESFCondition::Clear;

	UPROPERTY(Replicated)
	ESFThreat Threat = ESFThreat::Standard;

	/** Server clock time when the valley collapses. */
	UPROPERTY(Replicated)
	double RaidEndsAt = 0.0;

	UPROPERTY(Replicated)
	TObjectPtr<ASFValleyActor> Valley;

	TArray<FSFMessage> Messages;
	TArray<FSFPing> Pings;
};
