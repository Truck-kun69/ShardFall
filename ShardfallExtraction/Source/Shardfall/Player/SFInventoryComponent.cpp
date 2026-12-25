#include "Player/SFInventoryComponent.h"

#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Player/SFDelver.h"
#include "Player/SFWeaponComponent.h"
#include "Rules/SFRules.h"
#include "World/SFPickup.h"

USFInventoryComponent::USFInventoryComponent()
{
	SetIsReplicatedByDefault(true);
}

void USFInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Everyone sees what's in your hands. Only you see your pack.
	DOREPLIFETIME(USFInventoryComponent, Primary);
	DOREPLIFETIME(USFInventoryComponent, Secondary);
	DOREPLIFETIME_CONDITION(USFInventoryComponent, Pack, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(USFInventoryComponent, Safe, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(USFInventoryComponent, Slots, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(USFInventoryComponent, MaxWeight, COND_OwnerOnly);
}

void USFInventoryComponent::SetLoadout(const FSFLoadout& Loadout)
{
	Primary = Loadout.Primary;
	Secondary = Loadout.Secondary;
	Pack = Loadout.Pack;
	Safe = Loadout.Safe;
	Slots = SFRules::PackSlots(Loadout.Workshop);
	MaxWeight = SFRules::PackWeight(Loadout.Workshop);
}

int32 USFInventoryComponent::Take(const FSFItemStack& Item)
{
	if (SFCatalog::FindWeapon(Item.Id))
	{
		for (int32 Slot = 0; Slot < 2; ++Slot)
		{
			if (!HandRef(Slot).IsValid())
			{
				HandRef(Slot) = Item;
				OnHandChanged(Slot);
				return 0;
			}
		}
	}
	return SFRules::AddItem(Pack, Item, Slots, MaxWeight);
}

bool USFInventoryComponent::Spend(FName Id, int32 Amount)
{
	// Use the pack first and the safe pocket last.
	const int32 FromPack = FMath::Min(Amount, SFRules::CountItem(Pack, Id));
	if (FromPack + SFRules::CountItem(Safe, Id) < Amount)
	{
		return false;
	}
	SFRules::RemoveItem(Pack, Id, FromPack);
	SFRules::RemoveItem(Safe, Id, Amount - FromPack);
	return true;
}

int32 USFInventoryComponent::Count(FName Id) const
{
	return SFRules::CountItem(Pack, Id) + SFRules::CountItem(Safe, Id);
}

bool USFInventoryComponent::HasRoomFor(const FSFItemStack& Item) const
{
	if (SFCatalog::FindWeapon(Item.Id) && (!Primary.IsValid() || !Secondary.IsValid()))
	{
		return true;
	}
	TArray<FSFItemStack> Trial = Pack;
	return SFRules::AddItem(Trial, Item, Slots, MaxWeight) < Item.Count;
}

float USFInventoryComponent::Weight() const
{
	return SFRules::TotalWeight(Pack);
}

float USFInventoryComponent::Load() const
{
	return FMath::Clamp(Weight() / FMath::Max(1.f, MaxWeight), 0.f, 1.f);
}

TArray<FSFItemStack> USFInventoryComponent::Unprotected() const
{
	TArray<FSFItemStack> Result = Pack;
	if (Primary.IsValid()) { Result.Add(Primary); }
	if (Secondary.IsValid()) { Result.Add(Secondary); }
	return Result;
}

TArray<FSFItemStack> USFInventoryComponent::Everything() const
{
	TArray<FSFItemStack> Result = Unprotected();
	Result.Append(Safe);
	return Result;
}

void USFInventoryComponent::OnHandChanged(int32 Slot)
{
	if (const ASFDelver* Delver = Cast<ASFDelver>(GetOwner()))
	{
		Delver->Weapon->OnWeaponSwapped(Slot);
	}
}

void USFInventoryComponent::ServerDrop_Implementation(int32 PackIndex)
{
	if (Pack.IsValidIndex(PackIndex))
	{
		const FSFItemStack Item = Pack[PackIndex];
		Pack.RemoveAt(PackIndex);
		ASFPickup::Drop(GetWorld(), GetOwner()->GetActorLocation(), Item, 120.f);
	}
}

void USFInventoryComponent::ServerDropWeapon_Implementation(int32 Slot)
{
	if ((Slot == 0 || Slot == 1) && HandRef(Slot).IsValid())
	{
		ASFPickup::Drop(GetWorld(), GetOwner()->GetActorLocation(), HandRef(Slot), 120.f);
		HandRef(Slot) = FSFItemStack();
		OnHandChanged(Slot);
	}
}

void USFInventoryComponent::ServerWield_Implementation(int32 PackIndex, int32 Slot)
{
	if ((Slot == 0 || Slot == 1) && Pack.IsValidIndex(PackIndex) && SFCatalog::FindWeapon(Pack[PackIndex].Id))
	{
		const FSFItemStack Old = HandRef(Slot);
		HandRef(Slot) = Pack[PackIndex];
		Pack.RemoveAt(PackIndex);
		if (Old.IsValid() && SFRules::AddItem(Pack, Old, Slots, MaxWeight) > 0)
		{
			ASFPickup::Drop(GetWorld(), GetOwner()->GetActorLocation(), Old, 120.f);
		}
		OnHandChanged(Slot);
	}
}

void USFInventoryComponent::ServerProtect_Implementation(int32 PackIndex)
{
	if (!Pack.IsValidIndex(PackIndex))
	{
		return;
	}
	const FSFItemStack Item = Pack[PackIndex];
	const int32 Left = SFRules::AddItem(Safe, Item, SFRules::SafeSlots, 1.0e9f);
	if (Left <= 0)
	{
		Pack.RemoveAt(PackIndex);
	}
	else
	{
		Pack[PackIndex].Count = Left;
	}
}

void USFInventoryComponent::ServerUnprotect_Implementation(int32 SafeIndex)
{
	if (Safe.IsValidIndex(SafeIndex))
	{
		const int32 Left = SFRules::AddItem(Pack, Safe[SafeIndex], Slots, MaxWeight);
		if (Left <= 0)
		{
			Safe.RemoveAt(SafeIndex);
		}
		else
		{
			Safe[SafeIndex].Count = Left;
		}
	}
}
