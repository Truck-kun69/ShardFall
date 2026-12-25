#include "Player/SFDelver.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/SpringArmComponent.h"
#include "Machines/SFMachine.h"
#include "Net/UnrealNetwork.h"
#include "Player/SFHealthComponent.h"
#include "Player/SFInventoryComponent.h"
#include "Player/SFWeaponComponent.h"
#include "Rules/SFRules.h"
#include "World/SFField.h"
#include "World/SFGameMode.h"
#include "World/SFGameState.h"
#include "World/SFProjectile.h"
#include "World/SFRegistry.h"
#include "World/SFShapes.h"
#include "World/SFTuning.h"

namespace
{
	constexpr float WalkSpeed = 430.f;
	constexpr float SprintSpeed = 690.f;
	constexpr float AimSpeed = 270.f;
	constexpr float CrawlSpeed = 110.f;
	constexpr float RollSeconds = 0.45f;
	constexpr float BleedSeconds = 35.f;
	constexpr float InteractReach = 270.f;
}

ASFDelver::ASFDelver()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = true;
	// Friends show on the HUD wherever they are.
	bAlwaysRelevant = true;

	GetCapsuleComponent()->InitCapsuleSize(36.f, 90.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = WalkSpeed;
	Move->MaxWalkSpeedCrouched = 230.f;
	Move->JumpZVelocity = 460.f;
	Move->AirControl = 0.35f;
	Move->BrakingDecelerationWalking = 1800.f;
	Move->GetNavAgentPropertiesRef().bCanCrouch = true;
	Move->SetCrouchedHalfHeight(60.f);

	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(GetCapsuleComponent());
	Arm->SetRelativeLocation(FVector(0.0, 0.0, 60.0));
	Arm->SocketOffset = FVector(0.0, 65.0, 12.0);
	Arm->TargetArmLength = 320.f;
	Arm->bUsePawnControlRotation = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Arm);

	Lamp = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(GetCapsuleComponent());
	Lamp->SetRelativeLocation(FVector(35.0, 0.0, 55.0));
	Lamp->SetOuterConeAngle(28.f);
	Lamp->SetAttenuationRadius(3500.f);
	Lamp->SetIntensity(60000.f);
	Lamp->SetVisibility(false);

	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	GunRoot = CreateDefaultSubobject<USceneComponent>(TEXT("GunRoot"));
	GunRoot->SetupAttachment(Body);
	GunRoot->SetRelativeLocation(FVector(28.0, 30.0, 34.0));

	Health = CreateDefaultSubobject<USFHealthComponent>(TEXT("Health"));
	Inventory = CreateDefaultSubobject<USFInventoryComponent>(TEXT("Inventory"));
	Weapon = CreateDefaultSubobject<USFWeaponComponent>(TEXT("Weapon"));

	Kills.SetNumZeroed(SFCatalog::Machines().Num());
}

void ASFDelver::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASFDelver, Operative);
	DOREPLIFETIME(ASFDelver, bAiming);
	DOREPLIFETIME(ASFDelver, bSprinting);
	DOREPLIFETIME(ASFDelver, bDowned);
	DOREPLIFETIME(ASFDelver, bLamp);
	DOREPLIFETIME_CONDITION(ASFDelver, AbilityReadyAt, COND_OwnerOnly);
}

void ASFDelver::SetLoadout(const FSFLoadout& Loadout)
{
	Operative = Loadout.Operative;
	Workshop = Loadout.Workshop;
	Inventory->SetLoadout(Loadout);
	Weapon->FillMagazines();
	const float MaxHealth = 100.f + 10.f * SFRules::WorkshopLevel(Workshop, ESFWorkshop::Hearth);
	const float MaxShield = 50.f + 15.f * SFRules::WorkshopLevel(Workshop, ESFWorkshop::WardPlating) + SFCatalog::Operative(Operative).BonusShield;
	Health->Fill(MaxHealth, MaxShield);
}

void ASFDelver::BeginPlay()
{
	Super::BeginPlay();
	DeployedAt = GetWorld()->GetTimeSeconds();
	MaxStamina = 100.f * SFCatalog::Operative(Operative).StaminaScale;
	Stamina = MaxStamina;
	Health->OnHurt.AddUObject(this, &ASFDelver::OnHurt);
	Health->OnDepleted.AddUObject(this, &ASFDelver::OnDepleted);
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Delvers.Add(this);
		Registry->Interactables.Add(this);
	}
	BuildBody();
}

