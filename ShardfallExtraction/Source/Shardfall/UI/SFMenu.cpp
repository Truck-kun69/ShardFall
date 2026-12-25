#include "UI/SFMenu.h"

#include "Brushes/SlateColorBrush.h"
#include "Player/SFDelver.h"
#include "Player/SFInventoryComponent.h"
#include "Rules/SFRules.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "World/SFEffects.h"
#include "World/SFGameState.h"

namespace
{
	const FLinearColor Night(0.012f, 0.016f, 0.024f, 0.985f);
	const FLinearColor Board(0.030f, 0.038f, 0.052f, 1.f);
	const FLinearColor Parchment(0.90f, 0.85f, 0.74f);
	const FLinearColor Ash(0.48f, 0.47f, 0.45f);
	const FLinearColor Amber(1.f, 0.62f, 0.18f);
	const FLinearColor Leaf(0.42f, 0.85f, 0.46f);
	const FLinearColor Ember(0.92f, 0.28f, 0.20f);

	const FSlateBrush* White()
	{
		return FCoreStyle::Get().GetBrush("GenericWhiteBox");
	}
}

void SSFMenu::Construct(const FArguments& InArgs)
{
	Controller = InArgs._Owner;
	Kind = InArgs._Menu;

	const auto MakeStyle = [](const FLinearColor& Normal, const FLinearColor& Hover)
	{
		FButtonStyle Style;
		Style.SetNormal(FSlateColorBrush(Normal));
		Style.SetHovered(FSlateColorBrush(Hover));
		Style.SetPressed(FSlateColorBrush(Hover * 0.7f));
		Style.SetDisabled(FSlateColorBrush(FLinearColor(0.03f, 0.03f, 0.035f)));
		Style.SetNormalPadding(FMargin(12.f, 6.f));
		Style.SetPressedPadding(FMargin(12.f, 7.f, 12.f, 5.f));
		return Style;
	};
	PlainStyle = MakeStyle(FLinearColor(0.07f, 0.085f, 0.11f), FLinearColor(0.16f, 0.19f, 0.24f));
	StrongStyle = MakeStyle(FLinearColor(0.75f, 0.34f, 0.05f), FLinearColor(1.f, 0.5f, 0.1f));
	Rebuild();
}

FReply SSFMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const bool bClose = Key == EKeys::Escape || Key == EKeys::Tab || Key == EKeys::P;
	if (bClose && Kind != ESFMenu::Hideout && Player())
	{
		Player()->CloseMenu();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

void SSFMenu::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	// The pack can change while it's open, once the server answers.
	const ASFDelver* Delver = Player() ? Player()->GetDelver() : nullptr;
	if (Kind == ESFMenu::Backpack && Delver)
	{
		int32 Seen = Delver->Inventory->Pack.Num() * 131 + Delver->Inventory->Safe.Num() * 17;
		for (const FSFItemStack& Stack : Delver->Inventory->Everything())
		{
			Seen = Seen * 31 + Stack.Count;
		}
		if (Seen != LastPackSeen)
		{
			LastPackSeen = Seen;
			Rebuild();
		}
	}
	RefreshIn -= InDeltaTime;
	if (Kind == ESFMenu::Hideout && Page == EPage::Delve && RefreshIn <= 0.f)
	{
		// Friends may be out there: keep the time left on the button up to date.
		RefreshIn = 1.f;
		const ASFGameState* State = ASFGameState::Get(Player());
		const bool bRunning = State && State->Phase == ESFRaidPhase::Raid;
		if (bRunning || bWasRunning)
		{
			bWasRunning = bRunning;
			Rebuild();
		}
	}
}

void SSFMenu::AfterChange()
{
	if (Player())
	{
		Player()->SaveProfile();
	}
	Rebuild();
}

void SSFMenu::Rebuild()
{
	if (!Player())
	{
		return;
	}
	ChildSlot
	[
		Kind == ESFMenu::Hideout ? HideoutScreen() : Kind == ESFMenu::Backpack ? BackpackScreen() : PauseScreen()
	];
}

// --- Building blocks ---

TSharedRef<SWidget> SSFMenu::Label(const FString& Words, int32 Size, const FLinearColor& Color, bool bWrap) const
{
	return SNew(STextBlock)
		.Text(FText::FromString(Words))
		.Font(FCoreStyle::GetDefaultFontStyle(Size >= 18 ? "Bold" : "Regular", Size))
		.ColorAndOpacity(FSlateColor(Color))
		.AutoWrapText(bWrap);
}

