#include "NykesEnemy.h"
#include "NykesActors.h"
#include "NykesPlayerCharacter.h"
#include "NykesTestGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/CollisionProfile.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"

ANykesEnemy::ANykesEnemy()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 90.f);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	Body->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	if (CylinderMesh.Succeeded())
	{
		Body->SetStaticMesh(CylinderMesh.Object);
	}
	Body->SetRelativeScale3D(FVector(0.8f, 0.8f, 1.5f));
	Body->SetRelativeLocation(FVector(0.f, 0.f, -15.f));

	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(GetCapsuleComponent());
	Head->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	if (SphereMesh.Succeeded())
	{
		Head->SetStaticMesh(SphereMesh.Object);
	}
	Head->SetRelativeScale3D(FVector(0.5f));
	Head->SetRelativeLocation(FVector(15.f, 0.f, 82.f));

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

	WanderAngle = FMath::FRandRange(0.f, 360.f);
}

void ANykesEnemy::SetSize(float Scale)
{
	const float OldHalf = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	GetCapsuleComponent()->SetCapsuleSize(40.f * Scale, 90.f * Scale);
	AddActorWorldOffset(FVector(0.f, 0.f, 90.f * Scale - OldHalf));
	Body->SetRelativeScale3D(FVector(0.8f * Scale, 0.8f * Scale, 1.5f * Scale));
	Body->SetRelativeLocation(FVector(0.f, 0.f, -15.f * Scale));
	Head->SetRelativeScale3D(FVector(0.5f * Scale));
	Head->SetRelativeLocation(FVector(15.f * Scale, 0.f, 82.f * Scale));
	BodyRadius = 40.f * Scale;
}

void ANykesEnemy::SetBodyColor(const FLinearColor& Color)
{
	if (BodyMat) BodyMat->SetVectorParameterValue(TEXT("Color"), Color);
	if (HeadMat) HeadMat->SetVectorParameterValue(TEXT("Color"), Color * 0.8f);
}

