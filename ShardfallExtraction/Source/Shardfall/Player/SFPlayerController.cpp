#include "Player/SFPlayerController.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Framework/Application/SlateApplication.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/SFDelver.h"
#include "Player/SFSaveGame.h"
#include "Player/SFWeaponComponent.h"
#include "Rules/SFRules.h"
#include "UI/SFMenu.h"
#include "World/SFGameMode.h"
#include "World/SFGameState.h"

namespace
{
	/** Everything happens on the engine's empty map. The valley is built on top of it. */
	const TCHAR* MapPath = TEXT("/Engine/Maps/Entry");
}

void ASFPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}
	if (const ULocalPlayer* Local = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Input = Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Input->AddMappingContext(Mapping, 0);
		}
	}

	Save = Cast<USFSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName(), 0));
	if (!Save)
	{
		Save = Cast<USFSaveGame>(UGameplayStatics::CreateSaveGameObject(USFSaveGame::StaticClass()));
		Save->Profile = SFRules::NewProfile();
		Notice = TEXT("Welcome to the hideout. Pick a delver, then press DELVE.");
	}
	else if (SFRules::RecoverDelve(Save->Profile))
	{
		Notice = TEXT("Your last delve was cut short. Your gear is back in the stash.");
	}
	SFRules::FillContracts(Save->Profile);
	SaveProfile();
	OpenMenu(ESFMenu::Hideout);
}

void ASFPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	OpenMenu(ESFMenu::None);
	Super::EndPlay(EndPlayReason);
}

FString ASFPlayerController::SlotName() const
{
#if WITH_EDITOR
	// Each window in the editor's multiplayer test gets its own save.
	const int32 Instance = GetWorld()->GetOutermost()->GetPIEInstanceID();
	if (Instance > 0)
	{
		return FString::Printf(TEXT("Shardfall_%d"), Instance);
	}
#endif
	return TEXT("Shardfall");
}

FSFProfile& ASFPlayerController::Profile()
{
	if (!Save)
	{
		Save = NewObject<USFSaveGame>(this);
		Save->Profile = SFRules::NewProfile();
	}
	return Save->Profile;
}

void ASFPlayerController::SaveProfile()
{
	if (Save)
	{
		UGameplayStatics::SaveGameToSlot(Save, SlotName(), 0);
	}
}

void ASFPlayerController::ResetProfile()
{
	Profile() = SFRules::NewProfile();
	Notice = TEXT("Started over.");
	bHasLastResult = false;
	SaveProfile();
}

ASFDelver* ASFPlayerController::GetDelver() const
{
	return Cast<ASFDelver>(GetPawn());
}

// --- Input ---

UInputAction* ASFPlayerController::MakeAction(const TCHAR* ActionName, bool bAxis)
{
	UInputAction* Action = NewObject<UInputAction>(this, FName(ActionName));
	Action->ValueType = bAxis ? EInputActionValueType::Axis1D : EInputActionValueType::Boolean;
	Actions.Add(Action);
	Handlers.AddDefaulted();
	return Action;
}

void ASFPlayerController::OnPress(const TCHAR* ActionName, const FKey& Key, TFunction<void(ASFDelver&)> Action)
{
	OnHold(ActionName, Key, [Action](ASFDelver& Delver, bool bDown)
	{
		if (bDown)
		{
			Action(Delver);
		}
	});
}

void ASFPlayerController::OnHold(const TCHAR* ActionName, const FKey& Key, TFunction<void(ASFDelver&, bool)> Action)
{
	UInputAction* Input = MakeAction(ActionName);
	Handlers.Last() = Action;
	Mapping->MapKey(Input, Key);
	UEnhancedInputComponent* Bindings = CastChecked<UEnhancedInputComponent>(InputComponent);
	Bindings->BindAction(Input, ETriggerEvent::Started, this, &ASFPlayerController::KeyDown);
	Bindings->BindAction(Input, ETriggerEvent::Completed, this, &ASFPlayerController::KeyUp);
}

void ASFPlayerController::KeyDown(const FInputActionInstance& Instance)
{
	RunKey(Instance.GetSourceAction(), true);
}

void ASFPlayerController::KeyUp(const FInputActionInstance& Instance)
{
	RunKey(Instance.GetSourceAction(), false);
}

void ASFPlayerController::RunKey(const UInputAction* Input, bool bDown)
{
	const int32 Index = Actions.IndexOfByPredicate([Input](const TObjectPtr<UInputAction>& Action) { return Action == Input; });
	ASFDelver* Delver = GetDelver();
	if (Delver && Handlers.IsValidIndex(Index) && Handlers[Index])
	{
		Handlers[Index](*Delver, bDown);
	}
}

void ASFPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	Mapping = NewObject<UInputMappingContext>(this, TEXT("ShardfallKeys"));
	UEnhancedInputComponent* Bindings = CastChecked<UEnhancedInputComponent>(InputComponent);

	UInputAction* MoveForward = MakeAction(TEXT("MoveForward"), true);
	Mapping->MapKey(MoveForward, EKeys::W);
	Mapping->MapKey(MoveForward, EKeys::S).Modifiers.Add(NewObject<UInputModifierNegate>(Mapping));
	Bindings->BindAction(MoveForward, ETriggerEvent::Triggered, this, &ASFPlayerController::Forward);

	UInputAction* MoveRight = MakeAction(TEXT("MoveRight"), true);
	Mapping->MapKey(MoveRight, EKeys::D);
	Mapping->MapKey(MoveRight, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(Mapping));
	Bindings->BindAction(MoveRight, ETriggerEvent::Triggered, this, &ASFPlayerController::Right);

	// To change a key, change it here.
	OnHold(TEXT("Fire"), EKeys::LeftMouseButton, [](ASFDelver& D, bool bDown) { D.Weapon->SetTrigger(bDown); });
	OnHold(TEXT("Aim"), EKeys::RightMouseButton, [](ASFDelver& D, bool bDown) { D.SetAim(bDown); });
	OnHold(TEXT("Sprint"), EKeys::LeftShift, [](ASFDelver& D, bool bDown) { D.SetSprint(bDown); });
	OnHold(TEXT("Interact"), EKeys::E, [](ASFDelver& D, bool bDown) { D.SetInteract(bDown); });
	OnPress(TEXT("Jump"), EKeys::SpaceBar, [](ASFDelver& D) { D.TryJump(); });
	OnPress(TEXT("Roll"), EKeys::LeftControl, [](ASFDelver& D) { D.Roll(); });
	OnPress(TEXT("Crouch"), EKeys::C, [](ASFDelver& D) { if (D.IsLow()) { D.UnCrouch(); } else { D.Crouch(); } });
	OnPress(TEXT("Reload"), EKeys::R, [](ASFDelver& D) { D.Weapon->StartReload(); });
	OnPress(TEXT("First"), EKeys::One, [](ASFDelver& D) { D.Weapon->Select(0); });
	OnPress(TEXT("Second"), EKeys::Two, [](ASFDelver& D) { D.Weapon->Select(1); });
	OnPress(TEXT("SwapUp"), EKeys::MouseScrollUp, [](ASFDelver& D) { D.Weapon->Select(1 - D.Weapon->ActiveSlot); });
	OnPress(TEXT("SwapDown"), EKeys::MouseScrollDown, [](ASFDelver& D) { D.Weapon->Select(1 - D.Weapon->ActiveSlot); });
	OnPress(TEXT("Ability"), EKeys::Q, [](ASFDelver& D) { D.UseAbility(); });
	OnPress(TEXT("Throw"), EKeys::G, [](ASFDelver& D) { D.ThrowGadget(); });
	OnPress(TEXT("NextGadget"), EKeys::X, [](ASFDelver& D) { D.NextGadget(); });
	OnPress(TEXT("Heal"), EKeys::H, [](ASFDelver& D) { D.UseHeal(); });
	OnPress(TEXT("Melee"), EKeys::V, [](ASFDelver& D) { D.Melee(); });
	OnPress(TEXT("Ping"), EKeys::T, [](ASFDelver& D) { D.PingAhead(); });
	OnPress(TEXT("Lamp"), EKeys::F, [](ASFDelver& D) { D.ToggleLamp(); });
	OnPress(TEXT("Backpack"), EKeys::Tab, [this](ASFDelver&) { ToggleBackpack(); });
	// Escape stops play inside the editor, so P does the same job.
	OnPress(TEXT("Pause"), EKeys::P, [this](ASFDelver&) { TogglePause(); });
	OnPress(TEXT("PauseEscape"), EKeys::Escape, [this](ASFDelver&) { TogglePause(); });
}

void ASFPlayerController::Forward(const FInputActionValue& Value)
{
	if (ASFDelver* Delver = GetDelver())
	{
		Delver->AddMovementInput(FRotator(0.0, GetControlRotation().Yaw, 0.0).RotateVector(FVector::ForwardVector), Value.Get<float>());
	}
}

void ASFPlayerController::Right(const FInputActionValue& Value)
{
	if (ASFDelver* Delver = GetDelver())
	{
		Delver->AddMovementInput(FRotator(0.0, GetControlRotation().Yaw + 90.0, 0.0).RotateVector(FVector::ForwardVector), Value.Get<float>());
	}
}

void ASFPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	Look();
	// The backpack is only for people who still have one.
	if (!GetDelver() && (OpenNow == ESFMenu::Backpack || OpenNow == ESFMenu::Pause))
	{
		OpenMenu(ESFMenu::Hideout);
	}
	if (GetDelver() && bWaitingToDeploy)
	{
		bWaitingToDeploy = false;
		CloseMenu();
	}
}

