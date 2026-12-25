#include "Player/SFWeaponComponent.h"

#include "Engine/World.h"
#include "Machines/SFMachine.h"
#include "Net/UnrealNetwork.h"
#include "Player/SFDelver.h"
#include "Player/SFHealthComponent.h"
#include "Player/SFInventoryComponent.h"
#include "Rules/SFRules.h"
#include "World/SFEffects.h"
#include "World/SFProjectile.h"
#include "World/SFRegistry.h"
#include "World/SFTuning.h"

USFWeaponComponent::USFWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void USFWeaponComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(USFWeaponComponent, ActiveSlot);
	DOREPLIFETIME_CONDITION(USFWeaponComponent, MagazineA, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(USFWeaponComponent, MagazineB, COND_OwnerOnly);
}

ASFDelver* USFWeaponComponent::Delver() const
{
	return CastChecked<ASFDelver>(GetOwner());
}

const FSFItemStack& USFWeaponComponent::CurrentStack() const
{
	return Delver()->Inventory->Hand(ActiveSlot);
}

const FSFWeaponDef* USFWeaponComponent::Current() const
{
	return SFCatalog::FindWeapon(CurrentStack().Id);
}

int32 USFWeaponComponent::MagazineCapacity() const
{
	const FSFWeaponDef* Def = Current();
	return Def ? SFRules::MagazineSize(*Def, CurrentStack()) : 0;
}

int32 USFWeaponComponent::Reserve() const
{
	const FSFWeaponDef* Def = Current();
	return Def ? Delver()->Inventory->Count(Def->Ammo) : 0;
}

float USFWeaponComponent::ReloadAlpha() const
{
	return IsReloading() ? 1.f - ReloadLeft / FMath::Max(0.01f, ReloadTotal) : 0.f;
}

float USFWeaponComponent::Spread() const
{
	const FSFWeaponDef* Def = Current();
	if (!Def)
	{
		return 1.f;
	}
	float Angle = Delver()->bAiming ? Def->AimSpread : Def->HipSpread;
	Angle += Bloom + (Delver()->GetVelocity().Size2D() > 250.0 ? 0.8f : 0.f);
	return CurrentStack().Mod == FName(TEXT("mod_grip")) ? Angle * 0.5f : Angle;
}

void USFWeaponComponent::FillMagazines()
{
	for (int32 Slot = 0; Slot < 2; ++Slot)
	{
		const FSFItemStack& Stack = Delver()->Inventory->Hand(Slot);
		const FSFWeaponDef* Def = SFCatalog::FindWeapon(Stack.Id);
		MagazineRef(Slot) = Def ? SFRules::MagazineSize(*Def, Stack) : 0;
	}
	ActiveSlot = Delver()->Inventory->Primary.IsValid() ? 0 : 1;
}

void USFWeaponComponent::OnWeaponSwapped(int32 Slot)
{
	MagazineRef(Slot) = 0;
}

void USFWeaponComponent::SetTrigger(bool bHeld)
{
	bTrigger = bHeld;
	bFiredThisPull = false;
}

void USFWeaponComponent::Select(int32 Slot)
{
	if (Slot != ActiveSlot && Delver()->Inventory->Hand(Slot).IsValid())
	{
		CancelReload();
		Bloom = 0.f;
		NextShotAt = GetWorld()->GetTimeSeconds() + 0.35;
		ActiveSlot = Slot;
		ServerSelect(Slot);
		SFEffects::PlayFlat(GetWorld(), ESFSound::Reload, 0.3f, 1.3f);
	}
}

void USFWeaponComponent::ServerSelect_Implementation(int32 Slot)
{
	ActiveSlot = Slot == 0 ? 0 : 1;
}

void USFWeaponComponent::StartReload()
{
	const FSFWeaponDef* Def = Current();
	if (!Def || IsReloading() || Magazine() >= MagazineCapacity() || Reserve() <= 0)
	{
		return;
	}
	ReloadTotal = SFRules::ReloadSeconds(*Def, CurrentStack()) * SFCatalog::Operative(Delver()->Operative).ReloadScale;
	ReloadLeft = ReloadTotal;
	SFEffects::PlayFlat(GetWorld(), ESFSound::Reload, 0.5f, 0.9f);
}

void USFWeaponComponent::CancelReload()
{
	ReloadLeft = 0.f;
}

