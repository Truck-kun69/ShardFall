#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Character.h"
#include "Rules/SFTypes.h"
#include "World/SFInteractable.h"
#include "SFDelver.generated.h"

class UCameraComponent;
class UPointLightComponent;
class USFHealthComponent;
class USFInventoryComponent;
class USFWeaponComponent;
class USpotLightComponent;
class USpringArmComponent;
class UStaticMeshComponent;

/** The player's body during a delve. */
UCLASS()
class SHARDFALL_API ASFDelver : public ACharacter, public ISFInteractable
{
	GENERATED_BODY()

public:
	ASFDelver();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	// Other players interact with a downed delver to revive them.
	virtual bool CanInteract(const ASFDelver& Who) const override;
	virtual FString Prompt(const ASFDelver& Who) const override;
	virtual float HoldSeconds() const override { return 4.f; }
	virtual void Interact(ASFDelver& Who) override;

	/** Server only, before BeginPlay. */
	void SetLoadout(const FSFLoadout& Loadout);

	// --- Called by the controller on the owning player's machine ---
	void SetSprint(bool bWanted);
	void SetAim(bool bWanted);
	void SetInteract(bool bHeld);
	void TryJump();
	void Roll();
	void UseAbility();
	void ThrowGadget();
	void NextGadget();
	void UseHeal(FName Specific = NAME_None);
	void Melee();
	void PingAhead();
	void ToggleLamp();
	void StopSprinting();
	void Kick(float Degrees);

	bool CanAct() const { return !bDowned && !bGone; }
	/** Crouching. */
	bool IsLow() const;
	bool IsRolling() const { return RollLeft > 0.f; }
	FVector MuzzleLocation() const;
	float DamageScale() const;
	FString DelverName() const;
	/** 0 when ready, 1 when just used. */
	float AbilityCooldownAlpha() const;
	float UseAlpha() const { return UseLeft > 0.f ? 1.f - UseLeft / FMath::Max(0.01f, UseTotal) : 0.f; }
	float InteractAlpha() const { return InteractProgress; }
	AActor* GetFocus() const { return Focus.Get(); }
	FName GetGadget() const { return Gadget; }

	UPROPERTY(VisibleAnywhere, Category = "Shardfall")
	TObjectPtr<USFHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, Category = "Shardfall")
	TObjectPtr<USFInventoryComponent> Inventory;

	UPROPERTY(VisibleAnywhere, Category = "Shardfall")
	TObjectPtr<USFWeaponComponent> Weapon;

	UPROPERTY(Replicated)
	ESFOperative Operative = ESFOperative::Warden;

	UPROPERTY(Replicated)
	bool bAiming = false;

	UPROPERTY(Replicated)
	bool bSprinting = false;

	UPROPERTY(Replicated)
	bool bDowned = false;

	/** Server only: what this delve has earned so far. */
	TArray<int32> Workshop;
	TArray<int32> Kills;
	int32 Searched = 0;
	int32 XPEarned = 0;
	double DeployedAt = 0.0;
	float GateDwell = 0.f;
	/** Already escaped or lost, and about to be removed. */
	bool bGone = false;

	/** Owner only. */
	float Stamina = 100.f;
	float MaxStamina = 100.f;
	double LastHurtAt = -10.0;
	FVector LastHurtFrom = FVector::ZeroVector;

private:
	UFUNCTION(Server, Reliable) void ServerSetSprint(bool bWanted);
	UFUNCTION(Server, Reliable) void ServerSetAim(bool bWanted);
	UFUNCTION(Server, Reliable) void ServerInteract(AActor* Target);
	UFUNCTION(Server, Reliable) void ServerRoll(FVector_NetQuantizeNormal Direction);
	UFUNCTION(Server, Reliable) void ServerAbility(FVector_NetQuantize From, FVector_NetQuantizeNormal Direction);
	UFUNCTION(Server, Reliable) void ServerThrow(FName Item, FVector_NetQuantize From, FVector_NetQuantizeNormal Direction);
	UFUNCTION(Server, Reliable) void ServerUseHeal(FName Item);
	UFUNCTION(Server, Reliable) void ServerMelee();
	UFUNCTION(Server, Reliable) void ServerPing(FVector_NetQuantize Location);
	UFUNCTION(Server, Reliable) void ServerSetLamp(bool bOn);
	UFUNCTION(NetMulticast, Unreliable) void MulticastRoll(FVector_NetQuantizeNormal Direction);
	UFUNCTION(Client, Unreliable) void ClientHurt(FVector_NetQuantize From);
	UFUNCTION() void OnRep_Lamp();

	void OnHurt(float Amount, AActor* Causer, const FVector& From);
	void OnDepleted(AActor* Causer);
	void BuildBody();
	void TickOwner(float DeltaSeconds);
	void TickBody(float DeltaSeconds);
	void UpdateFocus();
	void LaunchRoll(const FVector& Direction);
	void LaunchGale(const FVector& Direction);
	bool SpendStamina(float Amount);
	bool AnyFriendStanding() const;

	UPROPERTY() TObjectPtr<USpringArmComponent> Arm;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<USpotLightComponent> Lamp;
	UPROPERTY() TObjectPtr<USceneComponent> Body;
	UPROPERTY() TObjectPtr<USceneComponent> GunRoot;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> LegLeft;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> LegRight;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> GunBarrel;

	/** Server clock time when the ability is ready again. */
	UPROPERTY(Replicated)
	double AbilityReadyAt = 0.0;

	UPROPERTY(ReplicatedUsing = OnRep_Lamp)
	bool bLamp = false;

	TWeakObjectPtr<AActor> Focus;
	FName Gadget;
	FName Using;
	FName ShownWeapon;
	float InteractProgress = 0.f;
	float UseLeft = 0.f;
	float UseTotal = 1.f;
	float RollLeft = 0.f;
	float Stride = 0.f;
	float StaminaPause = 0.f;
	float KickLeft = 0.f;
	float BleedLeft = 0.f;
	double HasteUntil = 0.0;
	double NextThrowAt = 0.0;
	double NextMeleeAt = 0.0;
	bool bWantsSprint = false;
	bool bInteractHeld = false;
};