void ANykesEnemy::InitMob(const FString& InDisplayName, ENykesArchetype InArchetype, int32 Wave)
{
	DisplayName = InDisplayName;
	Archetype = InArchetype;

	float Hp = 30.f, Size = 1.f;
	switch (Archetype)
	{
	case ENykesArchetype::Swarm:  Hp = 14.f; Damage = 4.f;  WalkSpeed = 520.f; AttackRange = 80.f;  AttackCooldown = 0.8f; WindUp = 0.25f; Size = 0.6f; XPValue = 3;  GoldValue = 1; break;
	case ENykesArchetype::Brute:  Hp = 85.f; Damage = 15.f; WalkSpeed = 250.f; AttackRange = 170.f; AttackCooldown = 1.8f; WindUp = 0.7f;  Size = 1.5f; XPValue = 12; GoldValue = 7; break;
	case ENykesArchetype::Ranged: Hp = 24.f; Damage = 8.f;  WalkSpeed = 330.f; KeepDistance = 900.f;  AttackCooldown = 2.0f; XPValue = 7; GoldValue = 4; break;
	case ENykesArchetype::Caster: Hp = 22.f; Damage = 9.f;  WalkSpeed = 300.f; KeepDistance = 1050.f; AttackCooldown = 2.4f; XPValue = 7; GoldValue = 5; break;
	case ENykesArchetype::Flying: Hp = 26.f; Damage = 7.f;  WalkSpeed = 460.f; AttackRange = 120.f; AttackCooldown = 1.1f; WindUp = 0.35f; XPValue = 7; GoldValue = 4; break;
	default:                      Hp = 32.f; Damage = 7.f;  WalkSpeed = 380.f; AttackRange = 120.f; AttackCooldown = 1.2f; WindUp = 0.45f; XPValue = 6; GoldValue = 3; break;
	}
	const float Scale = 1.f + 0.2f * (Wave - 1);
	MaxHealth = Health = Hp * Scale;
	Damage *= 1.f + 0.12f * (Wave - 1);
	SetSize(Size);
	if (Archetype == ENykesArchetype::Flying)
	{
		Body->AddRelativeLocation(FVector(0.f, 0.f, 70.f));
		Head->AddRelativeLocation(FVector(0.f, 0.f, 70.f));
	}

	// A colour per mob name, so different mobs are easy to tell apart.
	const uint8 Hue = static_cast<uint8>(GetTypeHash(DisplayName) % 255);
	BaseColor = FLinearColor::MakeFromHSV8(Hue, 150, 170);
	BodyMat = NykesShapes::Paint(Body, BaseColor);
	HeadMat = NykesShapes::Paint(Head, BaseColor * 0.8f);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void ANykesEnemy::InitRatKing(int32 Wave)
{
	DisplayName = TEXT("Aero, the Rat King");
	Archetype = ENykesArchetype::Boss;
	MaxHealth = Health = 900.f * (1.f + 0.2f * (Wave - 1));
	Damage = 12.f;
	WalkSpeed = 300.f;
	AttackCooldown = 2.2f;
	XPValue = 200;
	GoldValue = 150;
	KeepDistance = 700.f;
	SetSize(1.3f);
	BaseColor = FLinearColor(0.35f, 0.15f, 0.5f);
	BodyMat = NykesShapes::Paint(Body, BaseColor);
	HeadMat = NykesShapes::Paint(Head, FLinearColor(1.f, 0.8f, 0.2f)); // golden crown-head
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

AActor* ANykesEnemy::PickTarget() const
{
	ANykesPlayerCharacter* Player = Cast<ANykesPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Player)
	{
		return nullptr;
	}
	if (AActor* Decoy = Player->GetDecoy())
	{
		if (FVector::Dist(Decoy->GetActorLocation(), GetActorLocation()) < 1600.f)
		{
			return Decoy;
		}
	}
	return Player->IsDead() ? nullptr : Player;
}

void ANykesEnemy::ApplyStatus(FName Status, float Seconds)
{
	const float S = IsBoss() && (Status == TEXT("Rooted") || Status == TEXT("Blind")) ? Seconds * 0.3f : Seconds;
	if (Status == TEXT("Burn"))        Burn = FMath::Max(Burn, S);
	else if (Status == TEXT("Wet"))    Wet = FMath::Max(Wet, S);
	else if (Status == TEXT("Winded")) Winded = FMath::Max(Winded, S);
	else if (Status == TEXT("Slowed")) Slowed = FMath::Max(Slowed, S);
	else if (Status == TEXT("Rooted")) Rooted = FMath::Max(Rooted, S);
	else if (Status == TEXT("Shock"))  Shock = FMath::Max(Shock, S);
	else if (Status == TEXT("Blind"))  Blind = FMath::Max(Blind, S);
}

void ANykesEnemy::ReceiveHit(float InDamage, AActor* Source, float Knockback, const FColor& TextColor, bool bCanCrit)
{
	if (bDead)
	{
		return;
	}
	ANykesPlayerCharacter* Player = Cast<ANykesPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	bool bCrit = false;
	if (bCanCrit && Player && FMath::FRand() < Player->CritChance)
	{
		InDamage *= 1.8f;
		bCrit = true;
	}
	InDamage = FMath::Max(1.f, FMath::RoundToFloat(InDamage));
	Health -= InDamage;
	bAggro = true;
	FlashTimer = 0.1f;
	SetBodyColor(FLinearColor::White);

	if (Player)
	{
		Player->AddFloatText(GetActorLocation() + FVector(0, 0, 120), FString::Printf(TEXT("%d%s"), FMath::RoundToInt(InDamage), bCrit ? TEXT("!") : TEXT("")), bCrit ? FColor(255, 215, 70) : TextColor);
	}
	if (Knockback > 0.f && Source && !IsBoss())
	{
		const FVector Dir = (GetActorLocation() - Source->GetActorLocation()).GetSafeNormal2D();
		LaunchCharacter(Dir * Knockback + FVector(0, 0, 120.f), true, true);
	}
	if (Health <= 0.f)
	{
		Die(Source);
	}
}

void ANykesEnemy::Die(AActor* Killer)
{
	if (bDead)
	{
		return;
	}
	bDead = true;
	if (ANykesTestGameMode* GM = Cast<ANykesTestGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->OnEnemyKilled(this);
	}
	SetActorEnableCollision(false);
	Body->SetVisibility(false);
	Head->SetVisibility(false);
	SetLifeSpan(0.2f);
}

void ANykesEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDead)
	{
		return;
	}

	// ---- statuses and damage over time
	float Dps = 0.f;
	if (Burn > 0.f) Dps += 5.f;
	if (Shock > 0.f) Dps += Wet > 0.f ? 12.f : 6.f;
	Burn -= DeltaSeconds; Wet -= DeltaSeconds; Winded -= DeltaSeconds; Slowed -= DeltaSeconds;
	Rooted -= DeltaSeconds; Shock -= DeltaSeconds; Blind -= DeltaSeconds;
	ANykesPlayerCharacter* Player = Cast<ANykesPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (Dps > 0.f)
	{
		DotAccumulator += Dps * DeltaSeconds * (Player ? Player->SpellMul : 1.f);
		if (DotAccumulator >= 4.f)
		{
			ReceiveHit(DotAccumulator, nullptr, 0.f, Shock > 0.f ? FColor(255, 240, 80) : FColor(255, 150, 60), false);
			DotAccumulator = 0.f;
			if (bDead)
			{
				return;
			}
		}
	}

	if (FlashTimer > 0.f)
	{
		FlashTimer -= DeltaSeconds;
		if (FlashTimer <= 0.f && WindTimer < 0.f)
		{
			SetBodyColor(BaseColor);
		}
	}

	AActor* Target = PickTarget();
	if (!Target)
	{
		return;
	}
	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	const float Dist = ToTarget.Size2D();
	const FVector Dir = ToTarget.GetSafeNormal2D();

	if (!bAggro && Dist < 2600.f)
	{
		bAggro = true;
	}

	float SpeedMul = 1.f;
	if (Winded > 0.f) SpeedMul *= 0.6f;
	if (Slowed > 0.f) SpeedMul *= 0.5f;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * SpeedMul;

	if (Rooted > 0.f)
	{
		return;
	}
	if (!bAggro || Blind > 0.f)
	{
		WanderAngle += FMath::FRandRange(-90.f, 90.f) * DeltaSeconds;
		AddMovementInput(FVector::ForwardVector.RotateAngleAxis(WanderAngle, FVector::UpVector), 0.3f);
		return;
	}

	if (IsBoss())
	{
		TickBoss(DeltaSeconds, Target, Dist);
		return;
	}

	ANykesPlayerCharacter* TargetPlayer = Cast<ANykesPlayerCharacter>(Target);

	// ---- finishing a telegraphed melee attack
	if (WindTimer >= 0.f)
	{
		WindTimer -= DeltaSeconds;
		if (WindTimer < 0.f)
		{
			SetBodyColor(BaseColor);
			AttackTimer = AttackCooldown * (Wet > 0.f ? 1.6f : 1.f);
			if (Dist <= AttackRange + BodyRadius + 70.f)
			{
				if (TargetPlayer) TargetPlayer->TakeHit(Damage, this, false);
				else if (Player) Player->DamageDecoy(Damage);
			}
		}
		return;
	}
	AttackTimer -= DeltaSeconds;

	if (Archetype == ENykesArchetype::Ranged || Archetype == ENykesArchetype::Caster)
	{
		if (Dist > KeepDistance + 150.f) AddMovementInput(Dir);
		else if (Dist < KeepDistance - 150.f) AddMovementInput(-Dir);
		else AddMovementInput(FVector::CrossProduct(FVector::UpVector, Dir), 0.4f);

		if (AttackTimer <= 0.f && Dist < 2400.f)
		{
			AttackTimer = AttackCooldown * (Wet > 0.f ? 1.6f : 1.f);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (ANykesProjectile* P = GetWorld()->SpawnActor<ANykesProjectile>(ANykesProjectile::StaticClass(), GetActorLocation() + Dir * 60.f, FRotator::ZeroRotator, Params))
			{
				P->Launch(this, Dir, 1300.f, Damage, ENykesProjectileKind::EnemyBolt, false, 0, Archetype == ENykesArchetype::Caster ? FLinearColor(0.6f, 0.4f, 1.f) : FLinearColor(0.9f, 0.9f, 0.8f));
			}
		}
		return;
	}

	if (Dist > AttackRange + BodyRadius + 40.f)
	{
		AddMovementInput(Dir);
	}
	else if (AttackTimer <= 0.f)
	{
		WindTimer = WindUp;
		SetBodyColor(FLinearColor(1.f, 0.1f, 0.1f)); // telegraph: turns red before hitting - dodge now
	}
}

