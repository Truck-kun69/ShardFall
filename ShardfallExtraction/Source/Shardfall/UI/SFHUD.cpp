#include "UI/SFHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Machines/SFMachine.h"
#include "Player/SFDelver.h"
#include "Player/SFHealthComponent.h"
#include "Player/SFInventoryComponent.h"
#include "Player/SFPlayerController.h"
#include "Player/SFWeaponComponent.h"
#include "Rules/SFCatalog.h"
#include "World/SFGameState.h"
#include "World/SFGate.h"
#include "World/SFRegistry.h"
#include "World/SFValleyActor.h"

namespace
{
	const FLinearColor Ink(0.02f, 0.025f, 0.035f, 0.62f);
	const FLinearColor Bone(0.93f, 0.89f, 0.80f);
	const FLinearColor Dim(0.62f, 0.60f, 0.56f);
	const FLinearColor Blood(0.85f, 0.16f, 0.13f);
	const FLinearColor Frost(0.35f, 0.75f, 1.f);
	const FLinearColor Gold(1.f, 0.76f, 0.3f);
	constexpr float ScreenHeight = 1080.f;
}

void ASFHUD::Box(float X, float Y, float W, float H, const FLinearColor& Color)
{
	DrawRect(Color, X * Scale, Y * Scale, W * Scale, H * Scale);
}

void ASFHUD::Bar(float X, float Y, float W, float H, float Alpha, const FLinearColor& Color)
{
	Box(X, Y, W, H, Ink);
	Box(X, Y, W * FMath::Clamp(Alpha, 0.f, 1.f), H, Color);
}

void ASFHUD::Text(const FString& Words, float X, float Y, float Size, const FLinearColor& Color, float Align)
{
	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	if (!Font || Words.IsEmpty())
	{
		return;
	}
	float TextWidth = 0.f;
	float TextHeight = 0.f;
	GetTextSize(Words, TextWidth, TextHeight, Font, 1.f);
	const float TextScale = Size * Scale / FMath::Max(1.f, TextHeight);
	const float Left = X * Scale - TextWidth * TextScale * Align;
	const FLinearColor Shadow(0.f, 0.f, 0.f, 0.75f * Color.A);
	DrawText(Words, Shadow, Left + 1.5f * Scale, Y * Scale + 1.5f * Scale, Font, TextScale);
	DrawText(Words, Color, Left, Y * Scale, Font, TextScale);
}

void ASFHUD::DrawHUD()
{
	Super::DrawHUD();
	const ASFPlayerController* Player = Cast<ASFPlayerController>(GetOwningPlayerController());
	const ASFDelver* Delver = Player ? Player->GetDelver() : nullptr;
	const ASFGameState* State = ASFGameState::Get(this);
	if (!Canvas || !Delver || !State)
	{
		return;
	}
	Scale = Canvas->ClipY / ScreenHeight;
	Width = Canvas->ClipX / FMath::Max(0.01f, Scale);

	DrawHurt(*Delver);
	DrawThreats(*Delver);
	DrawFriends(*Delver);
	DrawCompass(*Delver, *State);
	DrawVitals(*Delver);
	DrawWeapon(*Delver);
	DrawMessages(*State);
	if (Player->CurrentMenu() == ESFMenu::None)
	{
		DrawPrompt(*Delver);
		DrawCrosshair(*Delver);
	}
}

