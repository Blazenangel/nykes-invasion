// Nykes Invasion test slice - enemies built from engine shapes.
// Regular mobs come from Mobs.csv; the Rat King boss has the four phases from the design doc.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NykesEnemy.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UENUM()
enum class ENykesArchetype : uint8
{
	Melee,
	Swarm,
	Brute,
	Ranged,
	Caster,
	Flying,
	Boss
};

UCLASS()
class OADBOSS_API ANykesEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	ANykesEnemy();
	virtual void Tick(float DeltaSeconds) override;

	/** Sets up a regular mob. Wave raises health and damage. */
	void InitMob(const FString& InDisplayName, ENykesArchetype InArchetype, int32 Wave);
	/** Sets up Aero, the Rat King. */
	void InitRatKing(int32 Wave);

	void ReceiveHit(float Damage, AActor* Source, float Knockback, const FColor& TextColor, bool bCanCrit = true);
	/** Statuses: Burn, Wet, Winded, Slowed, Rooted, Shock, Blind. */
	void ApplyStatus(FName Status, float Seconds);

	bool IsDead() const { return bDead; }
	bool IsBoss() const { return Archetype == ENykesArchetype::Boss; }
	float GetBodyRadius() const { return BodyRadius; }
	float GetHealthFraction() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Head;

	FString DisplayName;
	ENykesArchetype Archetype = ENykesArchetype::Melee;
	float Health = 30.f;
	float MaxHealth = 30.f;
	float Damage = 6.f;
	int32 XPValue = 5;
	int32 GoldValue = 3;
	int32 BossPhase = 1;

	// Status timers (seconds left)
	float Burn = 0.f, Wet = 0.f, Winded = 0.f, Slowed = 0.f, Rooted = 0.f, Shock = 0.f, Blind = 0.f;

private:
	void Die(AActor* Killer);
	void SetBodyColor(const FLinearColor& Color);
	void SetSize(float Scale);
	AActor* PickTarget() const;
	void TickBoss(float DeltaSeconds, AActor* Target, float Dist);

	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BodyMat;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> HeadMat;

	FLinearColor BaseColor = FLinearColor::Gray;
	float BodyRadius = 40.f;
	float WalkSpeed = 350.f;
	float AttackRange = 120.f;
	float AttackCooldown = 1.2f;
	float WindUp = 0.45f;
	float AttackTimer = 1.f;
	float WindTimer = -1.f;
	float KeepDistance = 0.f;
	float FlashTimer = 0.f;
	float DotAccumulator = 0.f;
	float SpecialTimer = 3.f;
	float WanderAngle = 0.f;
	bool bCharging = false;
	float ChargeTimer = 0.f;
	bool bSweeping = false;
	bool bDead = false;
	bool bAggro = false;
};
