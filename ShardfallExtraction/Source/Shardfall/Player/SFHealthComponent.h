#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SFHealthComponent.generated.h"

/** Health and shield for delvers and machines alike. The server decides; everyone else is told. */
UCLASS()
class SHARDFALL_API USFHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnHurt, float /*Amount*/, AActor* /*Causer*/, const FVector& /*From*/);
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnDepleted, AActor* /*Causer*/);

	USFHealthComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void Fill(float InMaxHealth, float InMaxShield);
	/** Server only. Returns the damage that landed. */
	float Hurt(float Amount, AActor* Causer, const FVector& From);
	void Heal(float Amount);
	void Recharge(float Amount);

	bool IsAlive() const { return Health > 0.f; }

	UPROPERTY(Replicated)
	float Health = 100.f;

	UPROPERTY(Replicated)
	float MaxHealth = 100.f;

	UPROPERTY(Replicated)
	float Shield = 0.f;

	UPROPERTY(Replicated)
	float MaxShield = 0.f;

	/** While true, nothing gets through. */
	bool bInvulnerable = false;

	FOnHurt OnHurt;
	FOnDepleted OnDepleted;
};
