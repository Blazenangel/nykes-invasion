#include "NykesHUD.h"
#include "NykesPlayerCharacter.h"
#include "NykesEnemy.h"
#include "NykesTestGameMode.h"
#include "NykesDataSubsystem.h"
#include "NykesInventoryComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

namespace
{
	const FLinearColor Gold(0.91f, 0.76f, 0.45f);
	const FLinearColor Ink(0.95f, 0.9f, 0.78f);
	const FLinearColor Quiet(0.62f, 0.58f, 0.5f);
}

UFont* ANykesHUD::Small() const { return GEngine ? GEngine->GetSmallFont() : nullptr; }
UFont* ANykesHUD::Medium() const { return GEngine ? GEngine->GetMediumFont() : nullptr; }
UFont* ANykesHUD::Large() const { return GEngine ? GEngine->GetLargeFont() : nullptr; }

void ANykesHUD::Label(const FString& Text, float X, float Y, const FLinearColor& Color, UFont* InFont, float Scale, bool bCenter)
{
	UFont* F = InFont ? InFont : Small();
	if (bCenter)
	{
		float W = 0.f, H = 0.f;
		GetTextSize(Text, W, H, F, Scale);
		X -= W * 0.5f;
	}
	DrawText(Text, FLinearColor(0.f, 0.f, 0.f, Color.A * 0.8f), X + 1.f, Y + 1.f, F, Scale);
	DrawText(Text, Color, X, Y, F, Scale);
}

void ANykesHUD::Box(float X, float Y, float W, float H, const FLinearColor& Fill)
{
	DrawRect(Fill, X, Y, W, H);
	const FLinearColor Edge(0.35f, 0.29f, 0.18f, 0.9f);
	DrawLine(X, Y, X + W, Y, Edge);
	DrawLine(X, Y + H, X + W, Y + H, Edge);
	DrawLine(X, Y, X, Y + H, Edge);
	DrawLine(X + W, Y, X + W, Y + H, Edge);
}

void ANykesHUD::Bar(float X, float Y, float W, float H, float Fraction, const FLinearColor& Color, const FString& Text)
{
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X - 2.f, Y - 2.f, W + 4.f, H + 4.f);
	DrawRect(FLinearColor(0.08f, 0.06f, 0.1f, 0.9f), X, Y, W, H);
	DrawRect(Color, X, Y, W * FMath::Clamp(Fraction, 0.f, 1.f), H);
	if (!Text.IsEmpty())
	{
		Label(Text, X + 6.f, Y + H * 0.5f - 7.f, FLinearColor::White);
	}
}

void ANykesHUD::DrawHUD()
{
	Super::DrawHUD();
	ANykesPlayerCharacter* P = Cast<ANykesPlayerCharacter>(GetOwningPawn());
	if (!P || !Canvas)
	{
		return;
	}
	DrawWorldText(P);
	if (P->bInventoryOpen)
	{
		DrawInventory(P);
	}
	else
	{
		DrawMainHUD(P);
	}
}

void ANykesHUD::DrawWorldText(ANykesPlayerCharacter* P)
{
	// Names and health over enemies
	for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || It->IsBoss()) continue;
		if (FVector::Dist(It->GetActorLocation(), P->GetActorLocation()) > 2200.f) continue;
		const FVector S = Project(It->GetActorLocation() + FVector(0.f, 0.f, 150.f * It->GetBodyRadius() / 40.f));
		if (S.Z <= 0.f) continue;
		Label(It->DisplayName, S.X, S.Y - 18.f, FLinearColor(0.75f, 0.85f, 1.f), Small(), 1.f, true);
		if (It->GetHealthFraction() < 1.f)
		{
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), S.X - 30.f, S.Y, 60.f, 5.f);
			DrawRect(FLinearColor(0.85f, 0.25f, 0.3f), S.X - 30.f, S.Y, 60.f * It->GetHealthFraction(), 5.f);
		}
	}
	// Damage numbers
	for (const FNykesFloatText& F : P->FloatTexts)
	{
		const FVector S = Project(F.Location);
		if (S.Z <= 0.f) continue;
		FLinearColor C(F.Color);
		C.A = FMath::Clamp(F.Life * 1.5f, 0.f, 1.f);
		Label(F.Text, S.X, S.Y, C, Medium(), 1.f, true);
	}
}