void ASFDelver::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Delvers.Remove(this);
		Registry->Interactables.Remove(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ASFDelver::BuildBody()
{
	const FLinearColor Coat = SFCatalog::Operative(Operative).Color;
	const FLinearColor Leather(0.13f, 0.09f, 0.06f);
	const FLinearColor Skin(0.45f, 0.30f, 0.22f);
	const FLinearColor Steel(0.10f, 0.11f, 0.13f);
	const auto Part = [this](USceneComponent* Parent, ESFShape Shape, const FVector& Where, const FVector& Size, const FLinearColor& Color, const FRotator& Turn = FRotator::ZeroRotator)
	{
		return SFShapes::Add(this, Parent, Shape, Where, Size, Color, ESFCollision::None, Turn);
	};
	// A long coat, a wide hat, a scarf and a pack: easy to tell from a machine at any distance.
	Part(Body, ESFShape::Cone, FVector(0.0, 0.0, -8.0), FVector(74.0, 74.0, 96.0), Coat * 0.55f);
	Part(Body, ESFShape::Cylinder, FVector(0.0, 0.0, 20.0), FVector(44.0, 50.0, 52.0), Coat * 0.7f);
	Part(Body, ESFShape::Sphere, FVector(2.0, 0.0, 62.0), FVector(30.0), Skin);
	Part(Body, ESFShape::Cylinder, FVector(0.0, 0.0, 74.0), FVector(62.0, 62.0, 4.0), Leather);
	Part(Body, ESFShape::Cone, FVector(-3.0, 0.0, 88.0), FVector(34.0, 34.0, 30.0), Leather, FRotator(14.f, 0.f, 0.f));
	Part(Body, ESFShape::Cylinder, FVector(0.0, 0.0, 46.0), FVector(42.0, 42.0, 10.0), Coat * 1.3f);
	Part(Body, ESFShape::Cube, FVector(-34.0, 0.0, 20.0), FVector(26.0, 44.0, 52.0), Leather);
	LegLeft = Part(Body, ESFShape::Cylinder, FVector(0.0, -13.0, -62.0), FVector(17.0, 17.0, 54.0), Leather);
	LegRight = Part(Body, ESFShape::Cylinder, FVector(0.0, 13.0, -62.0), FVector(17.0, 17.0, 54.0), Leather);
	Part(GunRoot, ESFShape::Cube, FVector(0.0, 0.0, -9.0), FVector(8.0, 6.0, 18.0), Leather);
	GunBarrel = Part(GunRoot, ESFShape::Cube, FVector(25.0, 0.0, 4.0), FVector(60.0, 6.0, 10.0), Steel);
}

// --- Every frame ---

void ASFDelver::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Speed follows replicated state, so the server and every client agree on it.
	const double Now = GetWorld()->GetTimeSeconds();
	float Speed = bDowned ? CrawlSpeed : bAiming ? AimSpeed : bSprinting ? SprintSpeed : WalkSpeed;
	Speed *= Inventory->Load() > 0.85f ? 0.85f : 1.f;
	Speed *= Now < HasteUntil ? 1.25f : 1.f;
	GetCharacterMovement()->MaxWalkSpeed = Speed;

	RollLeft = FMath::Max(0.f, RollLeft - DeltaSeconds);
	if (HasAuthority())
	{
		Health->bInvulnerable = RollLeft > RollSeconds * 0.25f;
		if (bDowned)
		{
			BleedLeft -= DeltaSeconds;
			if (BleedLeft <= 0.f || !AnyFriendStanding())
			{
				if (ASFGameMode* Mode = GetWorld()->GetAuthGameMode<ASFGameMode>())
				{
					Mode->Lose(*this, TEXT("was lost"));
					return;
				}
			}
		}
	}
	if (IsLocallyControlled())
	{
		TickOwner(DeltaSeconds);
	}
	TickBody(DeltaSeconds);
}