TSharedRef<SWidget> SSFMenu::Button(const FString& Words, TFunction<void()> Action, bool bEnabled, bool bStrong, int32 Size)
{
	return SNew(SButton)
		.ButtonStyle(bStrong ? &StrongStyle : &PlainStyle)
		.IsFocusable(false)
		.IsEnabled(bEnabled)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.OnClicked_Lambda([this, Action]()
		{
			// The action may rebuild the menu, and this button with it, so keep a copy.
			const TFunction<void()> Run = Action;
			if (Player())
			{
				SFEffects::PlayFlat(Player()->GetWorld(), ESFSound::Dry, 0.4f, 1.4f);
			}
			Run();
			return FReply::Handled();
		})
		[
			Label(Words, Size, bEnabled ? Parchment : Ash)
		];
}

TSharedRef<SWidget> SSFMenu::Panel(const FString& Title, TSharedRef<SWidget> Content) const
{
	return SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor(FSlateColor(Board))
		.Padding(FMargin(18.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))
			[
				Label(Title, 18, Amber)
			]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					Content
				]
			]
		];
}

TSharedRef<SWidget> SSFMenu::Row(const FString& Name, const FLinearColor& Color, const FString& Note, const TArray<TSharedRef<SWidget>>& Buttons) const
{
	TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Label(Name, 14, Color)]
			+ SVerticalBox::Slot().AutoHeight()[Label(Note, 10, Ash, true)]
		];
	for (const TSharedRef<SWidget>& Widget : Buttons)
	{
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(6.f, 0.f, 0.f, 0.f))
		[
			Widget
		];
	}
	return SNew(SBox).Padding(FMargin(0.f, 5.f))[Line];
}

TSharedRef<SWidget> SSFMenu::ItemRow(const FSFItemStack& Stack, const TArray<TSharedRef<SWidget>>& Buttons, const FString& Extra) const
{
	const FSFItemDef* Def = SFCatalog::FindItem(Stack.Id);
	const ESFRarity Rarity = Def && Def->Kind != ESFItemKind::Weapon ? Def->Rarity : Stack.Rarity;
	const FString Blurb = Def ? Def->Blurb : FString();
	const FString Note = FString::Printf(TEXT("%s  %.1f kg%s"), *Blurb, Def ? Def->Weight * Stack.Count : 0.f, *Extra);
	return Row(SFCatalog::DisplayName(Stack), SFCatalog::RarityColor(Rarity), Note, Buttons);
}

FString SSFMenu::ListItems(const TArray<FSFItemStack>& Stacks, const TArray<FSFItemStack>* Have)
{
	FString Words;
	for (const FSFItemStack& Stack : Stacks)
	{
		const FSFItemDef* Def = SFCatalog::FindItem(Stack.Id);
		Words += Words.IsEmpty() ? TEXT("") : TEXT(", ");
		if (Have)
		{
			Words += FString::Printf(TEXT("%s %d/%d"), Def ? *Def->Name : TEXT("?"), SFRules::CountItem(*Have, Stack.Id), Stack.Count);
		}
		else
		{
			Words += SFCatalog::DisplayName(Stack);
		}
	}
	return Words;
}

// --- Hideout ---

TSharedRef<SWidget> SSFMenu::HideoutScreen()
{
	const FSFProfile& Profile = Player()->Profile();
	const int32 Level = SFRules::LevelForXP(Profile.XP);

	TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
	const auto AddTab = [&](const TCHAR* Name, EPage Target)
	{
		Tabs->AddSlot().AutoWidth().Padding(FMargin(0.f, 0.f, 6.f, 0.f))
		[
			Button(Name, [this, Target]() { Page = Target; bConfirmReset = false; Rebuild(); }, true, Page == Target, 15)
		];
	};
	AddTab(TEXT("DELVE"), EPage::Delve);
	AddTab(TEXT("STASH"), EPage::Pack);
	AddTab(TEXT("WORKSHOP"), EPage::Workshop);
	AddTab(TEXT("TRADER"), EPage::Trader);
	AddTab(TEXT("CONTRACTS"), EPage::Contracts);
	AddTab(TEXT("FRIENDS"), EPage::Friends);
	AddTab(TEXT("SETTINGS"), EPage::Settings);

	TSharedRef<SWidget> Content = Page == EPage::Pack ? PackPage() : Page == EPage::Workshop ? WorkshopPage() : Page == EPage::Trader ? TraderPage()
		: Page == EPage::Contracts ? ContractsPage() : Page == EPage::Friends ? FriendsPage() : Page == EPage::Settings ? SettingsPage() : DelvePage();

	const FString Status = FString::Printf(TEXT("Level %d   %d / %d XP   %d credits   %d of %d delves escaped"),
		Level, Profile.XP, SFRules::XPForLevel(Level + 1), Profile.Credits, Profile.Escapes, Profile.Delves);

	return SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor(FSlateColor(Night))
		.Padding(FMargin(48.f, 32.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)[Label(TEXT("SHARDFALL: EXTRACTION"), 30, Parchment)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(Status, 13, Ash)]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 14.f))[Tabs]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 10.f))[Label(Player()->Notice, 14, Amber, true)]
			+ SVerticalBox::Slot().FillHeight(1.f)[Content]
		];
}