void ANykesEnemy::TickBoss(float DeltaSeconds, AActor* Target, float Dist)
{
	ANykesPlayerCharacter* Player = Cast<ANykesPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	ANykesTestGameMode* GM = Cast<ANykesTestGameMode>(UGameplayStatics::GetGameMode(this));
	const FVector Dir = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	SetActorRotation(Dir.Rotation());

	// Phase changes by health, as in the design doc: rat horde -> massive rat -> rat with a sword of rats -> rat serpent.
	const float Frac = GetHealthFraction();
	const int32 NewPhase = Frac > 0.75f ? 1 : Frac > 0.5f ? 2 : Frac > 0.25f ? 3 : 4;
	if (NewPhase != BossPhase)
	{
		BossPhase = NewPhase;
		bCharging = false;
		bSweeping = false;
		WindTimer = -1.f;
		if (BossPhase == 2) { SetSize(2.2f); WalkSpeed = 380.f; BaseColor = FLinearColor(0.35f, 0.25f, 0.18f); }
		if (BossPhase == 3) { BaseColor = FLinearColor(0.25f, 0.18f, 0.14f); }
		if (BossPhase == 4) { SetSize(1.0f); WalkSpeed = 650.f; BaseColor = FLinearColor(0.2f, 0.45f, 0.15f); }
		SetBodyColor(BaseColor);
		if (Player)
		{
			const TCHAR* Names[] = { TEXT(""), TEXT("The Rat Horde"), TEXT("The Massive Rat"), TEXT("The Sword of Rats"), TEXT("The Rat Serpent") };
			Player->ShowBanner(FString::Printf(TEXT("Phase %d"), BossPhase), Names[BossPhase]);
		}
	}

	AttackTimer -= DeltaSeconds;
	SpecialTimer -= DeltaSeconds;

	// Touching the boss always hurts.
	if (Dist < BodyRadius + 70.f && AttackTimer <= 0.f && Player && Target == Player)
	{
		Player->TakeHit(bCharging ? 22.f : 10.f, this, false);
		AttackTimer = 0.8f;
	}

	auto Shoot = [&](float AngleOffset, ENykesProjectileKind Kind, const FLinearColor& Color)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector D = Dir.RotateAngleAxis(AngleOffset, FVector::UpVector);
		if (ANykesProjectile* P = GetWorld()->SpawnActor<ANykesProjectile>(ANykesProjectile::StaticClass(), GetActorLocation() + D * (BodyRadius + 40.f), FRotator::ZeroRotator, Params))
		{
			P->Launch(this, D, 1200.f, 9.f, Kind, false, 0, Color);
		}
	};

	switch (BossPhase)
	{
	case 1: // Rat Horde: keeps distance, summons rats, throws rat cards
		if (Dist > KeepDistance + 200.f) AddMovementInput(Dir);
		else if (Dist < KeepDistance - 200.f) AddMovementInput(-Dir);
		if (SpecialTimer <= 0.f && GM)
		{
			SpecialTimer = 7.f;
			GM->SpawnMobsNear(TEXT("Rats"), ENykesArchetype::Swarm, GetActorLocation(), 4);
			if (Player) Player->AddMessage(TEXT("Aero whistles - the horde answers!"), FColor(200, 160, 255));
		}
		if (AttackTimer <= 0.f)
		{
			AttackTimer = 2.2f;
			for (float A : { -15.f, 0.f, 15.f }) Shoot(A, ENykesProjectileKind::EnemyBolt, FLinearColor(0.85f, 0.75f, 1.f));
		}
		break;

	case 2: // Massive Rat: charges
	case 3: // Sword of Rats: charges and sweeps
		if (bCharging)
		{
			ChargeTimer -= DeltaSeconds;
			if (ChargeTimer <= 0.f)
			{
				LaunchCharacter(Dir * 2400.f, true, false);
				bCharging = false;
				SetBodyColor(BaseColor);
				SpecialTimer = 4.f;
			}
			break;
		}
		if (bSweeping)
		{
			WindTimer -= DeltaSeconds;
			if (WindTimer < 0.f)
			{
				bSweeping = false;
				SetBodyColor(BaseColor);
				SpecialTimer = 3.f;
				if (Dist < 480.f && Player && Target == Player)
				{
					Player->TakeHit(24.f, this, false);
				}
			}
			break;
		}
		AddMovementInput(Dir);
		if (SpecialTimer <= 0.f)
		{
			if (BossPhase == 3 && Dist < 480.f && FMath::FRand() < 0.7f)
			{
				bSweeping = true;
				WindTimer = 0.8f;
			}
			else
			{
				bCharging = true;
				ChargeTimer = 0.8f;
			}
			SetBodyColor(FLinearColor(1.f, 0.1f, 0.1f));
		}
		break;

	default: // Rat Serpent: fast, spits poison that makes you dizzy
		AddMovementInput(Dir.RotateAngleAxis(FMath::Sin(GetWorld()->GetTimeSeconds() * 3.f) * 35.f, FVector::UpVector));
		if (SpecialTimer <= 0.f)
		{
			SpecialTimer = 2.2f;
			Shoot(0.f, ENykesProjectileKind::Poison, FLinearColor(0.5f, 0.9f, 0.2f));
		}
		break;
	}
}