void ASFDelver::TickOwner(float DeltaSeconds)
{
	const FSFWeaponDef* Def = Weapon->Current();
	const float WantedFOV = bAiming && Def ? Def->AimFOV : bSprinting ? 96.f : 90.f;
	Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, WantedFOV, DeltaSeconds, 14.f));
	Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, bAiming ? 165.f : 320.f, DeltaSeconds, 14.f);

	// Sprinting is a wish: it only happens while moving, able and not doing something else.
	const bool bMoving = GetVelocity().Size2D() > 100.0;
	const bool bSprint = bWantsSprint && bMoving && !bAiming && CanAct() && !IsLow() && Stamina > 1.f && UseLeft <= 0.f;
	if (bSprint != bSprinting)
	{
		bSprinting = bSprint;
		ServerSetSprint(bSprint);
	}
	if (bSprinting)
	{
		Stamina = FMath::Max(0.f, Stamina - 13.f * DeltaSeconds);
		StaminaPause = 0.7f;
		Weapon->CancelReload();
	}
	StaminaPause -= DeltaSeconds;
	if (StaminaPause <= 0.f)
	{
		Stamina = FMath::Min(MaxStamina, Stamina + 26.f * DeltaSeconds);
	}

	// Recoil climbs over a few frames so it feels like a push, not a jump.
	if (KickLeft > 0.f && Controller)
	{
		const float Step = FMath::Min(KickLeft, KickLeft * 18.f * DeltaSeconds + 0.01f);
		KickLeft -= Step;
		FRotator View = Controller->GetControlRotation();
		View.Pitch = FMath::Clamp(FRotator::NormalizeAxis(View.Pitch) + Step, -80.0, 80.0);
		View.Yaw += FMath::FRandRange(-0.25f, 0.25f) * Step;
		Controller->SetControlRotation(View);
	}

	// Healing takes time, and stops if you're knocked down.
	if (UseLeft > 0.f)
	{
		UseLeft -= DeltaSeconds;
		if (!CanAct())
		{
			UseLeft = 0.f;
		}
		else if (UseLeft <= 0.f)
		{
			UseLeft = 0.f;
			ServerUseHeal(Using);
			if (Using == FName(TEXT("heal_stim")))
			{
				Stamina = MaxStamina;
				HasteUntil = GetWorld()->GetTimeSeconds() + 8.0;
			}
		}
	}

	if (Gadget.IsNone() || Inventory->Count(Gadget) <= 0)
	{
		NextGadget();
	}

	UpdateFocus();
	const ISFInteractable* Target = Cast<ISFInteractable>(Focus.Get());
	if (bInteractHeld && Target && CanAct())
	{
		InteractProgress += DeltaSeconds / FMath::Max(0.05f, Target->HoldSeconds());
		if (InteractProgress >= 1.f)
		{
			InteractProgress = 0.f;
			ServerInteract(Focus.Get());
		}
	}
	else
	{
		InteractProgress = 0.f;
	}
}

void ASFDelver::UpdateFocus()
{
	const USFRegistry* Registry = USFRegistry::Get(this);
	if (!Registry || !Controller || !CanAct())
	{
		Focus = nullptr;
		return;
	}
	const FVector Look = Controller->GetControlRotation().Vector();
	AActor* Best = nullptr;
	double BestScore = 0.0;
	for (const TWeakObjectPtr<AActor>& Weak : Registry->Interactables)
	{
		AActor* Actor = Weak.Get();
		if (!Actor || Actor == this)
		{
			continue;
		}
		const FVector Offset = Actor->GetActorLocation() - GetActorLocation();
		const double Distance = Offset.Size();
		const ISFInteractable* Item = Cast<ISFInteractable>(Actor);
		if (Distance > InteractReach || !Item || !Item->CanInteract(*this))
		{
			continue;
		}
		// Prefer what you're looking at, then what's closest.
		const double Score = 2.0 + FVector::DotProduct(Look.GetSafeNormal2D(), Offset.GetSafeNormal2D()) - Distance / InteractReach;
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Actor;
		}
	}
	if (Focus.Get() != Best)
	{
		Focus = Best;
		InteractProgress = 0.f;
	}
}