TSharedRef<SWidget> SSFMenu::DelvePage()
{
	FSFProfile& Profile = Player()->Profile();
	const ASFGameState* State = ASFGameState::Get(Player());
	const bool bRunning = State && State->Phase == ESFRaidPhase::Raid;

	TSharedRef<SVerticalBox> People = SNew(SVerticalBox);
	for (const FSFOperativeDef& Def : SFCatalog::Operatives())
	{
		const bool bPicked = Profile.Loadout.Operative == Def.Operative;
		const ESFOperative Who = Def.Operative;
		People->AddSlot().AutoHeight()
		[
			Row(Def.Name, Def.Color, FString::Printf(TEXT("%s: %s (%.0f s)  %s"), *Def.Ability, *Def.Blurb, Def.AbilityCooldown, *Def.Passive),
				{ Button(bPicked ? TEXT("CHOSEN") : TEXT("Choose"), [this, Who]() { Player()->Profile().Loadout.Operative = Who; AfterChange(); }, true, bPicked) })
		];
	}

	TSharedRef<SVerticalBox> Danger = SNew(SVerticalBox);
	const TCHAR* Notes[] = { TEXT("Fewer, weaker machines. Plain loot."), TEXT("How it's meant to be played."), TEXT("More and meaner machines, two Colossi, far better loot.") };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const ESFThreat Threat = static_cast<ESFThreat>(Index);
		const bool bPicked = Profile.Loadout.Threat == Threat;
		Danger->AddSlot().AutoHeight()
		[
			Row(SFCatalog::ThreatName(Threat), Parchment, Notes[Index],
				{ Button(bPicked ? TEXT("CHOSEN") : TEXT("Choose"), [this, Threat]() { Player()->Profile().Loadout.Threat = Threat; AfterChange(); }, !bRunning, bPicked) })
		];
	}

	TSharedRef<SVerticalBox> Kit = SNew(SVerticalBox);
	const auto AddLine = [&](const FString& Words, const FLinearColor& Color) { Kit->AddSlot().AutoHeight().Padding(FMargin(0.f, 3.f))[Label(Words, 13, Color, true)]; };
	const FSFLoadout& Out = Profile.Loadout;
	if (Out.Primary.IsValid()) { AddLine(SFCatalog::DisplayName(Out.Primary), SFCatalog::RarityColor(Out.Primary.Rarity)); }
	if (Out.Secondary.IsValid()) { AddLine(SFCatalog::DisplayName(Out.Secondary), SFCatalog::RarityColor(Out.Secondary.Rarity)); }
	if (!Out.Primary.IsValid() && !Out.Secondary.IsValid()) { AddLine(TEXT("No weapon packed. You'll be lent a Magpie and some rounds."), Ember); }
	AddLine(Out.Pack.Num() > 0 ? ListItems(Out.Pack) : FString(TEXT("Empty pack")), Ash);
	AddLine(FString::Printf(TEXT("%.1f / %.0f kg"), SFRules::TotalWeight(Out.Pack), SFRules::PackWeight(Profile.Workshop)), Ash);

	if (Player()->bHasLastResult)
	{
		const FSFRaidResult& Last = Player()->LastResult;
		int32 Value = 0;
		for (const FSFItemStack& Stack : Last.Items) { Value += SFRules::SellValue(Stack); }
		int32 Downed = 0;
		for (const int32 Kills : Last.Kills) { Downed += Kills; }
		AddLine(TEXT(""), Ash);
		AddLine(Last.bEscaped ? TEXT("LAST DELVE: ESCAPED") : TEXT("LAST DELVE: LOST"), Last.bEscaped ? Leaf : Ember);
		AddLine(FString::Printf(TEXT("%d:%02d in the valley, %d machines, %d searched, +%d XP"), FMath::FloorToInt(Last.SecondsSurvived / 60.f),
			FMath::FloorToInt(Last.SecondsSurvived) % 60, Downed, Last.Searched, Last.XP), Parchment);
		AddLine(FString::Printf(TEXT("Brought home %d credits' worth: "), Value) + (Last.Items.Num() > 0 ? ListItems(Last.Items) : FString(TEXT("nothing"))), Parchment);
	}

	const FString Go = bRunning ? FString::Printf(TEXT("JOIN DELVE  %d:%02d LEFT"), FMath::FloorToInt(State->SecondsLeft() / 60.f), FMath::FloorToInt(State->SecondsLeft()) % 60) : FString(TEXT("DELVE"));

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.2f).Padding(FMargin(0.f, 0.f, 14.f, 0.f))[Panel(TEXT("WHO'S GOING"), People)]
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FMargin(0.f, 0.f, 14.f, 0.f))[Panel(TEXT("HOW DANGEROUS"), Danger)]
		+ SHorizontalBox::Slot().FillWidth(1.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().FillHeight(1.f)[Panel(TEXT("WHAT YOU'RE TAKING"), Kit)]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 14.f, 0.f, 0.f))
			[
				SNew(SBox).HeightOverride(74.f)[Button(Go, [this]() { Player()->Deploy(); }, true, true, 24)]
			]
		];
}