void USFWeaponComponent::ServerReload_Implementation(int32 Slot)
{
	if (Slot != 0 && Slot != 1)
	{
		return;
	}
	const FSFItemStack& Stack = Delver()->Inventory->Hand(Slot);
	const FSFWeaponDef* Def = SFCatalog::FindWeapon(Stack.Id);
	if (!Def)
	{
		return;
	}
	const int32 Wanted = SFRules::MagazineSize(*Def, Stack) - MagazineRef(Slot);
	const int32 Loaded = FMath::Min(Wanted, Delver()->Inventory->Count(Def->Ammo));
	if (Loaded > 0 && Delver()->Inventory->Spend(Def->Ammo, Loaded))
	{
		MagazineRef(Slot) += Loaded;
	}
}

void USFWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Delver()->IsLocallyControlled())
	{
		return;
	}
	Bloom = FMath::FInterpTo(Bloom, 0.f, DeltaTime, 7.f);

	if (IsReloading())
	{
		ReloadLeft -= DeltaTime;
		if (ReloadLeft <= 0.f)
		{
			ReloadLeft = 0.f;
			ServerReload(ActiveSlot);
			SFEffects::PlayFlat(GetWorld(), ESFSound::Reload, 0.6f, 1.2f);
		}
	}

	const FSFWeaponDef* Def = Current();
	if (!bTrigger || !Def || !Delver()->CanAct() || GetWorld()->GetTimeSeconds() < NextShotAt || (!Def->bAutomatic && bFiredThisPull))
	{
		return;
	}
	if (Magazine() <= 0)
	{
		if (!IsReloading())
		{
			if (!bFiredThisPull)
			{
				SFEffects::PlayFlat(GetWorld(), ESFSound::Dry, 0.5f);
			}
			bFiredThisPull = true;
			StartReload();
		}
		return;
	}
	CancelReload();
	Fire();
}

void USFWeaponComponent::Fire()
{
	const FSFWeaponDef& Def = *Current();
	ASFDelver* Shooter = Delver();
	bFiredThisPull = true;
	NextShotAt = GetWorld()->GetTimeSeconds() + 60.0 / Def.RoundsPerMinute;
	Shooter->StopSprinting();

	FVector Eye;
	FRotator View;
	Shooter->GetController()->GetPlayerViewPoint(Eye, View);
	const FVector Muzzle = Shooter->MuzzleLocation();

	FCollisionQueryParams Params(FName(TEXT("SFShot")), false, Shooter);
	TArray<FSFShotHit> Hits;
	TArray<FVector_NetQuantize> Ends;
	FVector FirstDirection = View.Vector();
	for (int32 Pellet = 0; Pellet < Def.Pellets; ++Pellet)
	{
		// Aim from the camera, then shoot from the gun, so walls beside you still count.
		const FVector Aim = FMath::VRandCone(View.Vector(), FMath::DegreesToRadians(Spread()));
		FHitResult Seen;
		FVector Point = Eye + Aim * Def.Range;
		if (GetWorld()->LineTraceSingleByChannel(Seen, Eye, Point, ECC_Visibility, Params)
			&& FVector::DotProduct(Seen.ImpactPoint - Muzzle, View.Vector()) > 0.0)
		{
			Point = Seen.ImpactPoint;
		}
		const FVector Direction = (Point - Muzzle).GetSafeNormal();
		if (Pellet == 0)
		{
			FirstDirection = Direction;
		}

		FSFShotHit Shot;
		Shot.End = Muzzle + Direction * Def.Range;
		FHitResult Hit;
		if (Def.ProjectileSpeed <= 0.f && GetWorld()->LineTraceSingleByChannel(Hit, Muzzle, Muzzle + Direction * Def.Range, ECC_Visibility, Params))
		{
			Shot.End = Hit.ImpactPoint;
			if (const ASFMachine* Machine = Cast<ASFMachine>(Hit.GetActor()))
			{
				Shot.Target = Hit.GetActor();
				Shot.bWeakPoint = Machine->IsWeakPoint(Hit.GetComponent());
			}
		}
		Hits.Add(Shot);
		Ends.Add(Shot.End);
	}

	// Show it now; the server will tell everyone else.
	ShowShot(Def, Muzzle, Ends);
	if (!Shooter->HasAuthority())
	{
		MagazineRef(ActiveSlot) -= 1;
	}
	ServerFire(Muzzle, FirstDirection, Hits);

	const float Steady = CurrentStack().Mod == FName(TEXT("mod_grip")) ? 0.5f : 1.f;
	Bloom = FMath::Min(Bloom + Def.Recoil * 0.55f, 4.f);
	Shooter->Kick(Def.Recoil * Steady * (Shooter->bAiming ? 0.75f : 1.f));
}

