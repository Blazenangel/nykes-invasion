#include "NykesTestGameMode.h"
#include "NykesActors.h"
#include "NykesDataSubsystem.h"
#include "NykesHUD.h"
#include "NykesInventoryComponent.h"
#include "NykesPlayerCharacter.h"
#include "NykesTypes.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

ANykesTestGameMode::ANykesTestGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ANykesPlayerCharacter::StaticClass();
	HUDClass = ANykesHUD::StaticClass();
}

ENykesArchetype ANykesTestGameMode::ParseArchetype(FName Name)
{
	const FString S = Name.ToString();
	if (S == TEXT("Swarm")) return ENykesArchetype::Swarm;
	if (S == TEXT("Brute")) return ENykesArchetype::Brute;
	if (S == TEXT("Ranged")) return ENykesArchetype::Ranged;
	if (S == TEXT("Caster")) return ENykesArchetype::Caster;
	if (S == TEXT("Flying")) return ENykesArchetype::Flying;
	return ENykesArchetype::Melee;
}

void ANykesTestGameMode::EnsureArena(AActor* Player)
{
	if (bArenaBuilt || !Player)
	{
		return;
	}
	bArenaBuilt = true;

	float HalfHeight = 92.f;
	if (const ACharacter* Char = Cast<ACharacter>(Player))
	{
		HalfHeight = Char->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	ArenaCenter = Player->GetActorLocation();
	FloorZ = ArenaCenter.Z - HalfHeight - 5.f;

	UWorld* World = GetWorld();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto Shape = [&](UStaticMesh* Mesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale, const FLinearColor& Col, bool bBlock)
	{
		if (ANykesShapeActor* A = World->SpawnActor<ANykesShapeActor>(ANykesShapeActor::StaticClass(), Loc, Rot, Params))
		{
			A->Setup(Mesh, Scale, Col, bBlock, 0.f);
		}
	};

	// Floor: a 100 m square of dark stone just under your feet.
	Shape(NykesShapes::Cube(), FVector(ArenaCenter.X, ArenaCenter.Y, FloorZ - 50.f), FRotator::ZeroRotator, FVector(100.f, 100.f, 1.f), FLinearColor(0.16f, 0.15f, 0.18f), true);

	// A ring of walls 45 m out keeps the mobs in.
	const int32 Segments = 32;
	const float Radius = 4500.f;
	for (int32 i = 0; i < Segments; ++i)
	{
		const float Ang = 360.f * i / Segments;
		const FVector Dir = FVector::ForwardVector.RotateAngleAxis(Ang, FVector::UpVector);
		Shape(NykesShapes::Cube(), FVector(ArenaCenter.X, ArenaCenter.Y, FloorZ + 200.f) + Dir * Radius, FRotator(0.f, Ang + 90.f, 0.f), FVector(9.2f, 1.f, 4.f), FLinearColor(0.28f, 0.26f, 0.31f), true);
	}

	// Ruined pillars to fight around (and for the Rat King to charge into).
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector Dir = FVector::ForwardVector.RotateAngleAxis(45.f * i + 22.5f, FVector::UpVector);
		const float Dist = i % 2 ? 1600.f : 2800.f;
		Shape(NykesShapes::Cylinder(), FVector(ArenaCenter.X, ArenaCenter.Y, FloorZ + 175.f) + Dir * Dist, FRotator::ZeroRotator, FVector(1.6f, 1.6f, 3.5f), FLinearColor(0.35f, 0.33f, 0.37f), true);
	}

	// Your house - the respawn point from the design doc.
	const FVector HouseLoc(ArenaCenter.X - 500.f, ArenaCenter.Y, FloorZ + 150.f);
	Shape(NykesShapes::Cube(), HouseLoc, FRotator::ZeroRotator, FVector(3.f, 4.f, 3.f), FLinearColor(0.38f, 0.26f, 0.15f), true);
	Shape(NykesShapes::Cone(), HouseLoc + FVector(0.f, 0.f, 230.f), FRotator::ZeroRotator, FVector(3.6f, 4.6f, 1.6f), FLinearColor(0.42f, 0.14f, 0.1f), true);
	Shape(NykesShapes::Cube(), HouseLoc + FVector(152.f, 0.f, -45.f), FRotator::ZeroRotator, FVector(0.05f, 0.9f, 2.f), FLinearColor(0.2f, 0.12f, 0.06f), false);
}

void ANykesTestGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bArenaBuilt)
	{
		return;
	}
	ANykesPlayerCharacter* Player = Cast<ANykesPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Player || Player->IsDead())
	{
		return;
	}

	int32 Alive = 0;
	for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead()) ++Alive;
	}
	const int32 Desired = FMath::Min(14, 3 + Wave * 2);
	SpawnTimer -= DeltaSeconds;
	if (Alive < Desired && SpawnTimer <= 0.f)
	{
		SpawnRandomMob();
		SpawnTimer = 1.2f;
	}
}

ANykesEnemy* ANykesTestGameMode::SpawnEnemyAt(const FVector& Location)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	return GetWorld()->SpawnActor<ANykesEnemy>(ANykesEnemy::StaticClass(), FVector(Location.X, Location.Y, FloorZ + 110.f), FRotator::ZeroRotator, Params);
}

void ANykesTestGameMode::SpawnRandomMob()
{
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
	if (!Data || !Data->Mobs) return;
	const TArray<FName> Names = Data->Mobs->GetRowNames();
	if (Names.Num() == 0) return;

	const FName Pick = Names[FMath::RandRange(0, Names.Num() - 1)];
	const FNykesMobRow* Row = Data->Mobs->FindRow<FNykesMobRow>(Pick, TEXT("Mob"), false);
	const FVector Dir = FVector::ForwardVector.RotateAngleAxis(FMath::FRandRange(0.f, 360.f), FVector::UpVector);
	if (ANykesEnemy* E = SpawnEnemyAt(ArenaCenter + Dir * FMath::FRandRange(1800.f, 3800.f)))
	{
		E->InitMob(Row ? Row->DisplayName.ToString() : Pick.ToString(), Row ? ParseArchetype(Row->Archetype) : ENykesArchetype::Melee, Wave);
	}
}

void ANykesTestGameMode::SpawnMobsNear(const FString& MobName, ENykesArchetype Archetype, const FVector& Location, int32 Count)
{
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector Dir = FVector::ForwardVector.RotateAngleAxis(360.f * i / FMath::Max(1, Count), FVector::UpVector);
		if (ANykesEnemy* E = SpawnEnemyAt(Location + Dir * 250.f))
		{
			E->InitMob(MobName, Archetype, Wave);
		}
	}
}

void ANykesTestGameMode::SpawnBoss()
{
	if (Boss.IsValid() && !Boss->IsDead())
	{
		return;
	}
	if (ANykesEnemy* E = SpawnEnemyAt(ArenaCenter + FVector(2600.f, 0.f, 0.f)))
	{
		E->InitRatKing(Wave);
		Boss = E;
		if (ANykesPlayerCharacter* Player = Cast<ANykesPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
		{
			Player->ShowBanner(TEXT("Aero, the Rat King"), TEXT("He turned his whole city into cards"));
		}
	}
}

ANykesPickup* ANykesTestGameMode::SpawnPickup(const FVector& Location)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Loc(Location.X + FMath::FRandRange(-60.f, 60.f), Location.Y + FMath::FRandRange(-60.f, 60.f), FloorZ + 30.f);
	return GetWorld()->SpawnActor<ANykesPickup>(ANykesPickup::StaticClass(), Loc, FRotator::ZeroRotator, Params);
}

void ANykesTestGameMode::SpawnItemPickup(const FVector& Location, const FNykesItemInstance& Item)
{
	ANykesPlayerCharacter* Player = Cast<ANykesPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (ANykesPickup* P = SpawnPickup(Location))
	{
		P->Item = Item;
		P->Label = ANykesPlayerCharacter::ItemDisplayName(Item);
		P->SetupVisual(Player ? Player->ItemColor(Item) : FLinearColor::Gray, 0.3f);
	}
}

