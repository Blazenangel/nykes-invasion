// Nykes Invasion - DataTable row types.
// Each struct matches one CSV in Content/Nykes/Data (the CSV's first column, "Name", becomes the row name).
// Import: drag the CSV into the Content Browser and pick the matching row struct.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "NykesTypes.generated.h"

/** Races.csv - stat bonuses and one perk per race. */
USTRUCT(BlueprintType)
struct FNykesRaceRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Health = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Stamina = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Mana = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Strength = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Faith = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Endurance = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Perk;
};

/** Classes.csv - stat bonuses, a perk, and favourite weapons (Weapons row names, semicolon-separated) that get the weapon-class bonus. */
USTRUCT(BlueprintType)
struct FNykesClassRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Health = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Stamina = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Mana = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Strength = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Faith = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Endurance = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Perk;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FString FavouriteWeapons;
	/** The class's own special move (the design doc asks for one per class; not designed yet). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText SpecialMove;

	TArray<FString> GetFavouriteWeapons() const
	{
		TArray<FString> Out;
		FavouriteWeapons.ParseIntoArray(Out, TEXT(";"), true);
		return Out;
	}
};

/** Weapons.csv - both hand slots, weapon class and right-click action. */
USTRUCT(BlueprintType)
struct FNykesWeaponRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText LeftHand;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText RightHand;
	/** Light, Heavy, Shield, Ranged or Tool. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName WeaponClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bTwoHanded = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float BaseDamage = 10.f;
	/** Melee reach in centimetres (0 for ranged). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float RangeCm = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float Cooldown = 0.4f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float StaminaCost = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText AltAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Notes;
	/** Backpack cells the main-hand item takes (the doc gives sizes as height x width). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 InvHeight = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 InvWidth = 1;
	/** Off-hand item (second short sword or shield); 0 when there is none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 OffhandInvHeight = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 OffhandInvWidth = 0;
};

/** GearSlots.csv - wearable slots. BaseArmor adds protection; Accessory adds stats or abilities. */
USTRUCT(BlueprintType)
struct FNykesGearSlotRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	/** How many of this slot a character has (2 bracelets, 4 rings). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Count = 1;
	/** BaseArmor, Accessory or Utility. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Category;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 InvHeight = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 InvWidth = 1;
};

/** Materials.csv - crafting and upgrade materials, lowest tier first. */
USTRUCT(BlueprintType)
struct FNykesMaterialRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Tier = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Notes;
};

/** Mobs.csv - regular enemies. Archetype (Melee, Swarm, Brute, Ranged, Caster, Flying) is a first guess for AI. */
USTRUCT(BlueprintType)
struct FNykesMobRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Archetype;
};

/** SkillPaths.csv - the 8 paths of ascendancy. */
USTRUCT(BlueprintType)
struct FNykesSkillPathRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Attack;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText AttackEffect;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Status;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText StatusEffect;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText SecondSkill;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText SecondSkillEffect;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float ManaCost = 15.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float Cooldown = 3.f;
};

/** Combos.csv - one row per pair of paths. bDesigned is false until the design doc describes it. */
USTRUCT(BlueprintType)
struct FNykesComboRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName PathA;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName PathB;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText ComboName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Description;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bDesigned = false;
	/** Character level that unlocks the combo (the doc ties combos to level-ups). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 RequiredLevel = 3;
	/** Set in the editor once the ability Blueprint exists. Not in the CSV. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftClassPtr<UObject> AbilityClass;
};

/** Bosses.csv - the 9 mythic bosses, in suggested build order. */
USTRUCT(BlueprintType)
struct FNykesBossRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	/** The friend who designed this boss (empty if not credited). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FString Designer;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Region;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Mechanics;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 BuildOrder = 0;
};

UENUM(BlueprintType)
enum class ENykesRarity : uint8
{
	Common,
	Rare,
	Epic,
	Mythic
};

/** LoreCards.csv - the in-game trading cards. */
USTRUCT(BlueprintType)
struct FNykesLoreCardRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) ENykesRarity Rarity = ENykesRarity::Common;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText LoreText;
};

/** LostCards.csv - people turned into cards (Missing Persons board). */
USTRUCT(BlueprintType)
struct FNykesLostCardRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Race;
};

/** GearPerks.csv - special perks that wearable gear can roll. */
USTRUCT(BlueprintType)
struct FNykesGearPerkRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Slot;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Description;
	/** Set in the editor: the Gameplay Effect that applies the perk. Not in the CSV. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftClassPtr<UObject> PerkEffect;
};

/** Quests.csv - guild contracts. Type is Hunt, Collect, Deliver, Explore or Raid. */
USTRUCT(BlueprintType)
struct FNykesQuestRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Type;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Target;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Goal = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Title;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Description;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 GoldReward = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 XPReward = 0;
};