void ASFHUD::DrawCrosshair(const ASFDelver& Delver)
{
	const float X = Width * 0.5f;
	const float Y = ScreenHeight * 0.5f;
	if (Delver.bDowned)
	{
		Text(TEXT("YOU'RE DOWN"), X, Y - 60.f, 46.f, Blood, 0.5f);
		Text(TEXT("Hold on. A friend can revive you."), X, Y, 24.f, Bone, 0.5f);
		return;
	}

	const USFWeaponComponent* Weapon = Delver.Weapon;
	// The gap is the real cone, so what you see is where bullets can go.
	const float FOV = Delver.bAiming && Weapon->Current() ? Weapon->Current()->AimFOV : 90.f;
	const float HalfWidth = Width * 0.5f;
	const float Gap = FMath::Max(3.f, HalfWidth * FMath::Sin(FMath::DegreesToRadians(Weapon->Spread())) / FMath::Max(0.1f, FMath::Sin(FMath::DegreesToRadians(FOV * 0.5f))));
	const FLinearColor Color = Bone.CopyWithNewOpacity(Delver.bSprinting ? 0.3f : 0.9f);
	Box(X - Gap - 10.f, Y - 1.f, 10.f, 2.f, Color);
	Box(X + Gap, Y - 1.f, 10.f, 2.f, Color);
	Box(X - 1.f, Y - Gap - 10.f, 2.f, 10.f, Color);
	Box(X - 1.f, Y + Gap, 2.f, 10.f, Color);
	Box(X - 1.f, Y - 1.f, 2.f, 2.f, Color);

	const float SinceHit = static_cast<float>(GetWorld()->GetTimeSeconds() - Weapon->LastHitAt);
	if (SinceHit < 0.25f)
	{
		const FLinearColor Hit = (Weapon->bLastHitKill ? Blood : Weapon->bLastHitCrit ? Gold : Bone).CopyWithNewOpacity(1.f - SinceHit * 4.f);
		const float Inner = 9.f + SinceHit * 30.f;
		const float Outer = Inner + (Weapon->bLastHitKill ? 16.f : 10.f);
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			const float SX = Corner % 2 == 0 ? 1.f : -1.f;
			const float SY = Corner < 2 ? 1.f : -1.f;
			DrawLine((X + SX * Inner) * Scale, (Y + SY * Inner) * Scale, (X + SX * Outer) * Scale, (Y + SY * Outer) * Scale, Hit, 2.5f * Scale);
		}
	}

	if (Weapon->IsReloading())
	{
		Bar(X - 60.f, Y + 60.f, 120.f, 5.f, Weapon->ReloadAlpha(), Bone);
	}
	if (Delver.UseAlpha() > 0.f)
	{
		Bar(X - 90.f, Y + 78.f, 180.f, 7.f, Delver.UseAlpha(), FLinearColor(0.4f, 0.9f, 0.5f));
	}
}

void ASFHUD::DrawVitals(const ASFDelver& Delver)
{
	const FSFOperativeDef& Who = SFCatalog::Operative(Delver.Operative);
	constexpr float X = 48.f;
	constexpr float Y = ScreenHeight - 132.f;
	const USFHealthComponent* Health = Delver.Health;

	Text(Who.Name, X, Y - 34.f, 24.f, Who.Color);
	Bar(X, Y, 340.f, 12.f, Health->Shield / FMath::Max(1.f, Health->MaxShield), Frost);
	Bar(X, Y + 16.f, 340.f, 22.f, Health->Health / FMath::Max(1.f, Health->MaxHealth), Health->Health < 35.f ? Blood : Bone);
	Text(FString::Printf(TEXT("%d"), FMath::CeilToInt(Health->Health)), X + 350.f, Y + 12.f, 26.f, Bone);
	Bar(X, Y + 42.f, 340.f, 5.f, Delver.Stamina / FMath::Max(1.f, Delver.MaxStamina), Gold);

	const float Load = Delver.Inventory->Load();
	Text(FString::Printf(TEXT("Pack %.0f / %.0f kg"), Delver.Inventory->Weight(), Delver.Inventory->MaxWeight), X, Y + 54.f, 20.f, Load > 0.85f ? Blood : Dim);

	const float Cooldown = Delver.AbilityCooldownAlpha();
	Box(X + 400.f, Y, 64.f, 48.f, Ink);
	Box(X + 400.f, Y + 48.f * Cooldown, 64.f, 48.f * (1.f - Cooldown), (Cooldown > 0.f ? Dim : Who.Color).CopyWithNewOpacity(0.55f));
	Text(TEXT("Q"), X + 432.f, Y + 10.f, 28.f, Bone, 0.5f);
	Text(Who.Ability, X + 400.f, Y + 54.f, 18.f, Cooldown > 0.f ? Dim : Bone);
}