TSharedRef<SWidget> SSFMenu::PackPage()
{
	FSFProfile& Profile = Player()->Profile();

	TSharedRef<SVerticalBox> Stash = SNew(SVerticalBox);
	for (int32 Index = 0; Index < Profile.Stash.Num(); ++Index)
	{
		const FSFItemStack Stack = Profile.Stash[Index];
		const FSFItemDef* Def = SFCatalog::FindItem(Stack.Id);
		TArray<TSharedRef<SWidget>> Buttons;
		if (Def && Def->Kind == ESFItemKind::Mod)
		{
			Buttons.Add(Button(TEXT("Fit to 1"), [this, Stack]() { SFRules::FitMod(Player()->Profile(), Stack.Id, true); AfterChange(); }, Profile.Loadout.Primary.IsValid()));
			Buttons.Add(Button(TEXT("Fit to 2"), [this, Stack]() { SFRules::FitMod(Player()->Profile(), Stack.Id, false); AfterChange(); }, Profile.Loadout.Secondary.IsValid()));
		}
		Buttons.Add(Button(TEXT("Pack"), [this, Index]() { SFRules::Pack(Player()->Profile(), Index); AfterChange(); }));
		Stash->AddSlot().AutoHeight()[ItemRow(Stack, Buttons)];
	}
	if (Profile.Stash.Num() == 0)
	{
		Stash->AddSlot().AutoHeight()[Label(TEXT("Nothing here yet. Go and find something."), 14, Ash)];
	}

	TSharedRef<SVerticalBox> Kit = SNew(SVerticalBox);
	for (const bool bPrimary : { true, false })
	{
		const FSFItemStack& Hand = bPrimary ? Profile.Loadout.Primary : Profile.Loadout.Secondary;
		const FString Slot = bPrimary ? TEXT("  Weapon 1") : TEXT("  Weapon 2");
		if (Hand.IsValid())
		{
			Kit->AddSlot().AutoHeight()[ItemRow(Hand, { Button(TEXT("Unpack"), [this, bPrimary]() { SFRules::UnpackWeapon(Player()->Profile(), bPrimary); AfterChange(); }) }, Slot)];
		}
		else
		{
			Kit->AddSlot().AutoHeight()[Row(TEXT("Empty hand"), Ash, Slot, {})];
		}
	}
	for (int32 Index = 0; Index < Profile.Loadout.Pack.Num(); ++Index)
	{
		Kit->AddSlot().AutoHeight()[ItemRow(Profile.Loadout.Pack[Index], { Button(TEXT("Unpack"), [this, Index]() { SFRules::Unpack(Player()->Profile(), Index); AfterChange(); }) })];
	}

	const FString Title = FString::Printf(TEXT("PACK  %d / %d slots  %.1f / %.0f kg"), Profile.Loadout.Pack.Num(), SFRules::PackSlots(Profile.Workshop),
		SFRules::TotalWeight(Profile.Loadout.Pack), SFRules::PackWeight(Profile.Workshop));
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FMargin(0.f, 0.f, 14.f, 0.f))[Panel(TEXT("STASH"), Stash)]
		+ SHorizontalBox::Slot().FillWidth(1.f)[Panel(Title, Kit)];
}