void ANykesHUD::DrawMainHUD(ANykesPlayerCharacter* P)
{
	const float W = Canvas->ClipX, H = Canvas->ClipY;

	// ---- bars (top left)
	Bar(20.f, 20.f, 300.f, 20.f, P->Health / P->MaxHealth, FLinearColor(0.79f, 0.21f, 0.25f), FString::Printf(TEXT("HEALTH  %d / %d"), FMath::CeilToInt(P->Health), FMath::RoundToInt(P->MaxHealth)));
	Bar(20.f, 48.f, 300.f, 14.f, P->Stamina / P->MaxStamina, FLinearColor(0.25f, 0.68f, 0.37f), FString::Printf(TEXT("STAMINA  %d"), FMath::FloorToInt(P->Stamina)));
	Bar(20.f, 70.f, 300.f, 14.f, P->Mana / P->MaxMana, FLinearColor(0.25f, 0.5f, 0.88f), FString::Printf(TEXT("MANA  %d"), FMath::FloorToInt(P->Mana)));
	Bar(20.f, 92.f, 300.f, 5.f, static_cast<float>(P->XP) / FMath::Max(1, P->XPForNextLevel()), Gold, FString());
	Label(FString::Printf(TEXT("Level %d"), P->Level), 334.f, 18.f, Gold, Medium());
	Label(FString::Printf(TEXT("%s %s"), *P->RaceName(), *P->ClassName()), 334.f, 42.f, Quiet);

	FString Status;
	if (P->Inspired > 0.f) Status += TEXT("Inspired   ");
	if (P->Dizzy > 0.f) Status += TEXT("Poisoned   ");
	if (P->bBlocking) Status += TEXT("Blocking   ");
	if (P->bReverseGrip) Status += TEXT("Reverse grip   ");
	if (!Status.IsEmpty()) Label(Status, 20.f, 104.f, FLinearColor(1.f, 0.9f, 0.6f));

	// ---- hand slots (bottom left)
	const FNykesWeaponRow* Wp = P->GetWeapon();
	const float HY = H - 90.f;
	Box(20.f, HY, 170.f, 70.f);
	Box(196.f, HY, 170.f, 70.f);
	Label(TEXT("LEFT HAND"), 30.f, HY + 6.f, Quiet);
	Label(TEXT("RIGHT HAND"), 206.f, HY + 6.f, Quiet);
	Label(Wp ? Wp->LeftHand.ToString() : TEXT("-"), 30.f, HY + 24.f, Ink, Medium());
	Label(Wp && !Wp->RightHand.IsEmpty() ? Wp->RightHand.ToString() : (Wp && Wp->bTwoHanded ? TEXT("(two-handed)") : TEXT("(free)")), 206.f, HY + 24.f, Ink, Medium());
	Label(TEXT("LMB attack"), 30.f, HY + 48.f, Quiet);
	Label(Wp ? TEXT("RMB ") + Wp->AltAction.ToString() : FString(), 206.f, HY + 48.f, Quiet);
	if (P->IsFavouriteWeapon()) Label(TEXT("* class weapon +15%"), 30.f, HY - 18.f, FLinearColor(0.6f, 0.9f, 0.68f));

	// ---- skills
	const FString Names[3] = { P->GetPathSkillName(P->PathAId), P->GetPathSkillName(P->PathBId), P->GetComboName() };
	const TCHAR* Keys[3] = { TEXT("Q"), TEXT("E"), TEXT("R") };
	for (int32 i = 0; i < 3; ++i)
	{
		const float X = 384.f + i * 120.f;
		Box(X, HY, 110.f, 70.f);
		const float Cd = P->SkillCooldown[i] / FMath::Max(0.01f, P->SkillCooldownMax[i]);
		if (Cd > 0.f) DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X, HY, 110.f, 70.f * Cd);
		Label(Keys[i], X + 8.f, HY + 6.f, Gold, Medium());
		Label(Names[i].Left(14), X + 8.f, HY + 30.f, Ink);
		if (i == 2 && P->Level < P->GetComboLevel())
		{
			Label(FString::Printf(TEXT("Lv %d"), P->GetComboLevel()), X + 8.f, HY + 48.f, Quiet);
		}
		else if (P->SkillCooldown[i] > 0.f)
		{
			Label(FString::Printf(TEXT("%.1fs"), P->SkillCooldown[i]), X + 8.f, HY + 48.f, FLinearColor::White);
		}
	}

	// ---- belt (top row of the backpack)
	UNykesInventoryComponent* Inv = P->GetInventory();
	const float Slot = 52.f;
	const float BX = W * 0.5f - (Inv->Columns * (Slot + 4.f)) * 0.5f + 160.f;
	const float BY = H - 76.f;
	Label(TEXT("BELT"), BX, BY - 18.f, Quiet);
	for (int32 i = 0; i < Inv->Columns; ++i)
	{
		const float X = BX + i * (Slot + 4.f);
		Box(X, BY, Slot, Slot);
		FNykesItemInstance It;
		if (Inv->GetBeltItem(i, It))
		{
			DrawRect(P->ItemColor(It), X + 6.f, BY + 6.f, Slot - 12.f, Slot - 12.f);
			if (It.StackCount > 1) Label(FString::Printf(TEXT("x%d"), It.StackCount), X + Slot - 22.f, BY + Slot - 18.f, FLinearColor::White);
		}
		Label(FString::FromInt(i + 1), X + 4.f, BY + 2.f, Gold);
	}

	// ---- run info (top right)
	const ANykesTestGameMode* GM = Cast<ANykesTestGameMode>(UGameplayStatics::GetGameMode(this));
	TArray<TPair<FString, FLinearColor>> Info;
	Info.Add({ FString::Printf(TEXT("Wave %d"), GM ? GM->Wave : 1), Gold });
	Info.Add({ FString::Printf(TEXT("Gold carried: %d"), P->Gold), FLinearColor(1.f, 0.82f, 0.4f) });
	Info.Add({ FString::Printf(TEXT("Kills: %d"), P->Kills), Ink });
	Info.Add({ FString::Printf(TEXT("Lore cards: %d"), P->LoreCards.Num()), FLinearColor(0.85f, 0.75f, 1.f) });
	if (GM && !GM->bBossDefeated) Info.Add({ FString::Printf(TEXT("Aero, the Rat King, arrives at wave %d"), ANykesTestGameMode::BossWave), FLinearColor(1.f, 0.6f, 0.55f) });
	const float IW = 300.f;
	Box(W - IW - 20.f, 20.f, IW, 14.f + Info.Num() * 20.f);
	for (int32 i = 0; i < Info.Num(); ++i) Label(Info[i].Key, W - IW - 8.f, 27.f + i * 20.f, Info[i].Value);

	// ---- messages and banner
	for (int32 i = 0; i < P->Messages.Num(); ++i)
	{
		FLinearColor C(P->Messages[i].Color);
		C.A = FMath::Clamp(P->Messages[i].Life, 0.f, 1.f);
		Label(P->Messages[i].Text, W * 0.5f, 24.f + i * 22.f, C, Small(), 1.2f, true);
	}
	if (P->BannerTime > 0.f)
	{
		FLinearColor C = Gold;
		C.A = FMath::Clamp(P->BannerTime, 0.f, 1.f);
		Label(P->BannerTitle, W * 0.5f, H * 0.28f, C, Large(), 1.6f, true);
		Label(P->BannerSub, W * 0.5f, H * 0.28f + 48.f, FLinearColor(0.85f, 0.8f, 0.7f, C.A), Medium(), 1.f, true);
	}

	// ---- boss bar
	if (GM && GM->Boss.IsValid() && !GM->Boss->IsDead())
	{
		const float BW = FMath::Min(640.f, W - 100.f);
		const float BBY = H - 150.f;
		const TCHAR* Phases[] = { TEXT(""), TEXT("The Rat Horde"), TEXT("The Massive Rat"), TEXT("The Sword of Rats"), TEXT("The Rat Serpent") };
		Label(FString::Printf(TEXT("Aero, the Rat King - %s"), Phases[FMath::Clamp(GM->Boss->BossPhase, 1, 4)]), W * 0.5f, BBY - 22.f, FLinearColor(0.85f, 0.77f, 1.f), Medium(), 1.f, true);
		Bar(W * 0.5f - BW * 0.5f, BBY, BW, 12.f, GM->Boss->GetHealthFraction(), FLinearColor(0.6f, 0.3f, 0.8f), FString());
	}

	// ---- help
	if (P->bShowHelp)
	{
		const TArray<FString> Lines = {
			TEXT("WASD move  |  Mouse look  |  Shift sprint  |  Space dodge  |  T lock-on"),
			TEXT("LMB attack  |  RMB weapon special (hold to block / charge crossbow)"),
			TEXT("Q / E skills  |  E unlocks at level 5  |  R combo (level 5)  |  1-9 belt potions  |  Tab inventory"),
			TEXT("Test keys: F1 race  F2 class  F3 weapon  F4/F5 skill paths  F6 level up  F7 boss  |  H hide help") };
		const float HW = 560.f;
		Box(W - HW - 20.f, H - 20.f - Lines.Num() * 18.f - 12.f, HW, Lines.Num() * 18.f + 12.f);
		for (int32 i = 0; i < Lines.Num(); ++i) Label(Lines[i], W - HW - 10.f, H - 26.f - (Lines.Num() - i) * 18.f, Quiet);
	}

	// ---- data problems
	if (const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this))
	{
		if (!Data->MissingFiles.IsEmpty())
		{
			Label(TEXT("Missing CSV files in ") + Data->GetDataFolder() + TEXT(": ") + FString::Join(Data->MissingFiles, TEXT(", ")), 20.f, 130.f, FLinearColor::Red);
		}
	}

	if (P->IsDead())
	{
		DrawRect(FLinearColor(0.25f, 0.f, 0.f, 0.35f), 0.f, 0.f, W, H);
		if (P->LastLost.Num() > 0)
		{
			Label(TEXT("Lost: ") + FString::Join(P->LastLost, TEXT(", ")).Left(160), W * 0.5f, H * 0.28f + 80.f, FLinearColor(1.f, 0.7f, 0.7f), Small(), 1.f, true);
		}
	}
}

