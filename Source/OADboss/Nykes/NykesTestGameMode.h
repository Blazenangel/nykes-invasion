// Nykes Invasion test slice - game mode.
// Builds a walled arena with your house where you start, sends waves of mobs from Mobs.csv,
// drops loot (gold, potions, materials, gear, weapons, lore cards) and calls the Rat King at wave 3.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NykesEnemy.h"
#include "NykesTestGameMode.generated.h"

class ANykesPickup;
struct FNykesItemInstance;

UCLASS()
class OADBOSS_API ANykesTestGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANykesTestGameMode();
	virtual void Tick(float DeltaSeconds) override;

	/** Called by the player on spawn: builds the arena around the spawn point once. */
	void EnsureArena(AActor* Player);
	void OnEnemyKilled(ANykesEnemy* Enemy);
	void SpawnMobsNear(const FString& MobName, ENykesArchetype Archetype, const FVector& Location, int32 Count);
	void SpawnBoss();

	int32 Wave = 1;
	int32 KillsThisWave = 0;
	bool bBossDefeated = false;
	TWeakObjectPtr<ANykesEnemy> Boss;

	static constexpr int32 KillsPerWave = 12;
	static constexpr int32 BossWave = 3;

private:
	void SpawnRandomMob();
	ANykesEnemy* SpawnEnemyAt(const FVector& Location);
	void DropLoot(const ANykesEnemy* Enemy);
	ANykesPickup* SpawnPickup(const FVector& Location);
	void SpawnItemPickup(const FVector& Location, const FNykesItemInstance& Item);
	static ENykesArchetype ParseArchetype(FName Name);

	FVector ArenaCenter = FVector::ZeroVector;
	float FloorZ = 0.f;
	bool bArenaBuilt = false;
	float SpawnTimer = 3.f;
	int32 KillsSinceCard = 0;
};