TSharedRef<SWidget> SSFMenu::WorkshopPage()
{
	FSFProfile& Profile = Player()->Profile();
	const int32 Level = SFRules::LevelForXP(Profile.XP);

	TSharedRef<SVerticalBox> Upgrades = SNew(SVerticalBox);
	for (const FSFWorkshopDef& Def : SFCatalog::Workshop())
	{
		const int32 Built = SFRules::WorkshopLevel(Profile.Workshop, Def.Upgrade);
		const bool bMaxed = Built >= SFRules::MaxWorkshopLevel;
		const FString Cost = bMaxed ? FString(TEXT("Finished")) : FString::Printf(TEXT("%d credits, "), Def.Credits[Built]) + ListItems(Def.Materials[Built], &Profile.Stash);
		const FSFWorkshopDef* Upgrade = &Def;
		Upgrades->AddSlot().AutoHeight()
		[
			Row(FString::Printf(TEXT("%s  %d / %d"), *Def.Name, Built, SFRules::MaxWorkshopLevel), Parchment, Def.Blurb + TEXT(".  ") + Cost,
				{ Button(bMaxed ? TEXT("Done") : TEXT("Build"), [this, Upgrade]() { SFRules::Upgrade(Player()->Profile(), *Upgrade); AfterChange(); }, SFRules::CanUpgrade(Profile, Def)) })
		];
	}

	TSharedRef<SVerticalBox> Recipes = SNew(SVerticalBox);
	for (const FSFRecipe& Def : SFCatalog::Recipes())
	{
		const FSFItemDef* Item = SFCatalog::FindItem(Def.Output.Id);
		const FSFRecipe* Recipe = &Def;
		const FString Lock = Level < Def.Level ? FString::Printf(TEXT("Needs level %d.  "), Def.Level) : FString();
		Recipes->AddSlot().AutoHeight()
		[
			Row(SFCatalog::DisplayName(Def.Output), Item ? SFCatalog::RarityColor(Item->Rarity) : Ash, Lock + ListItems(Def.Inputs, &Profile.Stash),
				{ Button(TEXT("Craft"), [this, Recipe]() { SFRules::Craft(Player()->Profile(), *Recipe); AfterChange(); }, SFRules::CanCraft(Profile, Def)) })
		];
	}
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FMargin(0.f, 0.f, 14.f, 0.f))[Panel(TEXT("UPGRADES"), Upgrades)]
		+ SHorizontalBox::Slot().FillWidth(1.f)[Panel(TEXT("CRAFTING"), Recipes)];
}

TSharedRef<SWidget> SSFMenu::TraderPage()
{
	FSFProfile& Profile = Player()->Profile();
	TSharedRef<SVerticalBox> Sell = SNew(SVerticalBox);
	for (int32 Index = 0; Index < Profile.Stash.Num(); ++Index)
	{
		Sell->AddSlot().AutoHeight()
		[
			ItemRow(Profile.Stash[Index], { Button(FString::Printf(TEXT("Sell for %d"), SFRules::SellValue(Profile.Stash[Index])),
				[this, Index]() { SFRules::Sell(Player()->Profile(), Index); AfterChange(); }) })
		];
	}
	TSharedRef<SVerticalBox> Buy = SNew(SVerticalBox);
	for (const FSFItemStack& Stack : SFCatalog::TraderStock())
	{
		const int32 Price = SFRules::BuyPrice(Stack);
		Buy->AddSlot().AutoHeight()
		[
			ItemRow(Stack, { Button(FString::Printf(TEXT("Buy for %d"), Price), [this, Stack]() { SFRules::Buy(Player()->Profile(), Stack); AfterChange(); }, Profile.Credits >= Price) })
		];
	}
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FMargin(0.f, 0.f, 14.f, 0.f))[Panel(TEXT("SELL FROM STASH"), Sell)]
		+ SHorizontalBox::Slot().FillWidth(1.f)[Panel(FString::Printf(TEXT("BUY  (%d credits)"), Profile.Credits), Buy)];
}

