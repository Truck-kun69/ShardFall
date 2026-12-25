#pragma once

#include "CoreMinimal.h"
#include "Player/SFPlayerController.h"
#include "Rules/SFTypes.h"
#include "Styling/SlateTypes.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SHorizontalBox;
class SVerticalBox;

/** All three menus: the hideout, the backpack and pause. It redraws itself after every click. */
class SSFMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSFMenu) : _Owner(nullptr), _Menu(ESFMenu::Hideout) {}
		SLATE_ARGUMENT(ASFPlayerController*, Owner)
		SLATE_ARGUMENT(ESFMenu, Menu)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	enum class EPage : uint8 { Delve, Pack, Workshop, Trader, Contracts, Friends, Settings };

	void Rebuild();
	void AfterChange();

	TSharedRef<SWidget> HideoutScreen();
	TSharedRef<SWidget> BackpackScreen();
	TSharedRef<SWidget> PauseScreen();
	TSharedRef<SWidget> DelvePage();
	TSharedRef<SWidget> PackPage();
	TSharedRef<SWidget> WorkshopPage();
	TSharedRef<SWidget> TraderPage();
	TSharedRef<SWidget> ContractsPage();
	TSharedRef<SWidget> FriendsPage();
	TSharedRef<SWidget> SettingsPage();

	TSharedRef<SWidget> Label(const FString& Words, int32 Size, const FLinearColor& Color, bool bWrap = false) const;
	TSharedRef<SWidget> Button(const FString& Words, TFunction<void()> Action, bool bEnabled = true, bool bStrong = false, int32 Size = 14);
	TSharedRef<SWidget> Panel(const FString& Title, TSharedRef<SWidget> Content) const;
	/** One line of a list: a name, a note and some buttons. */
	TSharedRef<SWidget> Row(const FString& Name, const FLinearColor& Color, const FString& Note, const TArray<TSharedRef<SWidget>>& Buttons) const;
	TSharedRef<SWidget> ItemRow(const FSFItemStack& Stack, const TArray<TSharedRef<SWidget>>& Buttons, const FString& Extra = FString()) const;
	static FString ListItems(const TArray<FSFItemStack>& Stacks, const TArray<FSFItemStack>* Have = nullptr);

	ASFPlayerController* Player() const { return Controller.Get(); }

	TWeakObjectPtr<ASFPlayerController> Controller;
	ESFMenu Kind = ESFMenu::Hideout;
	EPage Page = EPage::Delve;
	FButtonStyle PlainStyle;
	FButtonStyle StrongStyle;
	FString JoinAddress;
	float RefreshIn = 0.5f;
	bool bConfirmReset = false;
	bool bWasRunning = false;
	/** Shows the freshest pack without rebuilding every frame. */
	int32 LastPackSeen = 0;
};
