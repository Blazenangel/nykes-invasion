// Nykes Invasion test slice - the player character.
// Reads keys directly (no Input Action assets needed), so it works in any project.
// Race, class, weapon and skill paths come from the CSVs; press F1-F5 in game to cycle them.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NykesTypes.h"
#include "NykesActors.h"
#include "NykesInventoryComponent.h"
#include "NykesPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class APlayerController;

USTRUCT()
struct FNykesFloatText
{
	GENERATED_BODY()
	FVector Location = FVector::ZeroVector;
	FString Text;
	FColor Color = FColor::White;
	float Life = 1.f;
};

USTRUCT()
struct FNykesMessage
{
	GENERATED_BODY()
	FString Text;
	FColor Color = FColor::White;
	float Life = 4.f;
};

UCLASS()
class OADBOSS_API ANykesPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANykesPlayerCharacter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// ---- components
	UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> BodyMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> HeadMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> WeaponMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> OffhandMesh;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UNykesInventoryComponent> Inventory;

	// ---- build (row names from the CSVs)
	FName RaceId, ClassId, WeaponId, PathAId, PathBId;

	// ---- stats (the doc's six, after race, class, level and gear)
	int32 StatHealth = 10, StatStamina = 10, StatMana = 10, StatStrength = 10, StatFaith = 10, StatEndurance = 10;
	float MaxHealth = 120.f, MaxStamina = 110.f, MaxMana = 100.f;
	float Health = 120.f, Stamina = 110.f, Mana = 100.f;
	float StrMul = 1.f, SpellMul = 1.f, CritChance = 0.05f, DamageReduction = 0.f, MoveSpeedMul = 1.f;
	int32 Level = 1, XP = 0, Gold = 0, Kills = 0;

	// ---- state the HUD reads
	float Inspired = 0.f, Dizzy = 0.f;
	float SkillCooldown[3] = { 0.f, 0.f, 0.f };
	float SkillCooldownMax[3] = { 1.f, 1.f, 1.f };
	bool bBlocking = false;
	bool bReverseGrip = false;
	float CrossbowCharge = 0.f;
	bool bInventoryOpen = false;
	FIntPoint InvCursor = FIntPoint(0, 0);
	int32 SelectedEquipSlot = 0;
	TMap<FName, FNykesItemInstance> Equipped;
	TArray<FName> LoreCards;
	TArray<FNykesFloatText> FloatTexts;
	TArray<FNykesMessage> Messages;
	FString BannerTitle, BannerSub;
	float BannerTime = 0.f;
	TArray<FString> LastLost;
	bool bShowHelp = true;

	// ---- API used by enemies, pickups, zones and the HUD
	void TakeHit(float Damage, AActor* Source, bool bPoison);
	void Heal(float Amount);
	void AddGold(int32 Amount);
	void AddXP(int32 Amount);
	void AddLoreCard(FName CardId);
	void AddMessage(const FString& Text, const FColor& Color);
	void AddFloatText(const FVector& Location, const FString& Text, const FColor& Color);
	void ShowBanner(const FString& Title, const FString& Sub);
	AActor* GetDecoy() const;
	void DamageDecoy(float Amount);
	bool IsDead() const { return bDead; }
	UNykesInventoryComponent* GetInventory() const { return Inventory; }

	int32 XPForNextLevel() const;
	const FNykesWeaponRow* GetWeapon() const;
	bool IsFavouriteWeapon() const;
	FString GetPathSkillName(FName Path) const;
	FString GetComboName() const;
	int32 GetComboLevel() const;
	TArray<FName> GetEquipSlots() const;
	static FString ItemDisplayName(const FNykesItemInstance& Item);
	FLinearColor ItemColor(const FNykesItemInstance& Item) const;
	FString RaceName() const;
	FString ClassName() const;

private:
	void HandleInput(float DeltaSeconds, APlayerController* PC);
	void HandleInventoryInput(APlayerController* PC);
	void RecomputeStats(bool bRefill);
	void RefreshVisuals();
	void CycleBuild(int32 Which);
	void GiveStarterItems();

	void Attack(bool bAlt);
	void Dodge();
	void CastSkill(int32 Slot);
	void CastPath(FName Path, float Power);
	void CastCombo(float Power);
	void UseBelt(int32 Index);
	void ToggleLockOn();
	void UseOrEquipAtCursor();
	void DropAtCursor();
	void UnequipSelected();
	bool EquipItem(const FNykesItemInstance& Item);
	void DropItemOnGround(const FNykesItemInstance& Item);
	void Die();
	void Respawn();

	FVector AimPoint(float MaxDistance) const;
	FVector FacingForAttack();
	void MeleeSweep(const FVector& Facing, float Range, float ArcDegrees, float Damage, float Knockback);
	ANykesProjectile* FireProjectile(const FVector& Direction, float Speed, float Damage, ENykesProjectileKind Kind, int32 Pierce, const FLinearColor& Color);
	ANykesZone* SpawnZone(ENykesZoneKind Kind, const FVector& Location, float Radius, float Seconds, float Power, const FVector& Forward);
	void SpawnDecoy(float Power, bool bBurning);

	bool bDead = false;
	float DeathTimer = 0.f;
	float Invulnerable = 0.f;
	float AttackCooldown = 0.f;
	float DodgeTime = 0.f;
	float SinceStaminaUse = 10.f;
	float TiredMessageCooldown = 0.f;
	FVector HomeLocation = FVector::ZeroVector;
	TWeakObjectPtr<AActor> LockTarget;
	TWeakObjectPtr<ANykesShapeActor> Decoy;
	float DecoyHealth = 0.f;
	bool bDecoyBurning = false;
	float DecoyAttackTimer = 0.f;
	bool bChargingCrossbow = false;
	int32 BeltPotionsGiven = 0;
};
