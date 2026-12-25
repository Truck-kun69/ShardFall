#include "Player/SFHealthComponent.h"

#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Rules/SFRules.h"

USFHealthComponent::USFHealthComponent()
{
	SetIsReplicatedByDefault(true);
}

void USFHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(USFHealthComponent, Health);
	DOREPLIFETIME(USFHealthComponent, MaxHealth);
	DOREPLIFETIME(USFHealthComponent, Shield);
	DOREPLIFETIME(USFHealthComponent, MaxShield);
}

void USFHealthComponent::Fill(float InMaxHealth, float InMaxShield)
{
	MaxHealth = Health = InMaxHealth;
	MaxShield = Shield = InMaxShield;
}

float USFHealthComponent::Hurt(float Amount, AActor* Causer, const FVector& From)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || bInvulnerable)
	{
		return 0.f;
	}
	const FSFDamageResult Result = SFRules::ApplyDamage(Shield, Health, Amount);
	const float Landed = Result.ToShield + Result.ToHealth;
	if (Landed > 0.f)
	{
		OnHurt.Broadcast(Landed, Causer, From);
	}
	if (Result.bDepleted)
	{
		OnDepleted.Broadcast(Causer);
	}
	return Landed;
}

void USFHealthComponent::Heal(float Amount)
{
	Health = FMath::Clamp(Health + Amount, 0.f, MaxHealth);
}

void USFHealthComponent::Recharge(float Amount)
{
	Shield = FMath::Clamp(Shield + Amount, 0.f, MaxShield);
}
