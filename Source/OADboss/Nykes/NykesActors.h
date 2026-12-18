// Nykes Invasion test slice - small helper actors built from Unreal's engine shapes
// (no art assets needed): props and walls, projectiles, loot pickups and skill zones.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NykesInventoryComponent.h"
#include "NykesActors.generated.h"

class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInstanceDynamic;

namespace NykesShapes
{
	UStaticMesh* Cube();
	UStaticMesh* Sphere();
	UStaticMesh* Cylinder();
	UStaticMesh* Cone();
	/** Gives a mesh component a flat colour using the engine's BasicShapeMaterial. */
	UMaterialInstanceDynamic* Paint(UStaticMeshComponent* Component, const FLinearColor& Color);
}

/** A coloured engine shape: floor, wall, pillar, rock wall, house, clone body. */
UCLASS()
class OADBOSS_API ANykesShapeActor : public AActor
{
	GENERATED_BODY()

public:
	ANykesShapeActor();

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;

	void Setup(UStaticMesh* InMesh, const FVector& Scale, const FLinearColor& Color, bool bBlocksPawns, float LifeSeconds);
};

UENUM()
enum class ENykesProjectileKind : uint8
{
	Arrow,
	Water,
	Hook,
	Rock,
	Shuriken,
	EnemyBolt,
	Poison
};

/** A simple moving projectile; hits are found by distance, walls by a line trace. */
UCLASS()
class OADBOSS_API ANykesProjectile : public AActor
{
	GENERATED_BODY()

public:
	ANykesProjectile();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;

	void Launch(AActor* InOwner, const FVector& Direction, float Speed, float InDamage, ENykesProjectileKind InKind, bool bFromPlayer, int32 InPierce = 0, const FLinearColor& Color = FLinearColor::White);

	/** Optional point the projectile curves toward (stone spiral). */
	FVector HomingTarget = FVector::ZeroVector;
	bool bHoming = false;
	FName StatusOnHit = NAME_None;
	float StatusSeconds = 0.f;

private:
	FVector Velocity = FVector::ZeroVector;
	float Damage = 0.f;
	float Life = 3.f;
	float HitRadius = 40.f;
	int32 PierceLeft = 0;
	bool bPlayerOwned = true;
	ENykesProjectileKind Kind = ENykesProjectileKind::Arrow;
	TSet<TWeakObjectPtr<AActor>> AlreadyHit;
};

/** Loot lying on the ground. Walk over it to put it in your backpack, if it fits. */
UCLASS()
class OADBOSS_API ANykesPickup : public AActor
{
	GENERATED_BODY()

public:
	ANykesPickup();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;

	FNykesItemInstance Item;
	FString Label;
	/** Gold pickups add gold instead of an item. */
	int32 Gold = 0;
	/** Lore card pickups add a card to the collection. */
	FName LoreCardId = NAME_None;

	void SetupVisual(const FLinearColor& Color, float Size);

private:
	float Delay = 0.4f;
	float FullMessageCooldown = 0.f;
	float Spin = 0.f;
};

UENUM()
enum class ENykesZoneKind : uint8
{
	Flame,          // Fire: cone in front of the player
	FireWall,       // Fire + Air
	Steam,          // Fire + Water
	LavaWave,       // Fire + Earth
	FirePatch,      // Fire + Lightning trail
	Roots,          // Nature
	Storm,          // Air + Lightning
	HolyTornado,    // Air + Faith
	HealCross,      // Faith
	Sandstorm,      // Earth upgrade
	Gale            // Air + Nature
};

/** An area effect that lasts a few seconds. Visuals use debug drawing, so they show in the editor's Play mode. */
UCLASS()
class OADBOSS_API ANykesZone : public AActor
{
	GENERATED_BODY()

public:
	ANykesZone();
	virtual void Tick(float DeltaSeconds) override;

	void Start(ENykesZoneKind InKind, float InRadius, float InSeconds, float InPower, const FVector& InForward);

private:
	ENykesZoneKind Kind = ENykesZoneKind::Flame;
	float Radius = 300.f;
	float Remaining = 3.f;
	float Total = 3.f;
	float Power = 1.f;
	float TickTimer = 0.f;
	FVector Forward = FVector::ForwardVector;
	TSet<TWeakObjectPtr<AActor>> HitOnce;
};
