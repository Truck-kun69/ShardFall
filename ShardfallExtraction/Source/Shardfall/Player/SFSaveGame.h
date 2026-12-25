#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Rules/SFTypes.h"
#include "SFSaveGame.generated.h"

/** One player's stash and progress, kept on their own computer in Saved/SaveGames. */
UCLASS()
class SHARDFALL_API USFSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FSFProfile Profile;
};
