#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Character.h"
#include "Rules/SFCatalog.h"
#include "Rules/SFValley.h"
#include "SFMachine.generated.h"

class ASFDelver;
class UPointLightComponent;
class USFHealthComponent;
class UStaticMeshComponent;

UENUM()
enum class ESFMood : uint8 { Patrol, Search, Fight, Stunned };

/** Every machine in the valley. What it does depends on its Kind; its numbers live in SFCatalog. */
UCLASS(NotPlaceable)
class SHARDFALL_API ASFMachine : public ACharacter
{
	GENERATED_BODY()

public:
	ASFMachine();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Server only. Location is on the ground. */
	static ASFMachine* Spawn(UWorld* World, ESFMachineKind InKind, const FVector& Location);

	/** Server only. Something made a noise there. */
	void HearNoise(const FVector& Location);
	/** Server only. */
	void Stun(float Seconds);

	bool IsWeakPoint(const UPrimitiveComponent* Component) const;
	bool IsUnaware() const { return Mood == ESFMood::Patrol; }
	const FSFMachineDef& Def() const { return SFCatalog::Machine(Kind); }

	UPROPERTY(VisibleAnywhere, Category = "Shardfall")
	TObjectPtr<USFHealthComponent> Health;

	UPROPERTY(Replicated)
	ESFMachineKind Kind = ESFMachineKind::Skitter;

	UPROPERTY(Replicated)
	ESFMood Mood = ESFMood::Patrol;

	/** True while an attack is charging, so players can see it coming. */
	UPROPERTY(Replicated)
	bool bWindingUp = false;

	/** Where a Spindle's beam is pointing while it charges. */
	UPROPERTY(Replicated)
	FVector_NetQuantize AimPoint;

private:
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastBeam(FVector_NetQuantize From, FVector_NetQuantize To, FLinearColor Color, float Width);

	void OnHurt(float Amount, AActor* Causer, const FVector& From);
	void OnDepleted(AActor* Causer);

	void Think();
	void Look();
	void Fight(float DeltaSeconds);
	void Wander();
	void BeginAttack();
	void FinishAttack();
	void SetMood(ESFMood NewMood);
	void MoveToward(const FVector& Spot, float SpeedScale);
	void MendOthers(float DeltaSeconds);
	bool CanSeeDelver(const ASFDelver& Delver) const;
	FVector EyeLocation() const;

	void BuildBody();
	void AnimateBody(float DeltaSeconds);
	UStaticMeshComponent* Part(USceneComponent* Parent, ESFShape Shape, const FVector& Where, const FVector& Size, const FLinearColor& Color, const FRotator& Turn = FRotator::ZeroRotator);
	UStaticMeshComponent* WeakPart(USceneComponent* Parent, const FVector& Where, float Size);

	UPROPERTY() TObjectPtr<USceneComponent> Body;
	UPROPERTY() TObjectPtr<UPointLightComponent> Eye;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Limbs;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> WeakPoints;

	TWeakObjectPtr<ASFDelver> Target;
	FVector Home = FVector::ZeroVector;
	FVector Goal = FVector::ZeroVector;
	FVector LastSeenAt = FVector::ZeroVector;
	float ThinkLeft = 0.f;
	float WindupLeft = 0.f;
	float CooldownLeft = 1.f;
	float StunLeft = 0.f;
	float Alertness = 0.f;
	float LostFor = 0.f;
	float WaitLeft = 0.f;
	float Stride = 0.f;
	float DamageScale = 1.f;
	int32 AttackCount = 0;
	int32 SummonsDone = 0;
	/** Which side to steer round obstacles, kept for a while so it doesn't dither. */
	float SteerSide = 1.f;
	bool bShowingWindup = false;
};