void ASFDelver::TickBody(float DeltaSeconds)
{
	if (!LegLeft || !LegRight || !GunBarrel)
	{
		return;
	}
	const float Speed = static_cast<float>(GetVelocity().Size2D());
	const bool bAirborne = GetCharacterMovement()->IsFalling();
	Stride += Speed * DeltaSeconds * 0.022f;
	const float Swing = bAirborne ? 18.f : FMath::Sin(Stride) * FMath::Min(38.f, Speed * 0.08f);
	LegLeft->SetRelativeRotation(FRotator(Swing, 0.f, 0.f));
	LegRight->SetRelativeRotation(FRotator(-Swing, 0.f, 0.f));

	// The whole body tumbles during a roll and lies flat when downed.
	const float RollAlpha = RollLeft > 0.f ? 1.f - RollLeft / RollSeconds : 0.f;
	const float Pitch = bDowned ? -80.f : -360.f * RollAlpha;
	const float Bob = bAirborne || bDowned ? 0.f : FMath::Abs(FMath::Sin(Stride)) * FMath::Min(5.f, Speed * 0.01f);
	const float Drop = (bDowned ? -55.f : RollLeft > 0.f ? -30.f : 0.f) + (IsLow() ? 6.f : 0.f);
	Body->SetRelativeLocation(FVector(0.0, 0.0, Drop + Bob));
	Body->SetRelativeRotation(FRotator(Pitch, 0.f, 0.f));
	Body->SetRelativeScale3D(FVector(1.0, 1.0, IsLow() ? 0.72 : 1.0));
	GunRoot->SetRelativeRotation(FRotator(bSprinting ? -35.0 : FRotator::NormalizeAxis(GetBaseAimRotation().Pitch), 0.0, 0.0));
	Lamp->SetWorldRotation(GetBaseAimRotation());

	const FSFItemStack& Held = Inventory->Hand(Weapon->ActiveSlot);
	if (Held.Id != ShownWeapon)
	{
		ShownWeapon = Held.Id;
		const FSFWeaponDef* Def = SFCatalog::FindWeapon(Held.Id);
		GunRoot->SetVisibility(Def != nullptr, true);
		if (Def)
		{
			const float Thick = Def->Damage > 60.f || Def->Pellets > 1 ? 13.f : 9.f;
			GunBarrel->SetRelativeScale3D(FVector(Def->Length, Thick * 0.7f, Thick) / 100.0);
			GunBarrel->SetRelativeLocation(FVector(Def->Length * 0.5f - 8.f, 0.f, 4.f));
			SFShapes::SetColor(GunBarrel, SFCatalog::RarityColor(Held.Rarity) * 0.35f);
		}
	}
}

FVector ASFDelver::MuzzleLocation() const
{
	const FRotator Aim = GetBaseAimRotation();
	const FVector Shoulder = GetActorLocation() + FVector(0.0, 0.0, IsLow() ? 26.0 : 42.0) + FRotator(0.0, Aim.Yaw, 0.0).RotateVector(FVector(0.0, 30.0, 0.0));
	return Shoulder + Aim.Vector() * 62.0;
}

float ASFDelver::DamageScale() const
{
	return SFCatalog::Operative(Operative).DamageScale * USFTuning::Get().PlayerDamageScale * (1.f + 0.04f * SFRules::WorkshopLevel(Workshop, ESFWorkshop::GunBench));
}

bool ASFDelver::IsLow() const
{
	return GetCharacterMovement()->IsCrouching();
}

FString ASFDelver::DelverName() const
{
	// Alone, your computer's name would look odd in messages, so use the delver's.
	const APlayerState* State = GetNetMode() == NM_Standalone ? nullptr : GetPlayerState();
	return State ? State->GetPlayerName().Left(16) : SFCatalog::Operative(Operative).Name;
}

float ASFDelver::AbilityCooldownAlpha() const
{
	const ASFGameState* State = ASFGameState::Get(this);
	const float Left = State ? static_cast<float>(AbilityReadyAt - State->GetServerWorldTimeSeconds()) : 0.f;
	return FMath::Clamp(Left / SFCatalog::Operative(Operative).AbilityCooldown, 0.f, 1.f);
}

// --- Movement ---

void ASFDelver::SetSprint(bool bWanted)
{
	bWantsSprint = bWanted;
	if (bWanted && IsLow())
	{
		UnCrouch();
	}
}

void ASFDelver::StopSprinting()
{
	bWantsSprint = false;
}

void ASFDelver::ServerSetSprint_Implementation(bool bWanted)
{
	bSprinting = bWanted;
}

