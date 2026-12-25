#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "Components/ActorComponent.h"
#include "Rules/SFCatalog.h"
#include "SFWeaponComponent.generated.h"

class ASFDelver;

/** One bullet's hit, as seen by the player who fired it. */
USTRUCT()
struct FSFShotHit
{
	GENERATED_BODY()

	/** Where the bullet stopped, for the tracer. */
	UPROPERTY() FVector_NetQuantize End = FVector::ZeroVector;
	UPROPERTY() TObjectPtr<AActor> Target;
	UPROPERTY() bool bWeakPoint = false;
};

/** Firing, aiming and reloading for whichever of the two weapons is in hand. */
UCLASS()
class SHARDFALL_API USFWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USFWeaponComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Server only. Loads both magazines from thin air at the start of a delve. */
	void FillMagazines();
	/** Server only. The weapon in a hand changed, so its magazine starts empty. */
	void OnWeaponSwapped(int32 Slot);

	void SetTrigger(bool bHeld);
	void StartReload();
	void CancelReload();
	void Select(int32 Slot);

	const FSFWeaponDef* Current() const;
	const FSFItemStack& CurrentStack() const;
	int32 Magazine() const { return ActiveSlot == 0 ? MagazineA : MagazineB; }
	int32 MagazineCapacity() const;
	int32 Reserve() const;
	bool IsReloading() const { return ReloadLeft > 0.f; }
	float ReloadAlpha() const;
	/** Current cone half-angle in degrees. */
	float Spread() const;

	UPROPERTY(Replicated)
	int32 ActiveSlot = 0;

	/** Set when a shot connects, so the crosshair can react. */
	double LastHitAt = -10.0;
	bool bLastHitCrit = false;
	bool bLastHitKill = false;

private:
	void Fire();
	int32& MagazineRef(int32 Slot) { return Slot == 0 ? MagazineA : MagazineB; }
	ASFDelver* Delver() const;

	UFUNCTION(Server, Reliable)
	void ServerFire(FVector_NetQuantize Muzzle, FVector_NetQuantizeNormal Direction, const TArray<FSFShotHit>& Hits);

	UFUNCTION(Server, Reliable)
	void ServerReload(int32 Slot);

	UFUNCTION(Server, Reliable)
	void ServerSelect(int32 Slot);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastShot(FName Weapon, FVector_NetQuantize Muzzle, const TArray<FVector_NetQuantize>& Ends);

	UFUNCTION(Client, Unreliable)
	void ClientHitMark(bool bCrit, bool bKill);

	void ShowShot(const FSFWeaponDef& Def, const FVector& Muzzle, const TArray<FVector_NetQuantize>& Ends) const;

	UPROPERTY(Replicated)
	int32 MagazineA = 0;

	UPROPERTY(Replicated)
	int32 MagazineB = 0;

	bool bTrigger = false;
	bool bFiredThisPull = false;
	float Bloom = 0.f;
	float ReloadLeft = 0.f;
	float ReloadTotal = 1.f;
	double NextShotAt = 0.0;
	/** Server's own clock, which stops a client firing faster than its weapon allows. */
	double ServerNextShotAt = 0.0;
};