void ASFHUD::DrawWeapon(const ASFDelver& Delver)
{
	const float X = Width - 48.f;
	constexpr float Y = ScreenHeight - 132.f;
	const USFWeaponComponent* Weapon = Delver.Weapon;
	if (Weapon->Current())
	{
		Text(SFCatalog::DisplayName(Weapon->CurrentStack()), X, Y - 34.f, 24.f, SFCatalog::RarityColor(Weapon->CurrentStack().Rarity), 1.f);
		Text(FString::Printf(TEXT("%d"), Weapon->Magazine()), X - 84.f, Y - 6.f, 58.f, Weapon->Magazine() * 4 <= Weapon->MagazineCapacity() ? Blood : Bone, 1.f);
		Text(FString::Printf(TEXT("/ %d"), Weapon->Reserve()), X, Y + 18.f, 28.f, Dim, 1.f);
	}
	else
	{
		Text(TEXT("Unarmed"), X, Y - 6.f, 34.f, Dim, 1.f);
	}

	if (const FSFItemDef* Gadget = SFCatalog::FindItem(Delver.GetGadget()))
	{
		Text(FString::Printf(TEXT("G  %s x%d"), *Gadget->Name, Delver.Inventory->Count(Gadget->Id)), X, Y + 58.f, 20.f, Bone, 1.f);
	}
	const int32 Heals = Delver.Inventory->Count(TEXT("heal_bandage")) + Delver.Inventory->Count(TEXT("heal_medkit"));
	Text(FString::Printf(TEXT("H  %d heals, %d shield cells"), Heals, Delver.Inventory->Count(TEXT("heal_shield"))), X, Y + 82.f, 20.f, Dim, 1.f);
}

void ASFHUD::DrawCompass(const ASFDelver& Delver, const ASFGameState& State)
{
	const float X = Width * 0.5f;
	constexpr float Span = 720.f;
	Box(X - Span * 0.5f, 26.f, Span, 34.f, Ink);
	const double Facing = GetOwningPlayerController()->GetControlRotation().Yaw;
	const auto Place = [&](double Yaw, float& OutX)
	{
		const double Turn = FMath::UnwindDegrees(Yaw - Facing);
		OutX = X + static_cast<float>(Turn / 90.0) * Span * 0.5f;
		return FMath::Abs(Turn) < 88.0;
	};

	static const TCHAR* Points[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW") };
	float At = 0.f;
	for (int32 Index = 0; Index < 8; ++Index)
	{
		if (Place(Index * 45.0, At))
		{
			Text(Points[Index], At, 32.f, Index % 2 == 0 ? 22.f : 16.f, Index % 2 == 0 ? Bone : Dim, 0.5f);
		}
	}

	const USFRegistry* Registry = USFRegistry::Get(this);
	for (const TWeakObjectPtr<AActor>& Weak : Registry->Interactables)
	{
		const ASFGate* Gate = Cast<ASFGate>(Weak.Get());
		if (!Gate)
		{
			continue;
		}
		const FVector Offset = Gate->GetActorLocation() - Delver.GetActorLocation();
		if (Place(Offset.Rotation().Yaw, At))
		{
			Box(At - 4.f, 60.f, 8.f, 12.f, Gate->GateColor());
			Text(FString::Printf(TEXT("%s %dm"), *Gate->GateName(), FMath::RoundToInt(static_cast<float>(Offset.Size2D()) / 100.f)), At, 74.f, 16.f, Gate->GateColor(), 0.5f);
			Text(Gate->StatusText(), At, 91.f, 18.f, Bone, 0.5f);
		}
	}

	if (State.Valley)
	{
		for (const FSFSite& Site : State.Valley->GetPlan().Sites)
		{
			const FVector Offset = Site.Location - Delver.GetActorLocation();
			if (Offset.Size2D() < Site.Radius)
			{
				Text(Site.Name, 48.f, 72.f, 22.f, Dim);
			}
			else if (Place(Offset.Rotation().Yaw, At))
			{
				Box(At - 1.f, 54.f, 2.f, 6.f, Bone);
			}
		}
	}

	const int32 Seconds = FMath::CeilToInt(State.SecondsLeft());
	Text(FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60), 48.f, 26.f, 40.f, Seconds < 120 ? Blood : Bone);
	Text(SFCatalog::ConditionName(State.Condition) + TEXT("  /  ") + SFCatalog::ThreatName(State.Threat), 160.f, 38.f, 20.f, Dim);
}

