#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rules/SFTypes.h"
#include "World/SFInteractable.h"
#include "SFContainer.generated.h"

class UStaticMeshComponent;

/** A box that spills loot the first time someone searches it. */
UCLASS(NotPlaceable)
class SHARDFALL_API ASFContainer : public AActor, public ISFInteractable
{
	GENERATED_BODY()

public:
	ASFContainer();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual bool CanInteract(const ASFDelver& Who) const override;
	virtual FString Prompt(const ASFDelver& Who) const override;
	virtual float HoldSeconds() const override { return 1.2f; }
	virtual void Interact(ASFDelver& Who) override;

	UPROPERTY(Replicated)
	ESFLootTable Table = ESFLootTable::Household;

private:
	UFUNCTION()
	void OnRep_Searched();

	UPROPERTY(ReplicatedUsing = OnRep_Searched)
	bool bSearched = false;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Lid;
};