TSharedRef<SWidget> SSFMenu::ContractsPage()
{
	FSFProfile& Profile = Player()->Profile();
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (int32 Index = 0; Index < Profile.Contracts.Num(); ++Index)
	{
		const FSFContractDef* Def = SFCatalog::FindContract(Profile.Contracts[Index].Id);
		if (!Def)
		{
			continue;
		}
		const bool bDone = SFRules::IsContractDone(Profile.Contracts[Index]);
		const FString Note = FString::Printf(TEXT("%s  (%d / %d)   Pays %d credits, %d XP and "), *Def->Text, Profile.Contracts[Index].Done, Def->Needed, Def->Credits, Def->XP) + SFCatalog::DisplayName(Def->Reward);
		List->AddSlot().AutoHeight()
		[
			Row(Def->Name, bDone ? Leaf : Parchment, Note, { Button(TEXT("Claim"), [this, Index]() { SFRules::ClaimContract(Player()->Profile(), Index); AfterChange(); }, bDone, bDone) })
		];
	}
	return Panel(TEXT("CONTRACTS"), List);
}

TSharedRef<SWidget> SSFMenu::FriendsPage()
{
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	List->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 12.f))
	[
		Label(TEXT("Host a game, then have friends join with your address. On the same network, use your computer's local address (like 192.168.1.20). Over the internet, your router must forward UDP port 7777 to your computer."), 14, Ash, true)
	];
	List->AddSlot().AutoHeight().Padding(FMargin(0.f, 6.f))[Button(TEXT("Host a game"), [this]() { Player()->HostGame(); }, true, true, 18)];
	List->AddSlot().AutoHeight().Padding(FMargin(0.f, 18.f, 0.f, 6.f))[Label(TEXT("Friend's address"), 14, Parchment)];
	List->AddSlot().AutoHeight()
	[
		SNew(SEditableTextBox)
			.Text(FText::FromString(JoinAddress))
			.HintText(FText::FromString(TEXT("192.168.1.20")))
			.OnTextChanged_Lambda([this](const FText& Words) { JoinAddress = Words.ToString(); })
	];
	List->AddSlot().AutoHeight().Padding(FMargin(0.f, 10.f))[Button(TEXT("Join"), [this]() { Player()->JoinGame(JoinAddress); })];
	return Panel(TEXT("FRIENDS"), List);
}

TSharedRef<SWidget> SSFMenu::SettingsPage()
{
	const auto Nudge = [this](float Step)
	{
		return [this, Step]()
		{
			float& Speed = Player()->Profile().MouseSensitivity;
			Speed = FMath::Clamp(Speed + Step, 0.1f, 4.f);
			AfterChange();
		};
	};
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	List->AddSlot().AutoHeight()
	[
		Row(FString::Printf(TEXT("Mouse speed  %.1f"), Player()->Profile().MouseSensitivity), Parchment, TEXT("How fast you turn"), { Button(TEXT("Slower"), Nudge(-0.1f)), Button(TEXT("Faster"), Nudge(0.1f)) })
	];
	List->AddSlot().AutoHeight().Padding(FMargin(0.f, 14.f))
	[
		Label(TEXT("WASD move    Shift sprint    Ctrl roll    Space jump    C crouch\nLeft mouse fire    Right mouse aim    R reload    1, 2 or wheel swap weapon    V strike\nQ ability    G throw    X next gadget    H heal    E use    F lamp    T ping\nTab backpack    P or Esc pause"), 14, Ash, true)
	];
	if (Kind == ESFMenu::Hideout)
	{
		List->AddSlot().AutoHeight()
		[
			Row(TEXT("Start over"), Ember, TEXT("Deletes your stash, credits and progress. This can't be undone."),
				{ Button(bConfirmReset ? TEXT("Yes, delete it all") : TEXT("Start over"), [this]()
				{
					if (bConfirmReset)
					{
						Player()->ResetProfile();
					}
					bConfirmReset = !bConfirmReset;
					Rebuild();
				}, true, bConfirmReset) })
		];
		List->AddSlot().AutoHeight()[Row(TEXT("Leave"), Parchment, TEXT("Everything is saved"), { Button(TEXT("Quit game"), [this]() { Player()->QuitGame(); }) })];
	}
	return Panel(TEXT("SETTINGS"), List);
}