void ASFPlayerController::Look()
{
	if (!GetDelver() || OpenNow != ESFMenu::None)
	{
		return;
	}
	float X = 0.f;
	float Y = 0.f;
	GetInputMouseDelta(X, Y);
	const float Speed = 2.5f * Profile().MouseSensitivity;
	FRotator View = GetControlRotation();
	View.Yaw += X * Speed;
	View.Pitch = FMath::Clamp(FRotator::NormalizeAxis(View.Pitch) + Y * Speed, -80.0, 80.0);
	SetControlRotation(View);
}

// --- Menus ---

void ASFPlayerController::ToggleBackpack()
{
	OpenMenu(OpenNow == ESFMenu::Backpack ? ESFMenu::None : ESFMenu::Backpack);
}

void ASFPlayerController::TogglePause()
{
	OpenMenu(OpenNow == ESFMenu::Pause ? ESFMenu::None : ESFMenu::Pause);
}

void ASFPlayerController::OpenMenu(ESFMenu Menu)
{
	OpenNow = Menu;
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (MenuWidget.IsValid() && Viewport)
	{
		Viewport->RemoveViewportWidgetContent(MenuWidget.ToSharedRef());
	}
	MenuWidget.Reset();
	if (!IsLocalController() || !Viewport)
	{
		return;
	}

	if (Menu == ESFMenu::None)
	{
		bShowMouseCursor = false;
		SetInputMode(FInputModeGameOnly());
		return;
	}
	if (ASFDelver* Delver = GetDelver())
	{
		// Let go of everything, because key-up won't arrive while the menu has the keyboard.
		Delver->Weapon->SetTrigger(false);
		Delver->SetAim(false);
		Delver->SetSprint(false);
		Delver->SetInteract(false);
	}
	SAssignNew(MenuWidget, SSFMenu).Owner(this).Menu(Menu);
	Viewport->AddViewportWidgetContent(MenuWidget.ToSharedRef(), 10);
	bShowMouseCursor = true;
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(MenuWidget);
	SetInputMode(Mode);
}

// --- Going out and coming home ---

void ASFPlayerController::Deploy()
{
	if (bWaitingToDeploy || GetDelver())
	{
		return;
	}
	bWaitingToDeploy = true;
	Notice.Reset();
	bHasLastResult = false;
	const FSFLoadout Loadout = SFRules::BeginDelve(Profile());
	SaveProfile();
	ServerDeploy(Loadout);
}

void ASFPlayerController::ServerDeploy_Implementation(const FSFLoadout& Loadout)
{
	ASFGameMode* Mode = GetWorld()->GetAuthGameMode<ASFGameMode>();
	const FString Refusal = Mode ? Mode->Deploy(*this, Loadout) : FString(TEXT("No game is running."));
	if (!Refusal.IsEmpty())
	{
		ClientDeployRefused(Refusal);
	}
}

void ASFPlayerController::ClientDeployRefused_Implementation(const FString& Reason)
{
	bWaitingToDeploy = false;
	SFRules::RecoverDelve(Profile());
	SaveProfile();
	Notice = Reason + TEXT(" Your gear is back in the stash.");
	OpenMenu(ESFMenu::Hideout);
}

void ASFPlayerController::ClientRaidResult_Implementation(const FSFRaidResult& Result)
{
	bWaitingToDeploy = false;
	SFRules::FinishDelve(Profile(), Result);
	SaveProfile();
	LastResult = Result;
	bHasLastResult = true;
	Notice = Result.bEscaped ? TEXT("You made it out.") : TEXT("You didn't make it. Only your safe pocket came home.");
	OpenMenu(ESFMenu::Hideout);
}

void ASFPlayerController::Abandon()
{
	CloseMenu();
	ServerAbandon();
}

void ASFPlayerController::ServerAbandon_Implementation()
{
	ASFGameMode* Mode = GetWorld()->GetAuthGameMode<ASFGameMode>();
	ASFDelver* Delver = GetDelver();
	if (Mode && Delver)
	{
		Mode->Lose(*Delver, TEXT("gave up"));
	}
}

void ASFPlayerController::HostGame()
{
	SaveProfile();
	UGameplayStatics::OpenLevel(this, FName(MapPath), true, TEXT("listen"));
}

void ASFPlayerController::JoinGame(const FString& Address)
{
	const FString Clean = Address.TrimStartAndEnd();
	if (!Clean.IsEmpty())
	{
		SaveProfile();
		ClientTravel(Clean, TRAVEL_Absolute);
	}
}

void ASFPlayerController::QuitGame()
{
	SaveProfile();
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
