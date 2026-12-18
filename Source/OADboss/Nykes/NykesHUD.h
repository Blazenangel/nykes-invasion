// Nykes Invasion test slice - HUD drawn with the Canvas (no widget assets needed):
// health / stamina / mana bars, both hand slots, skills, the belt row, messages, boss bar,
// and the Tab inventory: character on the left with equipped gear, the 9 x 6 backpack grid, stats.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NykesHUD.generated.h"

class ANykesPlayerCharacter;
class UFont;

UCLASS()
class OADBOSS_API ANykesHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void Label(const FString& Text, float X, float Y, const FLinearColor& Color, UFont* InFont = nullptr, float Scale = 1.f, bool bCenter = false);
	void Bar(float X, float Y, float W, float H, float Fraction, const FLinearColor& Color, const FString& Text);
	void Box(float X, float Y, float W, float H, const FLinearColor& Fill = FLinearColor(0.04f, 0.03f, 0.06f, 0.8f));
	void DrawWorldText(ANykesPlayerCharacter* P);
	void DrawMainHUD(ANykesPlayerCharacter* P);
	void DrawInventory(ANykesPlayerCharacter* P);

	UFont* Small() const;
	UFont* Medium() const;
	UFont* Large() const;
};
