#include "World/SFGameState.h"

#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "World/SFValleyActor.h"

void ASFGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASFGameState, Phase);
	DOREPLIFETIME(ASFGameState, Condition);
	DOREPLIFETIME(ASFGameState, Threat);
	DOREPLIFETIME(ASFGameState, RaidEndsAt);
	DOREPLIFETIME(ASFGameState, Valley);
}

ASFGameState* ASFGameState::Get(const UObject* Context)
{
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	return World ? World->GetGameState<ASFGameState>() : nullptr;
}

void ASFGameState::Announce(const UObject* Context, const FString& Text)
{
	if (ASFGameState* State = Get(Context))
	{
		State->MulticastMessage(Text);
	}
}

void ASFGameState::PlayCue(const UObject* Context, ESFCue Cue, const FVector& Location, float Radius)
{
	if (ASFGameState* State = Get(Context))
	{
		State->MulticastCue(Cue, Location, Radius);
	}
}

float ASFGameState::SecondsLeft() const
{
	return Phase == ESFRaidPhase::Raid ? FMath::Max(0.f, static_cast<float>(RaidEndsAt - GetServerWorldTimeSeconds())) : 0.f;
}

void ASFGameState::MulticastMessage_Implementation(const FString& Text)
{
	FSFMessage Message;
	Message.Text = Text;
	Message.At = GetWorld()->GetTimeSeconds();
	Messages.Add(Message);
	while (Messages.Num() > 6)
	{
		Messages.RemoveAt(0);
	}
}

void ASFGameState::MulticastCue_Implementation(ESFCue Cue, FVector_NetQuantize Location, float Radius)
{
	SFEffects::ShowCue(GetWorld(), Cue, Location, Radius);
}

void ASFGameState::MulticastPing_Implementation(FVector_NetQuantize Location, const FString& Who)
{
	FSFPing Ping;
	Ping.Location = Location;
	Ping.Who = Who;
	Ping.At = GetWorld()->GetTimeSeconds();
	// One ping per player: a new one replaces the last.
	Pings.RemoveAll([&Who](const FSFPing& Other) { return Other.Who == Who; });
	Pings.Add(Ping);
	SFEffects::PlayFlat(GetWorld(), ESFSound::Pickup, 0.5f, 1.4f);
}