void USFWeaponComponent::ServerFire_Implementation(FVector_NetQuantize Muzzle, FVector_NetQuantizeNormal Direction, const TArray<FSFShotHit>& Hits)
{
	ASFDelver* Shooter = Delver();
	const FSFWeaponDef* Def = Current();
	const double Now = GetWorld()->GetTimeSeconds();
	// Allow a little slack for uneven network timing.
	if (!Def || !Shooter->CanAct() || MagazineRef(ActiveSlot) <= 0 || Now < ServerNextShotAt - 0.05
		|| Hits.Num() > Def->Pellets || FVector::Dist(Muzzle, Shooter->GetActorLocation()) > 400.0)
	{
		return;
	}
	const double Gap = 60.0 / Def->RoundsPerMinute;
	ServerNextShotAt = FMath::Max(Now - Gap, ServerNextShotAt) + Gap;
	MagazineRef(ActiveSlot) -= 1;

	const FSFItemStack Stack = CurrentStack();
	const float Bonus = Shooter->DamageScale();
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Noise(Shooter->GetActorLocation(), SFRules::NoiseRadius(*Def, Stack));
	}

	TArray<FVector_NetQuantize> Ends;
	if (Def->ProjectileSpeed > 0.f)
	{
		ASFProjectile::Launch(GetWorld(), ESFPayload::Shell, Muzzle, Direction * Def->ProjectileSpeed, Shooter,
			SFRules::WeaponDamage(*Def, Stack, 0.f, false) * Bonus, Def->BlastRadius);
	}
	else
	{
		bool bAnyHit = false;
		bool bAnyCrit = false;
		bool bAnyKill = false;
		for (const FSFShotHit& Shot : Hits)
		{
			Ends.Add(Shot.End);
			ASFMachine* Machine = Cast<ASFMachine>(Shot.Target);
			if (!IsValid(Machine) || !Machine->Health->IsAlive())
			{
				continue;
			}
			// The shooter's word is good if the hit is near where the machine really is.
			const float Distance = FVector::Dist(Muzzle, Shot.End);
			const float Slack = Machine->GetSimpleCollisionRadius() + Machine->GetSimpleCollisionHalfHeight() + 300.f;
			if (Distance > Def->Range * 1.05f || FVector::Dist(Shot.End, Machine->GetActorLocation()) > Slack)
			{
				continue;
			}
			bAnyHit |= Machine->Health->Hurt(SFRules::WeaponDamage(*Def, Stack, Distance, Shot.bWeakPoint) * Bonus, Shooter, Muzzle) > 0.f;
			bAnyCrit |= Shot.bWeakPoint;
			bAnyKill |= !Machine->Health->IsAlive();
		}
		if (bAnyHit)
		{
			ClientHitMark(bAnyCrit, bAnyKill);
		}
	}
	MulticastShot(Def->Id, Muzzle, Ends);
}

void USFWeaponComponent::MulticastShot_Implementation(FName Weapon, FVector_NetQuantize Muzzle, const TArray<FVector_NetQuantize>& Ends)
{
	const FSFWeaponDef* Def = SFCatalog::FindWeapon(Weapon);
	if (Def && !Delver()->IsLocallyControlled())
	{
		ShowShot(*Def, Muzzle, Ends);
	}
}

void USFWeaponComponent::ShowShot(const FSFWeaponDef& Def, const FVector& Muzzle, const TArray<FVector_NetQuantize>& Ends) const
{
	const bool bCell = Def.Ammo == FName(TEXT("ammo_cell"));
	const FLinearColor Color = bCell ? FLinearColor(0.4f, 0.85f, 1.f) : FLinearColor(1.f, 0.8f, 0.4f);
	SFEffects::Burst(GetWorld(), Muzzle, 12.f, Color, 0.05f);
	if (Def.ProjectileSpeed <= 0.f)
	{
		for (const FVector_NetQuantize& End : Ends)
		{
			SFEffects::Beam(GetWorld(), Muzzle, End, bCell ? 4.f : 1.6f, Color, bCell ? 0.12f : 0.05f);
			SFEffects::Burst(GetWorld(), End, 9.f, Color, 0.1f);
		}
	}
	const bool bHeavy = Def.Damage > 60.f || Def.Pellets > 1;
	SFEffects::PlayAt(GetWorld(), bHeavy ? ESFSound::HeavyShot : ESFSound::Shot, Muzzle, 0.75f, (bCell ? 1.5f : 1.f) * FMath::FRandRange(0.95f, 1.05f));
}

void USFWeaponComponent::ClientHitMark_Implementation(bool bCrit, bool bKill)
{
	LastHitAt = GetWorld()->GetTimeSeconds();
	bLastHitCrit = bCrit;
	bLastHitKill = bKill;
	SFEffects::PlayFlat(GetWorld(), bCrit || bKill ? ESFSound::Crit : ESFSound::Hit, 0.45f, bKill ? 0.7f : 1.f);
}
