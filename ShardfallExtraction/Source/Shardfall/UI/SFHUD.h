#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SFHUD.generated.h"

class ASFDelver;
class ASFGameState;

/** Everything drawn over the game during a delve. Sizes are in 1080p pixels and scale with the window. */
UCLASS()
class SHARDFALL_API ASFHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawCrosshair(const ASFDelver& Delver);
	void DrawVitals(const ASFDelver& Delver);
	void DrawWeapon(const ASFDelver& Delver);
	void DrawCompass(const ASFDelver& Delver, const ASFGameState& State);
	void DrawPrompt(const ASFDelver& Delver);
	void DrawFriends(const ASFDelver& Delver);
	void DrawThreats(const ASFDelver& Delver);
	void DrawMessages(const ASFGameState& State);
	void DrawHurt(const ASFDelver& Delver);

	void Box(float X, float Y, float W, float H, const FLinearColor& Color);
	void Bar(float X, float Y, float W, float H, float Alpha, const FLinearColor& Color);
	/** Align: 0 left, 0.5 centre, 1 right. */
	void Text(const FString& Words, float X, float Y, float Size, const FLinearColor& Color, float Align = 0.f);
	void Marker(const FVector& Where, const FString& Words, const FLinearColor& Color, const ASFDelver& Delver);

	float Scale = 1.f;
	float Width = 1920.f;
};