// --- During a delve ---

TSharedRef<SWidget> SSFMenu::BackpackScreen()
{
	ASFDelver* Delver = Player()->GetDelver();
	if (!Delver)
	{
		return SNew(SBox);
	}
	USFInventoryComponent* Bag = Delver->Inventory;

	TSharedRef<SVerticalBox> Held = SNew(SVerticalBox);
	for (int32 Slot = 0; Slot < 2; ++Slot)
	{
		if (Bag->Hand(Slot).IsValid())
		{
			Held->AddSlot().AutoHeight()[ItemRow(Bag->Hand(Slot), { Button(TEXT("Drop"), [Bag, Slot]() { Bag->ServerDropWeapon(Slot); }) })];
		}
		else
		{
			Held->AddSlot().AutoHeight()[Row(TEXT("Empty hand"), Ash, TEXT(""), {})];
		}
	}
	Held->AddSlot().AutoHeight().Padding(FMargin(0.f, 18.f, 0.f, 4.f))[Label(FString::Printf(TEXT("SAFE POCKET  %d / %d"), Bag->Safe.Num(), SFRules::SafeSlots), 18, Leaf)];
	Held->AddSlot().AutoHeight()[Label(TEXT("Comes home even if you don't."), 12, Ash)];
	for (int32 Index = 0; Index < Bag->Safe.Num(); ++Index)
	{
		Held->AddSlot().AutoHeight()[ItemRow(Bag->Safe[Index], { Button(TEXT("Take out"), [Bag, Index]() { Bag->ServerUnprotect(Index); }) })];
	}

	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (int32 Index = 0; Index < Bag->Pack.Num(); ++Index)
	{
		const FSFItemStack Stack = Bag->Pack[Index];
		const FSFItemDef* Def = SFCatalog::FindItem(Stack.Id);
		TArray<TSharedRef<SWidget>> Buttons;
		if (Def && Def->Kind == ESFItemKind::Heal)
		{
			Buttons.Add(Button(TEXT("Use"), [this, Stack]() { if (ASFDelver* Who = Player()->GetDelver()) { Who->UseHeal(Stack.Id); Player()->CloseMenu(); } }));
		}
		if (Def && Def->Kind == ESFItemKind::Weapon)
		{
			Buttons.Add(Button(TEXT("To 1"), [Bag, Index]() { Bag->ServerWield(Index, 0); }));
			Buttons.Add(Button(TEXT("To 2"), [Bag, Index]() { Bag->ServerWield(Index, 1); }));
		}
		Buttons.Add(Button(TEXT("Protect"), [Bag, Index]() { Bag->ServerProtect(Index); }));
		Buttons.Add(Button(TEXT("Drop"), [Bag, Index]() { Bag->ServerDrop(Index); }));
		List->AddSlot().AutoHeight()[ItemRow(Stack, Buttons, FString::Printf(TEXT("  worth %d"), SFRules::SellValue(Stack)))];
	}
	if (Bag->Pack.Num() == 0)
	{
		List->AddSlot().AutoHeight()[Label(TEXT("Empty. Search something."), 14, Ash)];
	}

	const FString Title = FString::Printf(TEXT("BACKPACK  %d / %d slots  %.1f / %.0f kg"), Bag->Pack.Num(), Bag->Slots, Bag->Weight(), Bag->MaxWeight);
	return SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor(FSlateColor(FLinearColor(0.f, 0.f, 0.f, 0.55f)))
		.Padding(FMargin(160.f, 110.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(FMargin(0.f, 0.f, 14.f, 0.f))[Panel(TEXT("IN HAND"), Held)]
			+ SHorizontalBox::Slot().FillWidth(1.5f)[Panel(Title, List)]
		];
}

TSharedRef<SWidget> SSFMenu::PauseScreen()
{
	return SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor(FSlateColor(FLinearColor(0.f, 0.f, 0.f, 0.6f)))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(820.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Label(TEXT("The valley doesn't pause. Find somewhere quiet."), 16, Amber)]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 14.f))[SettingsPage()]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f))[Button(TEXT("Back to the delve"), [this]() { Player()->CloseMenu(); }, true, true, 18)]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f))[Button(TEXT("Give up (lose everything but your safe pocket)"), [this]() { Player()->Abandon(); })]
			]
		];
}
