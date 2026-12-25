#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Rules/SFTypes.h"
#include "SFGameMode.generated.h"

class ASFDelver;
class ASFGate;
class ASFMachine;
class ASFPlayerController;
class ASFValleyActor;

/** Runs a delve from the first deploy to the last one out. Exists on the server only. */
UCLASS()
class SHARDFALL_API ASFGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASFGameMode();
	virtual void Tick(float DeltaSeconds) override;
	/** Players wait in the hideout menu until they deploy, so nobody gets a body on joining. */
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;

	/** Puts a player into the delve, starting one if needed. Returns a reason if it can't. */
	FString Deploy(ASFPlayerController& Player, FSFLoadout Loadout);
	void Escape(ASFDelver& Delver);
	void Lose(ASFDelver& Delver, const FString& Reason);

	void OnGateCalled(ASFGate& Gate);
	void OnMachineDown(ASFMachine& Machine);
	/** Machines arrive around a point, out of sight, and head for it. */
	void SpawnWave(const FVector& Target, int32 Count, float Distance);

private:
	void StartRaid(ESFThreat Threat);
	void EndRaid();
	void TickEvents(float DeltaSeconds);
	void SendHome(ASFDelver& Delver, bool bEscaped);
	void Warn(float SecondsLeft, float Mark, const FString& Text);

	template <typename T>
	T* Place(const FVector& Location, float Yaw, TFunctionRef<void(T&)> Prepare);

	UPROPERTY()
	TArray<TObjectPtr<AActor>> RaidActors;

	/** Players who already went into this delve and can't go twice. */
	TArray<TWeakObjectPtr<ASFPlayerController>> Spent;

	int32 NextStart = 0;
	double RaidStartedAt = 0.0;
	float NextStrike = 0.f;
	float NextPatrol = 0.f;
	float LastSecondsLeft = 0.f;
};
