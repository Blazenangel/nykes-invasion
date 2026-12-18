#include "NykesActors.h"
#include "NykesEnemy.h"
#include "NykesPlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/CollisionProfile.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"

// ---------------------------------------------------------------- shapes

namespace NykesShapes
{
	UStaticMesh* Cube()     { return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); }
	UStaticMesh* Sphere()   { return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")); }
	UStaticMesh* Cylinder() { return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")); }
	UStaticMesh* Cone()     { return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone")); }

	UMaterialInstanceDynamic* Paint(UStaticMeshComponent* Component, const FLinearColor& Color)
	{
		if (!Component)
		{
			return nullptr;
		}
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (!Base)
		{
			return nullptr;
		}
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, Component);
		Mid->SetVectorParameterValue(TEXT("Color"), Color);
		Component->SetMaterial(0, Mid);
		return Mid;
	}
}

static ANykesPlayerCharacter* NykesGetPlayer(const UObject* Ctx)
{
	return Cast<ANykesPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(Ctx, 0));
}

// ---------------------------------------------------------------- shape actor

ANykesShapeActor::ANykesShapeActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
}

void ANykesShapeActor::Setup(UStaticMesh* InMesh, const FVector& Scale, const FLinearColor& Color, bool bBlocksPawns, float LifeSeconds)
{
	Mesh->SetStaticMesh(InMesh);
	Mesh->SetWorldScale3D(Scale);
	NykesShapes::Paint(Mesh, Color);
	if (bBlocksPawns)
	{
		Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	if (LifeSeconds > 0.f)
	{
		SetLifeSpan(LifeSeconds);
	}
}

// ---------------------------------------------------------------- projectile

ANykesProjectile::ANykesProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
}

void ANykesProjectile::Launch(AActor* InOwner, const FVector& Direction, float Speed, float InDamage, ENykesProjectileKind InKind, bool bFromPlayer, int32 InPierce, const FLinearColor& Color)
{
	SetOwner(InOwner);
	Velocity = Direction.GetSafeNormal() * Speed;
	Damage = InDamage;
	Kind = InKind;
	bPlayerOwned = bFromPlayer;
	PierceLeft = InPierce;

	float Size = 0.15f;
	switch (Kind)
	{
	case ENykesProjectileKind::Water:    Size = 0.4f; HitRadius = 70.f; break;
	case ENykesProjectileKind::Shuriken: Size = 0.45f; HitRadius = 80.f; break;
	case ENykesProjectileKind::Rock:     Size = 0.3f; HitRadius = 60.f; break;
	case ENykesProjectileKind::Hook:     Size = 0.12f; Life = 0.6f; break;
	case ENykesProjectileKind::Poison:   Size = 0.35f; HitRadius = 60.f; break;
	default: break;
	}
	Mesh->SetStaticMesh(NykesShapes::Sphere());
	Mesh->SetWorldScale3D(FVector(Size));
	NykesShapes::Paint(Mesh, Color);
}

void ANykesProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Life -= DeltaSeconds;
	if (Life <= 0.f)
	{
		Destroy();
		return;
	}

	if (bHoming)
	{
		const FVector ToTarget = (HomingTarget - GetActorLocation()).GetSafeNormal2D();
		const float SpeedNow = Velocity.Size();
		Velocity = FMath::VInterpNormalRotationTo(Velocity.GetSafeNormal(), ToTarget, DeltaSeconds, 300.f) * SpeedNow;
		if (FVector::Dist2D(HomingTarget, GetActorLocation()) < 40.f)
		{
			bHoming = false;
		}
	}

	const FVector From = GetActorLocation();
	const FVector To = From + Velocity * DeltaSeconds;

	FHitResult WallHit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (GetOwner())
	{
		Params.AddIgnoredActor(GetOwner());
	}
	if (GetWorld()->LineTraceSingleByObjectType(WallHit, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		Destroy();
		return;
	}
	SetActorLocation(To);

	if (bPlayerOwned)
	{
		for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
		{
			ANykesEnemy* Enemy = *It;
			if (Enemy->IsDead() || AlreadyHit.Contains(Enemy))
			{
				continue;
			}
			if (FVector::Dist(Enemy->GetActorLocation(), To) > HitRadius + Enemy->GetBodyRadius())
			{
				continue;
			}
			AlreadyHit.Add(Enemy);
			if (Kind == ENykesProjectileKind::Hook)
			{
				Enemy->ReceiveHit(Damage, GetOwner(), 0.f, FColor(220, 210, 180));
				if (!Enemy->IsBoss() && GetOwner())
				{
					const FVector Pull = (GetOwner()->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
					Enemy->LaunchCharacter(Pull * 1500.f + FVector(0, 0, 200.f), true, true);
					Enemy->ApplyStatus(TEXT("Rooted"), 0.5f);
				}
				Destroy();
				return;
			}
			const FColor Col = Kind == ENykesProjectileKind::Water || Kind == ENykesProjectileKind::Shuriken ? FColor(140, 210, 255) : FColor::White;
			Enemy->ReceiveHit(Damage, GetOwner(), Kind == ENykesProjectileKind::Water ? 600.f : 150.f, Col);
			if (StatusOnHit != NAME_None)
			{
				Enemy->ApplyStatus(StatusOnHit, StatusSeconds);
			}
			if (PierceLeft-- <= 0)
			{
				Destroy();
				return;
			}
		}
	}
	else if (ANykesPlayerCharacter* Player = NykesGetPlayer(this))
	{
		if (!Player->IsDead() && FVector::Dist(Player->GetActorLocation(), To) < HitRadius + 40.f)
		{
			Player->TakeHit(Damage, GetOwner(), Kind == ENykesProjectileKind::Poison);
			Destroy();
		}
	}
}

// ---------------------------------------------------------------- pickup

ANykesPickup::ANykesPickup()
{
	PrimaryActorTick.bCanEverTick = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
}

void ANykesPickup::SetupVisual(const FLinearColor& Color, float Size)
{
	Mesh->SetStaticMesh(NykesShapes::Cube());
	Mesh->SetWorldScale3D(FVector(Size));
	NykesShapes::Paint(Mesh, Color);
}

void ANykesPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Spin += DeltaSeconds * 90.f;
	SetActorRotation(FRotator(0.f, Spin, 0.f));
	FullMessageCooldown -= DeltaSeconds;

	if (Delay > 0.f)
	{
		Delay -= DeltaSeconds;
		return;
	}

	ANykesPlayerCharacter* Player = NykesGetPlayer(this);
	if (!Player || Player->IsDead())
	{
		return;
	}
	if (FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) > 140.f)
	{
		return;
	}

	if (Gold > 0)
	{
		Player->AddGold(Gold);
		Player->AddFloatText(GetActorLocation(), FString::Printf(TEXT("+%d gold"), Gold), FColor(255, 210, 100));
		Destroy();
		return;
	}
	if (LoreCardId != NAME_None)
	{
		Player->AddLoreCard(LoreCardId);
		Destroy();
		return;
	}
	if (Player->GetInventory()->TryAddItem(Item))
	{
		Player->AddFloatText(GetActorLocation(), Label, FColor(255, 230, 160));
		Destroy();
	}
	else if (FullMessageCooldown <= 0.f)
	{
		Player->AddMessage(FString::Printf(TEXT("%s won't fit - make room in your backpack (Tab)"), *Label), FColor(255, 140, 120));
		FullMessageCooldown = 3.f;
	}
}

// ---------------------------------------------------------------- zone

ANykesZone::ANykesZone()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ANykesZone::Start(ENykesZoneKind InKind, float InRadius, float InSeconds, float InPower, const FVector& InForward)
{
	Kind = InKind;
	Radius = InRadius;
	Remaining = InSeconds;
	Total = InSeconds;
	Power = InPower;
	Forward = InForward.GetSafeNormal2D();
	if (Forward.IsNearlyZero())
	{
		Forward = FVector::ForwardVector;
	}
}

void ANykesZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UWorld* World = GetWorld();
	ANykesPlayerCharacter* Player = NykesGetPlayer(this);

	Remaining -= DeltaSeconds;
	if (Remaining <= 0.f)
	{
		Destroy();
		return;
	}
	TickTimer -= DeltaSeconds;
	const bool bPulse = TickTimer <= 0.f;

	FVector C = GetActorLocation();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);
	auto Ground = [&](float R, const FColor& Col, float Thick)
	{
		DrawDebugCircle(World, C + FVector(0, 0, 5), R, 40, Col, false, -1.f, 0, Thick, FVector(1, 0, 0), FVector(0, 1, 0), false);
	};

	switch (Kind)
	{
	case ENykesZoneKind::Flame:
	{
		if (Player)
		{
			C = Player->GetActorLocation();
			Forward = Player->GetActorForwardVector();
			SetActorLocation(C);
		}
		for (int32 i = 0; i < 6; ++i)
		{
			const FVector Dir = Forward.RotateAngleAxis(FMath::FRandRange(-25.f, 25.f), FVector::UpVector);
			DrawDebugLine(World, C + Dir * 60.f, C + Dir * FMath::FRandRange(250.f, Radius), FColor(255, FMath::RandRange(90, 200), 30), false, -1.f, 0, 6.f);
		}
		if (bPulse)
		{
			TickTimer = 0.1f;
			for (TActorIterator<ANykesEnemy> It(World); It; ++It)
			{
				const FVector To = It->GetActorLocation() - C;
				if (!It->IsDead() && To.Size2D() < Radius && FVector::DotProduct(To.GetSafeNormal2D(), Forward) > 0.9f)
				{
					It->ReceiveHit(4.f * Power, Player, 0.f, FColor(255, 150, 60), false);
					It->ApplyStatus(TEXT("Burn"), 3.f);
				}
			}
		}
		break;
	}
	case ENykesZoneKind::FireWall:
	{
		const FVector A = C - Right * Radius, B = C + Right * Radius;
		for (int32 i = 0; i < 4; ++i)
		{
			const FVector P = FMath::Lerp(A, B, FMath::FRand());
			DrawDebugLine(World, P, P + FVector(0, 0, FMath::FRandRange(80.f, 220.f)), FColor(255, FMath::RandRange(80, 200), 30), false, -1.f, 0, 8.f);
		}
		DrawDebugLine(World, A, B, FColor(255, 120, 40), false, -1.f, 0, 10.f);
		if (bPulse)
		{
			TickTimer = 0.2f;
			for (TActorIterator<ANykesEnemy> It(World); It; ++It)
			{
				const FVector P = It->GetActorLocation();
				const FVector Closest = FMath::ClosestPointOnSegment(P, A, B);
				if (!It->IsDead() && FVector::Dist2D(P, Closest) < 90.f)
				{
					It->ReceiveHit(4.f * Power, Player, 0.f, FColor(255, 150, 60), false);
					It->ApplyStatus(TEXT("Burn"), 3.f);
					if (!It->IsBoss())
					{
						It->LaunchCharacter(Forward * 1100.f + FVector(0, 0, 150.f), true, true);
					}
				}
			}
		}
		break;
	}
	case ENykesZoneKind::Steam:
	case ENykesZoneKind::Sandstorm:
	{
		const bool bSteam = Kind == ENykesZoneKind::Steam;
		const FColor Col = bSteam ? FColor(235, 240, 245) : FColor(215, 180, 120);
		Ground(Radius, Col, 4.f);
		for (int32 i = 0; i < 3; ++i)
		{
			const FVector P = C + FVector(FMath::FRandRange(-Radius, Radius) * 0.7f, FMath::FRandRange(-Radius, Radius) * 0.7f, FMath::FRandRange(20.f, 160.f));
			DrawDebugSphere(World, P, 25.f, 6, Col, false, -1.f, 0, 2.f);
		}
		if (bPulse)
		{
			TickTimer = 0.3f;
			for (TActorIterator<ANykesEnemy> It(World); It; ++It)
			{
				if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), C) < Radius)
				{
					if (bSteam)
					{
						It->ReceiveHit(3.f * Power, Player, 0.f, FColor(235, 240, 245), false);
					}
					It->ApplyStatus(TEXT("Blind"), 0.5f);
					It->ApplyStatus(TEXT("Slowed"), 0.5f);
				}
			}
		}
		break;
	}
	case ENykesZoneKind::LavaWave:
	{
		const float R = 60.f + (1.f - Remaining / Total) * Radius;
		Ground(R, FColor(255, 70, 20), 14.f);
		for (TActorIterator<ANykesEnemy> It(World); It; ++It)
		{
			if (!It->IsDead() && !HitOnce.Contains(*It) && FVector::Dist2D(It->GetActorLocation(), C) < R)
			{
				HitOnce.Add(*It);
				It->ReceiveHit(18.f * Power, Player, 700.f, FColor(255, 110, 40));
				It->ApplyStatus(TEXT("Burn"), 4.f);
			}
		}
		break;
	}
	case ENykesZoneKind::FirePatch:
	{
		Ground(Radius, FColor(255, 110, 30), 6.f);
		DrawDebugLine(World, C, C + FVector(0, 0, FMath::FRandRange(40.f, 110.f)), FColor(255, 170, 40), false, -1.f, 0, 6.f);
		if (bPulse)
		{
			TickTimer = 0.3f;
			for (TActorIterator<ANykesEnemy> It(World); It; ++It)
			{
				if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), C) < Radius + It->GetBodyRadius())
				{
					It->ReceiveHit(3.f * Power, Player, 0.f, FColor(255, 150, 60), false);
					It->ApplyStatus(TEXT("Burn"), 3.f);
				}
			}
		}
		break;
	}
	case ENykesZoneKind::Roots:
	{
		for (int32 i = 0; i < 10; ++i)
		{
			const FVector Dir = Forward.RotateAngleAxis(i * 36.f, FVector::UpVector);
			DrawDebugLine(World, C + Dir * 30.f, C + Dir * Radius * 0.9f + FVector(0, 0, 60.f), Power > 1.2f ? FColor(255, 120, 40) : FColor(110, 75, 40), false, -1.f, 0, 6.f);
		}
		if (bPulse)
		{
			TickTimer = 0.25f;
			for (TActorIterator<ANykesEnemy> It(World); It; ++It)
			{
				if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), C) < Radius)
				{
					It->ApplyStatus(TEXT("Rooted"), 0.3f);
				}
			}
		}
		break;
	}
	case ENykesZoneKind::Storm:
	{
		Ground(Radius, FColor(90, 90, 120), 3.f);
		DrawDebugSphere(World, C + FVector(0, 0, 600.f), Radius * 0.6f, 10, FColor(70, 70, 90), false, -1.f, 0, 2.f);
		if (bPulse)
		{
			TickTimer = 0.35f;
			const FVector Strike = C + FVector(FMath::FRandRange(-Radius, Radius), FMath::FRandRange(-Radius, Radius), 0.f) * 0.8f;
			DrawDebugLine(World, Strike + FVector(0, 0, 600.f), Strike, FColor(255, 240, 80), false, 0.2f, 0, 8.f);
			for (TActorIterator<ANykesEnemy> It(World); It; ++It)
			{
				if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), Strike) < 150.f)
				{
					It->ReceiveHit(12.f * Power, Player, 0.f, FColor(255, 240, 80));
					It->ApplyStatus(TEXT("Shock"), 3.f);
				}
			}
		}
		break;
	}
	case ENykesZoneKind::HolyTornado:
	{
		// Air + Faith: a small tornado of holy crosses that heals you (and your team, once multiplayer exists).
		C += Forward * 160.f * DeltaSeconds;
		SetActorLocation(C);
		const float T = GetWorld()->GetTimeSeconds();
		for (int32 i = 0; i < 5; ++i)
		{
			const float Ang = T * 4.f + i * (2.f * UE_PI / 5.f);
			const float H = 40.f + i * 45.f;
			const float R = Radius * (0.3f + 0.12f * i);
			const FVector P = C + FVector(FMath::Cos(Ang) * R, FMath::Sin(Ang) * R, H);
			DrawDebugLine(World, P - FVector(0, 0, 30), P + FVector(0, 0, 30), FColor(255, 235, 170), false, -1.f, 0, 5.f);
			DrawDebugLine(World, P - FVector(0, 15, 0) + FVector(0, 0, 10), P + FVector(0, 15, 0) + FVector(0, 0, 10), FColor(255, 235, 170), false, -1.f, 0, 5.f);
		}
		Ground(Radius, FColor(255, 235, 170), 3.f);
		if (bPulse)
		{
			TickTimer = 0.25f;
			if (Player && FVector::Dist2D(Player->GetActorLocation(), C) < Radius * 1.5f)
			{
				Player->Heal(Player->MaxHealth * 0.03f * Power);
			}
			for (TActorIterator<ANykesEnemy> It(World); It; ++It)
			{
				if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), C) < Radius)
				{
					It->ReceiveHit(2.5f * Power, Player, 0.f, FColor(255, 235, 170), false);
				}
			}
		}
		break;
	}
	case ENykesZoneKind::HealCross:
	{
		DrawDebugLine(World, C, C + FVector(0, 0, 260), FColor(255, 235, 170), false, -1.f, 0, 12.f);
		DrawDebugLine(World, C + FVector(0, -70, 180), C + FVector(0, 70, 180), FColor(255, 235, 170), false, -1.f, 0, 12.f);
		Ground(Radius, FColor(255, 235, 170), 4.f);
		if (bPulse)
		{
			TickTimer = 0.25f;
			if (Player && FVector::Dist2D(Player->GetActorLocation(), C) < Radius)
			{
				Player->Heal(3.f * Power);
				Player->Inspired = FMath::Max(Player->Inspired, 1.f);
			}
		}
		break;
	}
	case ENykesZoneKind::Gale:
	{
		const float T = GetWorld()->GetTimeSeconds();
		for (int32 i = 0; i < 4; ++i)
		{
			DrawDebugCircle(World, C + FVector(0, 0, 40.f + i * 60.f), Radius * (0.4f + 0.15f * i), 24, FColor(210, 235, 255), false, -1.f, 0, 3.f, FVector(FMath::Cos(T), FMath::Sin(T), 0), FVector(-FMath::Sin(T), FMath::Cos(T), 0), false);
		}
		if (bPulse)
		{
			TickTimer = 0.4f;
			for (TActorIterator<ANykesEnemy> It(World); It; ++It)
			{
				if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), C) < Radius)
				{
					It->ApplyStatus(TEXT("Rooted"), 0.5f);
					It->ReceiveHit(3.f * Power, Player, 0.f, FColor(210, 235, 255), false);
				}
			}
		}
		break;
	}
	}
}