void ASFDelver::SetAim(bool bWanted)
{
	if (bAiming != bWanted)
	{
		bAiming = bWanted;
		ServerSetAim(bWanted);
	}
}

void ASFDelver::ServerSetAim_Implementation(bool bWanted)
{
	bAiming = bWanted;
}

bool ASFDelver::SpendStamina(float Amount)
{
	if (Stamina < Amount)
	{
		return false;
	}
	Stamina -= Amount;
	StaminaPause = 0.7f;
	return true;
}

void ASFDelver::TryJump()
{
	if (CanAct() && !GetCharacterMovement()->IsFalling() && SpendStamina(8.f))
	{
		UnCrouch();
		Jump();
	}
}

void ASFDelver::Roll()
{
	if (!CanAct() || IsRolling() || GetCharacterMovement()->IsFalling() || !SpendStamina(24.f))
	{
		return;
	}
	Weapon->CancelReload();
	UseLeft = 0.f;
	FVector Direction = GetLastMovementInputVector().GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = GetActorForwardVector();
	}
	if (!HasAuthority())
	{
		LaunchRoll(Direction);
	}
	ServerRoll(Direction);
}

void ASFDelver::LaunchRoll(const FVector& Direction)
{
	RollLeft = RollSeconds;
	LaunchCharacter(Direction * 880.0 + FVector(0.0, 0.0, 170.0), true, true);
}

void ASFDelver::ServerRoll_Implementation(FVector_NetQuantizeNormal Direction)
{
	if (CanAct() && !IsRolling())
	{
		LaunchRoll(Direction);
		MulticastRoll(Direction);
	}
}

void ASFDelver::MulticastRoll_Implementation(FVector_NetQuantizeNormal Direction)
{
	if (!HasAuthority() && !IsLocallyControlled())
	{
		RollLeft = RollSeconds;
	}
}

void ASFDelver::Kick(float Degrees)
{
	KickLeft = FMath::Min(KickLeft + Degrees, 6.f);
}

// --- Interacting and reviving ---

void ASFDelver::SetInteract(bool bHeld)
{
	bInteractHeld = bHeld;
}

void ASFDelver::ServerInteract_Implementation(AActor* Target)
{
	ISFInteractable* Item = Cast<ISFInteractable>(Target);
	if (Item && CanAct() && FVector::Dist(Target->GetActorLocation(), GetActorLocation()) < InteractReach + 150.f && Item->CanInteract(*this))
	{
		Item->Interact(*this);
	}
}

bool ASFDelver::CanInteract(const ASFDelver& Who) const
{
	return bDowned && !bGone && &Who != this;
}

FString ASFDelver::Prompt(const ASFDelver& Who) const
{
	return TEXT("Revive ") + DelverName();
}

void ASFDelver::Interact(ASFDelver& Who)
{
	bDowned = false;
	Health->Health = 35.f;
	ASFGameState::PlayCue(this, ESFCue::Heal, GetActorLocation(), 0.f);
	ASFGameState::Announce(this, Who.DelverName() + TEXT(" revived ") + DelverName());
}

bool ASFDelver::AnyFriendStanding() const
{
	const USFRegistry* Registry = USFRegistry::Get(this);
	return Registry && Registry->Delvers.ContainsByPredicate([this](const TWeakObjectPtr<ASFDelver>& Other)
	{
		return Other.IsValid() && Other.Get() != this && Other->CanAct();
	});
}

// --- Being hurt ---

void ASFDelver::OnHurt(float Amount, AActor* Causer, const FVector& From)
{
	ClientHurt(From);
}

void ASFDelver::ClientHurt_Implementation(FVector_NetQuantize From)
{
	LastHurtAt = GetWorld()->GetTimeSeconds();
	LastHurtFrom = From;
	SFEffects::PlayFlat(GetWorld(), ESFSound::Hurt, 0.6f, FMath::FRandRange(0.9f, 1.1f));
}

void ASFDelver::OnDepleted(AActor* Causer)
{
	if (bDowned || bGone)
	{
		return;
	}
	bDowned = true;
	bAiming = false;
	bSprinting = false;
	BleedLeft = BleedSeconds;
	// Alone, or the last one standing: Tick ends it on the next frame.
	if (AnyFriendStanding())
	{
		ASFGameState::Announce(this, DelverName() + TEXT(" is down"));
	}
}