void ASFHUD::DrawPrompt(const ASFDelver& Delver)
{
	const ISFInteractable* Item = Cast<ISFInteractable>(Delver.GetFocus());
	const float X = Width * 0.5f;
	constexpr float Y = ScreenHeight * 0.66f;
	if (Item)
	{
		Text(TEXT("[E]  ") + Item->Prompt(Delver), X, Y, 26.f, Bone, 0.5f);
		if (Delver.InteractAlpha() > 0.f)
		{
			Bar(X - 110.f, Y + 36.f, 220.f, 7.f, Delver.InteractAlpha(), Gold);
		}
	}
	if (const USFRegistry* Registry = USFRegistry::Get(this))
	{
		for (const TWeakObjectPtr<AActor>& Weak : Registry->Interactables)
		{
			const ASFGate* Gate = Cast<ASFGate>(Weak.Get());
			if (Gate && FVector::Dist2D(Gate->GetActorLocation(), Delver.GetActorLocation()) < ASFGate::EscapeRadius)
			{
				if (Gate->GateState == ESFGateState::Open)
				{
					Text(TEXT("STAY IN THE LIGHT"), X, 190.f, 40.f, Gold, 0.5f);
				}
				else if (Gate->GateState == ESFGateState::Charging)
				{
					Text(TEXT("Hold out: ") + Gate->StatusText(), X, 190.f, 30.f, Bone, 0.5f);
				}
			}
		}
	}
}

void ASFHUD::Marker(const FVector& Where, const FString& Words, const FLinearColor& Color, const ASFDelver& Delver)
{
	const FVector Screen = Project(Where);
	if (Screen.Z > 0.0)
	{
		const float X = static_cast<float>(Screen.X) / Scale;
		const float Y = static_cast<float>(Screen.Y) / Scale;
		const int32 Metres = FMath::RoundToInt(static_cast<float>(FVector::Dist(Where, Delver.GetActorLocation())) / 100.f);
		Box(X - 4.f, Y - 4.f, 8.f, 8.f, Color);
		Text(FString::Printf(TEXT("%s  %dm"), *Words, Metres), X, Y - 28.f, 18.f, Color, 0.5f);
	}
}

void ASFHUD::DrawFriends(const ASFDelver& Delver)
{
	const USFRegistry* Registry = USFRegistry::Get(this);
	float Row = 150.f;
	for (const TWeakObjectPtr<ASFDelver>& Weak : Registry->Delvers)
	{
		const ASFDelver* Friend = Weak.Get();
		if (!Friend || Friend == &Delver)
		{
			continue;
		}
		const FLinearColor Color = Friend->bDowned ? Blood : SFCatalog::Operative(Friend->Operative).Color;
		Marker(Friend->GetActorLocation() + FVector(0.0, 0.0, 130.0), Friend->bDowned ? Friend->DelverName() + TEXT(" is down") : Friend->DelverName(), Color, Delver);
		Text(Friend->DelverName(), 48.f, Row, 20.f, Color);
		Bar(48.f, Row + 24.f, 180.f, 6.f, Friend->Health->Health / FMath::Max(1.f, Friend->Health->MaxHealth), Color);
		Row += 44.f;
	}
	if (const ASFGameState* State = ASFGameState::Get(this))
	{
		for (const FSFPing& Ping : State->Pings)
		{
			if (GetWorld()->GetTimeSeconds() - Ping.At < 8.0)
			{
				Marker(Ping.Location, Ping.Who, Gold, Delver);
			}
		}
	}
}