void ANykesHUD::DrawInventory(ANykesPlayerCharacter* P)
{
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	DrawRect(FLinearColor(0.02f, 0.015f, 0.03f, 0.82f), 0.f, 0.f, W, H);

	UNykesInventoryComponent* Inv = P->GetInventory();
	const float Cell = 50.f;
	const float GridW = Inv->Columns * Cell, GridH = Inv->GetRows() * Cell;
	const float DollW = 300.f, StatsW = 300.f, Gap = 30.f;
	const float Total = DollW + Gap + GridW + Gap + StatsW;
	const float X0 = FMath::Max(20.f, W * 0.5f - Total * 0.5f);
	const float Y0 = FMath::Max(60.f, H * 0.5f - 260.f);

	Label(TEXT("Inventory"), X0, Y0 - 50.f, Gold, Large(), 1.2f);

	// ---- character with equipped gear (left)
	Box(X0, Y0, DollW, 460.f);
	const TArray<FName> Slots = P->GetEquipSlots();
	auto TierColor = [P](FName SlotName) -> FLinearColor
	{
		const FNykesItemInstance* It = P->Equipped.Find(SlotName);
		return It ? P->ItemColor(*It) : FLinearColor(0.25f, 0.23f, 0.27f);
	};
	const float CX = X0 + 90.f, CY = Y0 + 30.f;
	DrawRect(TierColor(TEXT("Helmet")), CX - 22.f, CY, 44.f, 44.f);
	DrawRect(TierColor(TEXT("ChestPlate")), CX - 35.f, CY + 50.f, 70.f, 90.f);
	DrawRect(TierColor(TEXT("Bracelet1")), CX - 60.f, CY + 55.f, 20.f, 80.f);
	DrawRect(TierColor(TEXT("Bracelet2")), CX + 40.f, CY + 55.f, 20.f, 80.f);
	DrawRect(TierColor(TEXT("Belt")), CX - 35.f, CY + 142.f, 70.f, 12.f);
	DrawRect(TierColor(TEXT("Legs")), CX - 33.f, CY + 156.f, 30.f, 90.f);
	DrawRect(TierColor(TEXT("Legs")), CX + 3.f, CY + 156.f, 30.f, 90.f);
	DrawRect(TierColor(TEXT("Boots")), CX - 35.f, CY + 248.f, 34.f, 22.f);
	DrawRect(TierColor(TEXT("Boots")), CX + 1.f, CY + 248.f, 34.f, 22.f);
	Label(TEXT("Your character"), CX, CY + 280.f, Quiet, Small(), 1.f, true);

	float SY = Y0 + 12.f;
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		const FNykesItemInstance* It = P->Equipped.Find(Slots[i]);
		const bool bSel = i == P->SelectedEquipSlot;
		if (bSel) DrawRect(FLinearColor(0.91f, 0.76f, 0.45f, 0.2f), X0 + 168.f, SY - 2.f, DollW - 176.f, 18.f);
		Label(Slots[i].ToString(), X0 + 172.f, SY, Quiet);
		Label(It ? ANykesPlayerCharacter::ItemDisplayName(*It) : TEXT("-"), X0 + 172.f, SY + 14.f, It ? P->ItemColor(*It) : FLinearColor(0.4f, 0.38f, 0.42f));
		SY += 32.f;
	}
	Label(FString::Printf(TEXT("Weapon: %s"), *P->WeaponId.ToString()), X0 + 12.f, Y0 + 330.f, Ink);
	Label(TEXT("G next slot   U take off"), X0 + 12.f, Y0 + 350.f, Quiet);

	// ---- backpack grid (middle)
	const float GX = X0 + DollW + Gap, GY = Y0;
	Label(FString::Printf(TEXT("Backpack  %d x %d   (top row = belt)"), Inv->GetRows(), Inv->Columns), GX, GY - 20.f, Quiet);
	for (int32 y = 0; y < Inv->GetRows(); ++y)
	{
		for (int32 x = 0; x < Inv->Columns; ++x)
		{
			Box(GX + x * Cell, GY + y * Cell, Cell, Cell, y == 0 ? FLinearColor(0.1f, 0.08f, 0.14f, 0.9f) : FLinearColor(0.05f, 0.04f, 0.07f, 0.9f));
		}
	}
	for (const FNykesItemInstance& It : Inv->GetItems())
	{
		const float IX = GX + It.Cell.X * Cell + 3.f, IY = GY + It.Cell.Y * Cell + 3.f;
		DrawRect(P->ItemColor(It), IX, IY, It.Width * Cell - 6.f, It.Height * Cell - 6.f);
		const FString Name = ANykesPlayerCharacter::ItemDisplayName(It);
		Label(Name.Left(FMath::Max(4, It.Width * 6)), IX + 3.f, IY + 3.f, FLinearColor(0.05f, 0.03f, 0.02f));
		if (It.StackCount > 1) Label(FString::Printf(TEXT("x%d"), It.StackCount), IX + It.Width * Cell - 30.f, IY + It.Height * Cell - 22.f, FLinearColor::White);
	}
	// cursor
	const float KX = GX + P->InvCursor.X * Cell, KY = GY + P->InvCursor.Y * Cell;
	for (int32 t = 0; t < 3; ++t)
	{
		DrawLine(KX + t, KY + t, KX + Cell - t, KY + t, Gold);
		DrawLine(KX + t, KY + Cell - t, KX + Cell - t, KY + Cell - t, Gold);
		DrawLine(KX + t, KY + t, KX + t, KY + Cell - t, Gold);
		DrawLine(KX + Cell - t, KY + t, KX + Cell - t, KY + Cell - t, Gold);
	}
	FNykesItemInstance Under;
	if (Inv->GetItemAtCell(P->InvCursor, Under))
	{
		Label(ANykesPlayerCharacter::ItemDisplayName(Under) + FString::Printf(TEXT("  (%d x %d)"), Under.Height, Under.Width), GX, GY + GridH + 10.f, Ink, Medium());
	}
	Label(TEXT("Arrows move   Enter equip / drink   X drop   Tab close"), GX, GY + GridH + 36.f, Quiet);

	// ---- stats (right)
	const float TX = GX + GridW + Gap;
	Box(TX, Y0, StatsW, 460.f);
	Label(TEXT("Overall stats"), TX + 12.f, Y0 + 10.f, Gold, Medium());
	const TPair<const TCHAR*, int32> Stats[] = {
		{ TEXT("Health"), P->StatHealth }, { TEXT("Stamina"), P->StatStamina }, { TEXT("Mana"), P->StatMana },
		{ TEXT("Strength"), P->StatStrength }, { TEXT("Faith (luck)"), P->StatFaith }, { TEXT("Endurance"), P->StatEndurance } };
	float RY = Y0 + 40.f;
	for (const TPair<const TCHAR*, int32>& S : Stats)
	{
		Label(S.Key, TX + 12.f, RY, Ink);
		Label(FString::FromInt(S.Value), TX + StatsW - 40.f, RY, Gold);
		RY += 20.f;
	}
	RY += 8.f;
	Label(FString::Printf(TEXT("Max health %d  stamina %d  mana %d"), FMath::RoundToInt(P->MaxHealth), FMath::RoundToInt(P->MaxStamina), FMath::RoundToInt(P->MaxMana)), TX + 12.f, RY, Quiet); RY += 18.f;
	Label(FString::Printf(TEXT("Weapon dmg x%.2f   Spell power x%.2f"), P->StrMul, P->SpellMul), TX + 12.f, RY, Quiet); RY += 18.f;
	Label(FString::Printf(TEXT("Crit %d%%   Damage reduction %d%%"), FMath::RoundToInt(P->CritChance * 100.f), FMath::RoundToInt(P->DamageReduction * 100.f)), TX + 12.f, RY, Quiet); RY += 28.f;

	Label(FString::Printf(TEXT("Lore cards (%d)"), P->LoreCards.Num()), TX + 12.f, RY, FLinearColor(0.85f, 0.75f, 1.f), Medium()); RY += 26.f;
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
	for (int32 i = FMath::Max(0, P->LoreCards.Num() - 8); i < P->LoreCards.Num(); ++i)
	{
		const FNykesLoreCardRow* Row = Data && Data->LoreCards ? Data->LoreCards->FindRow<FNykesLoreCardRow>(P->LoreCards[i], TEXT("Card"), false) : nullptr;
		Label(Row ? Row->DisplayName.ToString() : P->LoreCards[i].ToString(), TX + 12.f, RY, Ink);
		RY += 18.f;
	}
}