// --- Abilities, gadgets and healing ---

void ASFDelver::UseAbility()
{
	if (!CanAct() || AbilityCooldownAlpha() > 0.f || !Controller)
	{
		return;
	}
	const FVector Direction = Controller->GetControlRotation().Vector();
	if (Operative == ESFOperative::Stormwright && !HasAuthority())
	{
		LaunchGale(Direction);
	}
	ServerAbility(MuzzleLocation(), Direction);
}

void ASFDelver::LaunchGale(const FVector& Direction)
{
	LaunchCharacter(Direction.GetSafeNormal2D() * 1500.0 + FVector(0.0, 0.0, 620.0), true, true);
}

void ASFDelver::ServerAbility_Implementation(FVector_NetQuantize From, FVector_NetQuantizeNormal Direction)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (!CanAct() || Now < AbilityReadyAt - 0.1 || FVector::Dist(From, GetActorLocation()) > 300.0)
	{
		return;
	}
	AbilityReadyAt = Now + SFCatalog::Operative(Operative).AbilityCooldown;
	switch (Operative)
	{
	case ESFOperative::Warden:
	{
		const FVector Ahead = GetActorLocation() + FVector(Direction).GetSafeNormal2D() * 190.0 - FVector(0.0, 0.0, 90.0);
		ASFField::Place(GetWorld(), ESFFieldKind::Barrier, Ahead, static_cast<float>(FVector(Direction).Rotation().Yaw), 240.f, 12.f, 0.f, this);
		ASFGameState::PlayCue(this, ESFCue::GateOpen, Ahead, 200.f);
		break;
	}
	case ESFOperative::Sparkcaller:
		USFRegistry::Get(this)->Blast(GetActorLocation(), 1100.f, 20.f, this, false, true, 4.f);
		ASFGameState::PlayCue(this, ESFCue::Shock, GetActorLocation(), 1000.f);
		break;
	case ESFOperative::Emberwitch:
		ASFProjectile::Launch(GetWorld(), ESFPayload::WitchFire, From, FVector(Direction) * 1900.0 + FVector(0.0, 0.0, 250.0), this);
		break;
	case ESFOperative::Stormwright:
		LaunchGale(Direction);
		ASFGameState::PlayCue(this, ESFCue::Zap, GetActorLocation(), 0.f);
		break;
	}
}

void ASFDelver::NextGadget()
{
	TArray<FName> Owned;
	for (const FSFItemDef& Def : SFCatalog::Items())
	{
		if (Def.Kind == ESFItemKind::Gadget && Inventory->Count(Def.Id) > 0)
		{
			Owned.Add(Def.Id);
		}
	}
	const int32 Now = Owned.IndexOfByKey(Gadget);
	Gadget = Owned.Num() > 0 ? Owned[(Now + 1) % Owned.Num()] : FName();
}

void ASFDelver::ThrowGadget()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (CanAct() && Controller && Now >= NextThrowAt && !Gadget.IsNone() && Inventory->Count(Gadget) > 0)
	{
		NextThrowAt = Now + 0.8;
		Weapon->CancelReload();
		ServerThrow(Gadget, MuzzleLocation(), Controller->GetControlRotation().Vector());
	}
}

void ASFDelver::ServerThrow_Implementation(FName Item, FVector_NetQuantize From, FVector_NetQuantizeNormal Direction)
{
	ESFPayload Payload = ESFPayload::Frag;
	if (CanAct() && FVector::Dist(From, GetActorLocation()) < 300.0 && ASFProjectile::PayloadFor(Item, Payload) && Inventory->Spend(Item, 1))
	{
		ASFProjectile::Launch(GetWorld(), Payload, From, FVector(Direction) * 1650.0 + FVector(0.0, 0.0, 280.0), this);
	}
}

