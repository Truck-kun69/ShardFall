#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Rules/SFTypes.h"
#include "SFPlayerController.generated.h"

class ASFDelver;
class SSFMenu;
class UInputMappingContext;
class USFSaveGame;

UENUM()
enum class ESFMenu : uint8 { None, Hideout, Backpack, Pause };

/** Input, menus and the saved profile for one player. */
UCLASS()
class SHARDFALL_API ASFPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PlayerTick(float DeltaTime) override;

	ASFDelver* GetDelver() const;
	FSFProfile& Profile();
	void SaveProfile();

	void OpenMenu(ESFMenu Menu);
	void CloseMenu() { OpenMenu(ESFMenu::None); }
	ESFMenu CurrentMenu() const { return OpenNow; }

	// --- Menu buttons ---
	void Deploy();
	void Abandon();
	void HostGame();
	void JoinGame(const FString& Address);
	void QuitGame();
	void ResetProfile();

	UFUNCTION(Server, Reliable)
	void ServerDeploy(const FSFLoadout& Loadout);

	UFUNCTION(Server, Reliable)
	void ServerAbandon();

	UFUNCTION(Client, Reliable)
	void ClientDeployRefused(const FString& Reason);

	UFUNCTION(Client, Reliable)
	void ClientRaidResult(const FSFRaidResult& Result);

	/** A line shown at the top of the hideout menu. */
	FString Notice;
	/** What the last delve brought home, for the debrief. */
	FSFRaidResult LastResult;
	bool bHasLastResult = false;

protected:
	virtual void SetupInputComponent() override;

private:
	FString SlotName() const;
	UInputAction* MakeAction(const TCHAR* ActionName, bool bAxis = false);
	void Forward(const FInputActionValue& Value);
	void Right(const FInputActionValue& Value);
	void ToggleBackpack();
	void TogglePause();
	void Look();

	/** Runs Action once per key press. */
	void OnPress(const TCHAR* ActionName, const FKey& Key, TFunction<void(ASFDelver&)> Action);
	/** Runs Action with true when the key goes down and false when it comes up. */
	void OnHold(const TCHAR* ActionName, const FKey& Key, TFunction<void(ASFDelver&, bool)> Action);
	void KeyDown(const FInputActionInstance& Instance);
	void KeyUp(const FInputActionInstance& Instance);
	void RunKey(const UInputAction* Input, bool bDown);

	UPROPERTY()
	TObjectPtr<UInputMappingContext> Mapping;

	UPROPERTY()
	TArray<TObjectPtr<UInputAction>> Actions;

	/** What each entry in Actions does, in the same order. Axis actions have an empty entry. */
	TArray<TFunction<void(ASFDelver&, bool)>> Handlers;

	UPROPERTY()
	TObjectPtr<USFSaveGame> Save;

	TSharedPtr<SSFMenu> MenuWidget;
	ESFMenu OpenNow = ESFMenu::None;
	bool bWaitingToDeploy = false;
};
