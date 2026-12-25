#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Rules/SFTypes.h"
#include "SFInventoryComponent.generated.h"

/** What a delver is carrying right now. */
UCLASS()
class SHARDFALL_API USFInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USFInventoryComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server only. */
	void SetLoadout(const FSFLoadout& Loadout);
	/** Server only. Weapons go to an empty hand first. Returns how many didn't fit. */
	int32 Take(const FSFItemStack& Item);
	/** Server only. */
	bool Spend(FName Id, int32 Amount);

	int32 Count(FName Id) const;
	bool HasRoomFor(const FSFItemStack& Item) const;
	float Weight() const;
	/** 0 when empty, 1 when full. */
	float Load() const;
	const FSFItemStack& Hand(int32 Slot) const { return Slot == 0 ? Primary : Secondary; }
	TArray<FSFItemStack> Everything() const;
	TArray<FSFItemStack> Unprotected() const;

	UFUNCTION(Server, Reliable)
	void ServerDrop(int32 PackIndex);

	/** Slot 0 or 1. */
	UFUNCTION(Server, Reliable)
	void ServerDropWeapon(int32 Slot);

	/** Swaps a weapon from the pack into a hand. */
	UFUNCTION(Server, Reliable)
	void ServerWield(int32 PackIndex, int32 Slot);

	/** Moves an item to the safe pocket, which survives death. */
	UFUNCTION(Server, Reliable)
	void ServerProtect(int32 PackIndex);

	UFUNCTION(Server, Reliable)
	void ServerUnprotect(int32 SafeIndex);

	UPROPERTY(Replicated)
	FSFItemStack Primary;

	UPROPERTY(Replicated)
	FSFItemStack Secondary;

	UPROPERTY(Replicated)
	TArray<FSFItemStack> Pack;

	UPROPERTY(Replicated)
	TArray<FSFItemStack> Safe;

	UPROPERTY(Replicated)
	int32 Slots = 12;

	UPROPERTY(Replicated)
	float MaxWeight = 30.f;

private:
	FSFItemStack& HandRef(int32 Slot) { return Slot == 0 ? Primary : Secondary; }
	void OnHandChanged(int32 Slot);
};
