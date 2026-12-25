#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SFTuning.generated.h"

/** Quick difficulty knobs: Project Settings > Game > Shardfall. Saved to Config/DefaultGame.ini. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Shardfall"))
class SHARDFALL_API USFTuning : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** How long a delve lasts. */
	UPROPERTY(Config, EditAnywhere, Category = "Delve", meta = (ClampMin = "1", ClampMax = "60"))
	float RaidMinutes = 15.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = "0.1", ClampMax = "5"))
	float MachineHealthScale = 1.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = "0", ClampMax = "5"))
	float MachineDamageScale = 1.f;

	UPROPERTY(Config, EditAnywhere, Category = "Machines", meta = (ClampMin = "0", ClampMax = "3"))
	float MachineCountScale = 1.f;

	/** Added to every loot roll. 0.2 is generous, 0.5 is absurd. */
	UPROPERTY(Config, EditAnywhere, Category = "Loot", meta = (ClampMin = "0", ClampMax = "0.8"))
	float LootLuckBonus = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Delvers", meta = (ClampMin = "0.1", ClampMax = "10"))
	float PlayerDamageScale = 1.f;

	static const USFTuning& Get() { return *GetDefault<USFTuning>(); }
};
