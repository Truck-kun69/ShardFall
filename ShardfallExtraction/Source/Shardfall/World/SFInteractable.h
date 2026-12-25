#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SFInteractable.generated.h"

class ASFDelver;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USFInteractable : public UInterface
{
	GENERATED_BODY()
};

/** Anything a delver can hold the interact key on. */
class ISFInteractable
{
	GENERATED_BODY()

public:
	virtual bool CanInteract(const ASFDelver& Who) const = 0;
	virtual FString Prompt(const ASFDelver& Who) const = 0;
	virtual float HoldSeconds() const = 0;
	/** Server only. */
	virtual void Interact(ASFDelver& Who) = 0;
};