void ASFDelver::UseHeal(FName Specific)
{
	if (!CanAct() || UseLeft > 0.f)
	{
		return;
	}
	FName Pick = Specific;
	if (Pick.IsNone())
	{
		// Patch flesh first when it's low, then the shield.
		const float Missing = Health->MaxHealth - Health->Health;
		const bool bShieldLow = Health->Shield < Health->MaxShield - 5.f && Inventory->Count(TEXT("heal_shield")) > 0;
		if (Missing > 55.f && Inventory->Count(TEXT("heal_medkit")) > 0) { Pick = TEXT("heal_medkit"); }
		else if (Missing > 15.f && Inventory->Count(TEXT("heal_bandage")) > 0) { Pick = TEXT("heal_bandage"); }
		else if (bShieldLow) { Pick = TEXT("heal_shield"); }
		else if (Missing > 15.f && Inventory->Count(TEXT("heal_medkit")) > 0) { Pick = TEXT("heal_medkit"); }
	}
	const FSFItemDef* Def = SFCatalog::FindItem(Pick);
	if (!Def || Def->Kind != ESFItemKind::Heal || Inventory->Count(Pick) <= 0)
	{
		return;
	}
	Using = Pick;
	UseTotal = Pick == FName(TEXT("heal_medkit")) ? 4.f : Pick == FName(TEXT("heal_stim")) ? 0.7f : 1.8f;
	UseLeft = UseTotal;
	Weapon->CancelReload();
}

void ASFDelver::ServerUseHeal_Implementation(FName Item)
{
	const FSFItemDef* Def = SFCatalog::FindItem(Item);
	if (!CanAct() || !Def || Def->Kind != ESFItemKind::Heal || !Inventory->Spend(Item, 1))
	{
		return;
	}
	if (Item == FName(TEXT("heal_bandage"))) { Health->Heal(30.f); }
	else if (Item == FName(TEXT("heal_medkit"))) { Health->Heal(80.f); }
	else if (Item == FName(TEXT("heal_shield"))) { Health->Recharge(50.f); }
	else if (Item == FName(TEXT("heal_stim"))) { HasteUntil = GetWorld()->GetTimeSeconds() + 8.0; }
	ASFGameState::PlayCue(this, ESFCue::Heal, GetActorLocation(), 0.f);
}

void ASFDelver::Melee()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (CanAct() && Now >= NextMeleeAt && SpendStamina(10.f))
	{
		NextMeleeAt = Now + 0.7;
		Weapon->CancelReload();
		const FVector Start = MuzzleLocation();
		SFEffects::Beam(GetWorld(), Start, Start + GetActorForwardVector() * 90.0, 7.f, SFCatalog::Operative(Operative).Color, 0.12f);
		ServerMelee();
	}
}

void ASFDelver::ServerMelee_Implementation()
{
	const USFRegistry* Registry = USFRegistry::Get(this);
	if (!CanAct() || !Registry)
	{
		return;
	}
	const TArray<TWeakObjectPtr<ASFMachine>> Targets = Registry->Machines;
	for (const TWeakObjectPtr<ASFMachine>& Machine : Targets)
	{
		if (!Machine.IsValid())
		{
			continue;
		}
		const FVector Offset = Machine->GetActorLocation() - GetActorLocation();
		if (Offset.Size2D() < 190.f + Machine->GetSimpleCollisionRadius() && FVector::DotProduct(Offset.GetSafeNormal2D(), GetActorForwardVector()) > 0.3)
		{
			// A hit from behind on something that hasn't noticed you is worth the risk.
			Machine->Health->Hurt((Machine->IsUnaware() ? 160.f : 40.f) * DamageScale(), this, GetActorLocation());
			ASFGameState::PlayCue(this, ESFCue::Zap, Machine->GetActorLocation(), 0.f);
		}
	}
}

void ASFDelver::PingAhead()
{
	if (!Controller)
	{
		return;
	}
	FVector Eye;
	FRotator View;
	Controller->GetPlayerViewPoint(Eye, View);
	FHitResult Hit;
	const FCollisionQueryParams Params(FName(TEXT("SFPing")), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + View.Vector() * 25000.0, ECC_Visibility, Params))
	{
		ServerPing(Hit.ImpactPoint);
	}
}

void ASFDelver::ServerPing_Implementation(FVector_NetQuantize Location)
{
	if (ASFGameState* State = ASFGameState::Get(this))
	{
		State->MulticastPing(Location, DelverName());
	}
}

void ASFDelver::ToggleLamp()
{
	ServerSetLamp(!bLamp);
}

void ASFDelver::ServerSetLamp_Implementation(bool bOn)
{
	bLamp = bOn;
	OnRep_Lamp();
}

void ASFDelver::OnRep_Lamp()
{
	Lamp->SetVisibility(bLamp);
}