void ASFHUD::DrawThreats(const ASFDelver& Delver)
{
	const USFRegistry* Registry = USFRegistry::Get(this);
	for (const TWeakObjectPtr<ASFMachine>& Weak : Registry->Machines)
	{
		const ASFMachine* Machine = Weak.Get();
		if (!Machine)
		{
			continue;
		}
		const FSFMachineDef& Def = Machine->Def();
		const double Distance = FVector::Dist(Machine->GetActorLocation(), Delver.GetActorLocation());
		const bool bBoss = Machine->Kind == ESFMachineKind::Colossus || Machine->Kind == ESFMachineKind::Malakor;
		if (bBoss && Machine->Mood == ESFMood::Fight && Distance < 6000.0)
		{
			Text(Def.Name, Width * 0.5f, 122.f, 26.f, Blood, 0.5f);
			Bar(Width * 0.5f - 280.f, 154.f, 560.f, 10.f, Machine->Health->Health / FMath::Max(1.f, Machine->Health->MaxHealth), Blood);
		}
		if (Distance > 6500.0 || Machine->Mood == ESFMood::Patrol)
		{
			continue;
		}
		const FVector Screen = Project(Machine->GetActorLocation() + FVector(0.0, 0.0, Def.HalfHeight + 45.f));
		if (Screen.Z <= 0.0)
		{
			continue;
		}
		const float X = static_cast<float>(Screen.X) / Scale;
		const float Y = static_cast<float>(Screen.Y) / Scale;
		// "?" means it's looking for you, "!" means it has found you.
		const TCHAR* Sign = Machine->Mood == ESFMood::Fight ? TEXT("!") : Machine->Mood == ESFMood::Search ? TEXT("?") : TEXT("*");
		Text(Sign, X, Y - 26.f, 30.f, Machine->Mood == ESFMood::Fight ? Blood : Machine->Mood == ESFMood::Search ? Gold : Frost, 0.5f);
		if (!bBoss && Machine->Health->Health < Machine->Health->MaxHealth)
		{
			Bar(X - 30.f, Y + 6.f, 60.f, 4.f, Machine->Health->Health / FMath::Max(1.f, Machine->Health->MaxHealth), Bone);
		}
	}
}

void ASFHUD::DrawMessages(const ASFGameState& State)
{
	float Y = 232.f;
	for (const FSFMessage& Message : State.Messages)
	{
		const float Age = static_cast<float>(GetWorld()->GetTimeSeconds() - Message.At);
		if (Age < 8.f)
		{
			Text(Message.Text, Width * 0.5f, Y, 24.f, Bone.CopyWithNewOpacity(FMath::Clamp(8.f - Age, 0.f, 1.f)), 0.5f);
			Y += 30.f;
		}
	}
}

void ASFHUD::DrawHurt(const ASFDelver& Delver)
{
	const float Since = static_cast<float>(GetWorld()->GetTimeSeconds() - Delver.LastHurtAt);
	const float Low = Delver.Health->Health < 35.f ? 0.25f : 0.f;
	const float Edge = FMath::Max(Low, 0.45f * FMath::Clamp(1.f - Since * 2.f, 0.f, 1.f));
	if (Edge > 0.f)
	{
		const FLinearColor Red = Blood.CopyWithNewOpacity(Edge);
		Box(0.f, 0.f, Width, 14.f, Red);
		Box(0.f, ScreenHeight - 14.f, Width, 14.f, Red);
		Box(0.f, 0.f, 14.f, ScreenHeight, Red);
		Box(Width - 14.f, 0.f, 14.f, ScreenHeight, Red);
	}
	if (Since < 1.2f)
	{
		// A mark on a ring around the crosshair, pointing at whatever hit you.
		const double Yaw = (Delver.LastHurtFrom - Delver.GetActorLocation()).Rotation().Yaw - GetOwningPlayerController()->GetControlRotation().Yaw;
		const float Angle = static_cast<float>(FMath::DegreesToRadians(Yaw));
		const float DX = FMath::Sin(Angle);
		const float DY = -FMath::Cos(Angle);
		const float CX = Width * 0.5f;
		const float CY = ScreenHeight * 0.5f;
		DrawLine((CX + DX * 150.f) * Scale, (CY + DY * 150.f) * Scale, (CX + DX * 195.f) * Scale, (CY + DY * 195.f) * Scale, Blood.CopyWithNewOpacity(1.2f - Since), 9.f * Scale);
	}
}