void ANykesTestGameMode::DropLoot(const ANykesEnemy* Enemy)
{
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
	const FVector Loc = Enemy->GetActorLocation();
	const bool bBoss = Enemy->IsBoss();

	if (ANykesPickup* G = SpawnPickup(Loc))
	{
		G->Gold = FMath::Max(1, FMath::RoundToInt(Enemy->GoldValue * FMath::FRandRange(0.8f, 1.4f)));
		G->Label = TEXT("Gold");
		G->SetupVisual(FLinearColor(1.f, 0.8f, 0.2f), 0.15f);
	}

	auto RandomRow = [](const UDataTable* Table) -> FName
	{
		const TArray<FName> Names = Table ? Table->GetRowNames() : TArray<FName>();
		return Names.Num() ? Names[FMath::RandRange(0, Names.Num() - 1)] : NAME_None;
	};
	// Lower material tiers are common, Ultimium is rare.
	auto RandomMaterial = [&]() -> FName
	{
		const TArray<FName> Names = Data && Data->Materials ? Data->Materials->GetRowNames() : TArray<FName>();
		if (Names.Num() == 0) return FName(TEXT("Wood"));
		const int32 Idx = FMath::Min(Names.Num() - 1, FMath::FloorToInt(FMath::Pow(FMath::FRand(), bBoss ? 0.6f : 2.2f) * Names.Num()));
		return Names[Idx];
	};

	if (FMath::FRand() < (bBoss ? 1.f : 0.12f))
	{
		const TCHAR* Types[] = { TEXT("Health"), TEXT("Health"), TEXT("Stamina"), TEXT("Mana") };
		FNykesItemInstance It;
		It.ItemId = FName(*FString::Printf(TEXT("Potion:%s"), Types[FMath::RandRange(0, 3)]));
		It.Kind = ENykesItemKind::Potion;
		It.MaxStack = 5;
		SpawnItemPickup(Loc, It);
	}
	if (FMath::FRand() < (bBoss ? 1.f : 0.10f))
	{
		FNykesItemInstance It;
		It.ItemId = FName(*(TEXT("Material:") + RandomMaterial().ToString()));
		It.Kind = ENykesItemKind::Treasure;
		It.MaxStack = 10;
		SpawnItemPickup(Loc, It);
	}
	const int32 GearDrops = bBoss ? 2 : (FMath::FRand() < 0.07f ? 1 : 0);
	for (int32 g = 0; g < GearDrops; ++g)
	{
		const FName Slot = Data ? RandomRow(Data->GearSlots) : NAME_None;
		const FNykesGearSlotRow* Row = Data && Data->GearSlots ? Data->GearSlots->FindRow<FNykesGearSlotRow>(Slot, TEXT("Slot"), false) : nullptr;
		if (!Row) break;
		FNykesItemInstance It;
		It.ItemId = FName(*FString::Printf(TEXT("Gear:%s:%s"), *Slot.ToString(), *RandomMaterial().ToString()));
		It.Kind = ENykesItemKind::Gear;
		It.Width = FMath::Max(1, Row->InvWidth);
		It.Height = FMath::Max(1, Row->InvHeight);
		SpawnItemPickup(Loc, It);
	}
	if (FMath::FRand() < (bBoss ? 1.f : 0.03f) && Data)
	{
		const FName WeaponName = RandomRow(Data->Weapons);
		if (const FNykesWeaponRow* W = Data->Weapons->FindRow<FNykesWeaponRow>(WeaponName, TEXT("Weapon"), false))
		{
			FNykesItemInstance It;
			It.ItemId = FName(*(TEXT("Weapon:") + WeaponName.ToString()));
			It.Kind = ENykesItemKind::Weapon;
			It.Width = FMath::Max(1, W->InvWidth);
			It.Height = FMath::Max(1, W->InvHeight);
			SpawnItemPickup(Loc, It);
		}
	}

	// Lore cards: rare, after defeating enough enemies (from the design doc).
	++KillsSinceCard;
	FName Card = NAME_None;
	if (bBoss)
	{
		Card = TEXT("ratking");
	}
	else if (KillsSinceCard >= 15 && FMath::FRand() < 0.35f && Data)
	{
		KillsSinceCard = 0;
		Card = RandomRow(Data->LoreCards);
		if (Card == TEXT("ratking")) Card = TEXT("undercity");
	}
	if (Card != NAME_None)
	{
		if (ANykesPickup* P = SpawnPickup(Loc))
		{
			P->LoreCardId = Card;
			P->Label = TEXT("Lore card");
			P->SetupVisual(FLinearColor(0.75f, 0.55f, 1.f), 0.25f);
		}
	}
}

void ANykesTestGameMode::OnEnemyKilled(ANykesEnemy* Enemy)
{
	ANykesPlayerCharacter* Player = Cast<ANykesPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (Player)
	{
		Player->AddXP(Enemy->XPValue);
		++Player->Kills;
	}
	DropLoot(Enemy);

	if (Enemy->IsBoss())
	{
		bBossDefeated = true;
		for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
		{
			if (*It != Enemy && It->DisplayName == TEXT("Rats")) It->ReceiveHit(9999.f, nullptr, 0.f, FColor::White, false);
		}
		if (Player) Player->ShowBanner(TEXT("Victory!"), TEXT("Aero, the Rat King, is defeated. The waves continue - how long can you last?"));
		return;
	}

	if (++KillsThisWave >= KillsPerWave)
	{
		KillsThisWave = 0;
		++Wave;
		if (Player) Player->ShowBanner(FString::Printf(TEXT("Wave %d"), Wave), TEXT("Tougher mobs are coming"));
		if (Wave == BossWave && !bBossDefeated)
		{
			SpawnBoss();
		}
	}
}
