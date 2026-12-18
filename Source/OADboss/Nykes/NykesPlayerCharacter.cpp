#include "NykesPlayerCharacter.h"
#include "NykesDataSubsystem.h"
#include "NykesEnemy.h"
#include "NykesTestGameMode.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"

namespace
{
	const TCHAR* PathOrder[] = { TEXT("Fire"), TEXT("Air"), TEXT("Water"), TEXT("Earth"), TEXT("Nature"), TEXT("Lightning"), TEXT("Shadow"), TEXT("Faith") };

	TArray<FName> RowNames(const UDataTable* Table)
	{
		return Table ? Table->GetRowNames() : TArray<FName>();
	}

	TArray<FString> SplitId(const FName& Id)
	{
		TArray<FString> Parts;
		Id.ToString().ParseIntoArray(Parts, TEXT(":"), true);
		return Parts;
	}

	FNykesItemInstance MakePotion(const TCHAR* Type)
	{
		FNykesItemInstance It;
		It.ItemId = FName(*FString::Printf(TEXT("Potion:%s"), Type));
		It.Kind = ENykesItemKind::Potion;
		It.Width = 1; It.Height = 1; It.StackCount = 1; It.MaxStack = 5;
		return It;
	}
}

ANykesPlayerCharacter::ANykesPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 92.f);
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 720.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->JumpZVelocity = 600.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetCapsuleComponent());
	CameraBoom->TargetArmLength = 430.f;
	CameraBoom->SocketOffset = FVector(0.f, 55.f, 70.f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	auto MakePart = [&](const TCHAR* Name, UStaticMesh* Mesh, const FVector& Scale, const FVector& Loc)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(GetCapsuleComponent());
		C->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		C->SetStaticMesh(Mesh);
		C->SetRelativeScale3D(Scale);
		C->SetRelativeLocation(Loc);
		return C;
	};
	BodyMesh    = MakePart(TEXT("BodyMesh"),    CylinderMesh.Object, FVector(0.7f, 0.7f, 1.55f), FVector(0.f, 0.f, -15.f));
	HeadMesh    = MakePart(TEXT("HeadMesh"),    SphereMesh.Object,   FVector(0.45f),            FVector(5.f, 0.f, 80.f));
	WeaponMesh  = MakePart(TEXT("WeaponMesh"),  CubeMesh.Object,     FVector(1.2f, 0.08f, 0.08f), FVector(60.f, 45.f, 10.f));
	OffhandMesh = MakePart(TEXT("OffhandMesh"), CubeMesh.Object,     FVector(0.1f, 0.7f, 0.9f),  FVector(35.f, -45.f, 10.f));

	Inventory = CreateDefaultSubobject<UNykesInventoryComponent>(TEXT("Inventory"));
}

void ANykesPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (ANykesTestGameMode* GM = Cast<ANykesTestGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->EnsureArena(this);
	}
	HomeLocation = GetActorLocation();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}

	// Default build: the first race, Fighter if present, the first weapon, Fire + Air.
	if (UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this))
	{
		const TArray<FName> R = RowNames(Data->Races), C = RowNames(Data->Classes), W = RowNames(Data->Weapons);
		RaceId = R.Num() ? R[0] : NAME_None;
		ClassId = C.Contains(TEXT("Fighter")) ? FName(TEXT("Fighter")) : (C.Num() ? C[0] : NAME_None);
		WeaponId = W.Num() ? W[0] : NAME_None;
		if (!Data->MissingFiles.IsEmpty())
		{
			AddMessage(FString::Printf(TEXT("Missing data files in Content/Nykes/Data: %s"), *FString::Join(Data->MissingFiles, TEXT(", "))), FColor::Red);
		}
	}
	PathAId = TEXT("Fire");
	PathBId = TEXT("Air");

	RecomputeStats(true);
	RefreshVisuals();
	GiveStarterItems();
	ShowBanner(TEXT("Nykes Invasion - test slice"), TEXT("You wake up at your house. Mobs approach..."));
}

// ------------------------------------------------------------------ stats

int32 ANykesPlayerCharacter::XPForNextLevel() const
{
	return FMath::RoundToInt(60.f * FMath::Pow(static_cast<float>(Level), 1.4f));
}

const FNykesWeaponRow* ANykesPlayerCharacter::GetWeapon() const
{
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
	return Data && Data->Weapons ? Data->Weapons->FindRow<FNykesWeaponRow>(WeaponId, TEXT("Weapon"), false) : nullptr;
}

bool ANykesPlayerCharacter::IsFavouriteWeapon() const
{
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
	const FNykesClassRow* Cls = Data && Data->Classes ? Data->Classes->FindRow<FNykesClassRow>(ClassId, TEXT("Class"), false) : nullptr;
	return Cls && Cls->GetFavouriteWeapons().Contains(WeaponId.ToString());
}

FString ANykesPlayerCharacter::RaceName() const
{
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
	const FNykesRaceRow* Row = Data && Data->Races ? Data->Races->FindRow<FNykesRaceRow>(RaceId, TEXT("Race"), false) : nullptr;
	return Row ? Row->DisplayName.ToString() : RaceId.ToString();
}

FString ANykesPlayerCharacter::ClassName() const
{
	return ClassId.ToString();
}

TArray<FName> ANykesPlayerCharacter::GetEquipSlots() const
{
	TArray<FName> Slots;
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
	if (Data && Data->GearSlots)
	{
		for (const FName& Name : Data->GearSlots->GetRowNames())
		{
			const FNykesGearSlotRow* Row = Data->GearSlots->FindRow<FNykesGearSlotRow>(Name, TEXT("Slot"), false);
			const int32 Count = Row ? FMath::Max(1, Row->Count) : 1;
			for (int32 i = 1; i <= Count; ++i)
			{
				Slots.Add(Count > 1 ? FName(*FString::Printf(TEXT("%s%d"), *Name.ToString(), i)) : Name);
			}
		}
	}
	return Slots;
}

void ANykesPlayerCharacter::RecomputeStats(bool bRefill)
{
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
	const FNykesRaceRow* Race = Data && Data->Races ? Data->Races->FindRow<FNykesRaceRow>(RaceId, TEXT("Race"), false) : nullptr;
	const FNykesClassRow* Cls = Data && Data->Classes ? Data->Classes->FindRow<FNykesClassRow>(ClassId, TEXT("Class"), false) : nullptr;

	StatHealth = 10 + (Race ? Race->Health : 0) + (Cls ? Cls->Health : 0);
	StatStamina = 10 + (Race ? Race->Stamina : 0) + (Cls ? Cls->Stamina : 0);
	StatMana = 10 + (Race ? Race->Mana : 0) + (Cls ? Cls->Mana : 0);
	StatStrength = 10 + (Race ? Race->Strength : 0) + (Cls ? Cls->Strength : 0);
	StatFaith = 10 + (Race ? Race->Faith : 0) + (Cls ? Cls->Faith : 0);
	StatEndurance = 10 + (Race ? Race->Endurance : 0) + (Cls ? Cls->Endurance : 0);

	// Gear: base armour adds protection by material tier; accessories add stats.
	float Armor = 0.f;
	int32 LeatherPieces = 0;
	bool bBackpack = false;
	for (const TPair<FName, FNykesItemInstance>& Pair : Equipped)
	{
		const TArray<FString> Parts = SplitId(Pair.Value.ItemId); // Gear:Slot:Material
		if (Parts.Num() < 3) continue;
		const FNykesMaterialRow* Mat = Data && Data->Materials ? Data->Materials->FindRow<FNykesMaterialRow>(FName(*Parts[2]), TEXT("Mat"), false) : nullptr;
		const int32 Tier = Mat ? Mat->Tier : 1;
		const FString& Slot = Parts[1];
		const int32 Bonus = FMath::Max(1, FMath::DivideAndRoundUp(Tier, 3));
		if (Slot == TEXT("Helmet") || Slot == TEXT("ChestPlate") || Slot == TEXT("Legs") || Slot == TEXT("Boots"))
		{
			const bool bLeather = Parts[2] == TEXT("Leather");
			Armor += Tier * (bLeather ? 0.004f : 0.008f);
			LeatherPieces += bLeather ? 1 : 0;
		}
		else if (Slot == TEXT("Necklace")) StatMana += Bonus;
		else if (Slot == TEXT("Belt")) StatStamina += Bonus;
		else if (Slot == TEXT("Bracelet")) StatStrength += Bonus;
		else if (Slot == TEXT("Ring")) { StatFaith += Bonus; if (Tier >= 6) StatEndurance += 1; }
		else if (Slot == TEXT("Backpack")) bBackpack = true;
	}
	Inventory->SetExtraRows(bBackpack ? 1 : 0);

	const float Lv = static_cast<float>(Level - 1);
	MaxHealth = 60.f + StatHealth * 6.f + Lv * 5.f;
	MaxStamina = 60.f + StatStamina * 5.f;
	MaxMana = 40.f + StatMana * 6.f;
	StrMul = (1.f + (StatStrength - 10) * 0.06f) * (1.f + Lv * 0.02f);
	SpellMul = (1.f + (StatMana - 10) * 0.05f) * (1.f + Lv * 0.02f);
	CritChance = FMath::Clamp(0.05f + (StatFaith - 10) * 0.015f, 0.f, 0.7f);
	DamageReduction = FMath::Clamp((StatEndurance - 10) * 0.015f + Armor, 0.f, 0.6f);
	MoveSpeedMul = 1.f + LeatherPieces * 0.04f;

	if (bRefill)
	{
		Health = MaxHealth; Stamina = MaxStamina; Mana = MaxMana;
	}
	Health = FMath::Min(Health, MaxHealth);
	Stamina = FMath::Min(Stamina, MaxStamina);
	Mana = FMath::Min(Mana, MaxMana);
}

void ANykesPlayerCharacter::RefreshVisuals()
{
	static const TMap<FString, FLinearColor> RaceColors = {
		{ TEXT("Human"), FLinearColor(0.88f, 0.70f, 0.54f) }, { TEXT("Goblin"), FLinearColor(0.49f, 0.72f, 0.35f) },
		{ TEXT("DemiHuman"), FLinearColor(0.77f, 0.56f, 0.33f) },
		{ TEXT("Kobal"), FLinearColor(0.79f, 0.42f, 0.24f) }, { TEXT("Orc"), FLinearColor(0.36f, 0.56f, 0.29f) },
		{ TEXT("Elf"), FLinearColor(0.92f, 0.86f, 0.70f) }, { TEXT("Dragonborn"), FLinearColor(0.72f, 0.27f, 0.23f) },
		{ TEXT("Gnome"), FLinearColor(0.83f, 0.65f, 0.79f) }, { TEXT("Dwarf"), FLinearColor(0.66f, 0.48f, 0.32f) },
		{ TEXT("Goliath"), FLinearColor(0.56f, 0.60f, 0.66f) }, { TEXT("Centaur"), FLinearColor(0.61f, 0.42f, 0.27f) } };
	const FLinearColor* Col = RaceColors.Find(RaceId.ToString());
	NykesShapes::Paint(BodyMesh, Col ? *Col : FLinearColor(0.7f, 0.6f, 0.5f));
	NykesShapes::Paint(HeadMesh, (Col ? *Col : FLinearColor(0.7f, 0.6f, 0.5f)) * 1.1f);

	const FNykesWeaponRow* W = GetWeapon();
	const bool bRanged = W && W->WeaponClass == TEXT("Ranged");
	const float Len = W ? (bRanged ? 0.9f : FMath::Clamp(W->RangeCm / 110.f, 0.6f, 1.8f)) : 1.f;
	const float Thick = W && W->WeaponClass == TEXT("Heavy") ? 0.14f : 0.07f;
	WeaponMesh->SetRelativeScale3D(FVector(Len, Thick, bRanged ? 0.5f : Thick));
	WeaponMesh->SetRelativeLocation(FVector(30.f + Len * 40.f, 45.f, 10.f));
	NykesShapes::Paint(WeaponMesh, bRanged || WeaponId == TEXT("FishingPole") ? FLinearColor(0.45f, 0.3f, 0.15f) : FLinearColor(0.75f, 0.78f, 0.82f));

	const FString Off = W ? W->RightHand.ToString() : FString();
	OffhandMesh->SetVisibility(Off == TEXT("Shield") || Off == TEXT("Short Sword"));
	if (Off == TEXT("Shield"))
	{
		OffhandMesh->SetRelativeScale3D(FVector(0.1f, 0.7f, 0.9f));
		OffhandMesh->SetRelativeLocation(FVector(35.f, -45.f, 10.f));
		NykesShapes::Paint(OffhandMesh, FLinearColor(0.45f, 0.32f, 0.18f));
	}
	else if (Off == TEXT("Short Sword"))
	{
		OffhandMesh->SetRelativeScale3D(FVector(0.9f, 0.07f, 0.07f));
		OffhandMesh->SetRelativeLocation(FVector(65.f, -45.f, 10.f));
		NykesShapes::Paint(OffhandMesh, FLinearColor(0.75f, 0.78f, 0.82f));
	}
	GetCharacterMovement()->MaxWalkSpeed = 500.f * MoveSpeedMul;
}

void ANykesPlayerCharacter::CycleBuild(int32 Which)
{
	UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
	if (!Data) return;
	auto Next = [](const TArray<FName>& List, FName Current, FName Skip = NAME_None)
	{
		if (List.Num() == 0) return Current;
		int32 i = List.IndexOfByKey(Current);
		do { i = (i + 1) % List.Num(); } while (List[i] == Skip && List.Num() > 1);
		return List[i];
	};
	TArray<FName> Paths;
	for (const TCHAR* P : PathOrder) Paths.Add(P);

	switch (Which)
	{
	case 1: RaceId = Next(RowNames(Data->Races), RaceId); AddMessage(TEXT("Race: ") + RaceName(), FColor(232, 195, 116)); break;
	case 2: ClassId = Next(RowNames(Data->Classes), ClassId); AddMessage(TEXT("Class: ") + ClassName(), FColor(232, 195, 116)); break;
	case 3: WeaponId = Next(RowNames(Data->Weapons), WeaponId); bReverseGrip = false; AddMessage(TEXT("Weapon: ") + WeaponId.ToString(), FColor(232, 195, 116)); break;
	case 4: PathAId = Next(Paths, PathAId, PathBId); AddMessage(TEXT("Q path: ") + PathAId.ToString(), FColor(232, 195, 116)); break;
	case 5: PathBId = Next(Paths, PathBId, PathAId); AddMessage(TEXT("E path: ") + PathBId.ToString(), FColor(232, 195, 116)); break;
	default: break;
	}
	RecomputeStats(false);
	RefreshVisuals();
}

void ANykesPlayerCharacter::GiveStarterItems()
{
	for (int32 i = 0; i < 3; ++i) Inventory->TryAddItem(MakePotion(TEXT("Health")));
	Inventory->TryAddItem(MakePotion(TEXT("Stamina")));
	Inventory->TryAddItem(MakePotion(TEXT("Mana")));

	// A spare weapon and a piece of armour, so equipping can be tested right away.
	if (const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this))
	{
		if (const FNykesWeaponRow* Bow = Data->Weapons ? Data->Weapons->FindRow<FNykesWeaponRow>(TEXT("Longbow"), TEXT("W"), false) : nullptr)
		{
			FNykesItemInstance It;
			It.ItemId = TEXT("Weapon:Longbow");
			It.Kind = ENykesItemKind::Weapon;
			It.Width = Bow->InvWidth; It.Height = Bow->InvHeight;
			Inventory->TryAddItem(It);
		}
	}
	FNykesItemInstance Helm;
	Helm.ItemId = TEXT("Gear:Helmet:Leather");
	Helm.Kind = ENykesItemKind::Gear;
	Helm.Width = 2; Helm.Height = 2;
	Inventory->TryAddItem(Helm);
}

// ------------------------------------------------------------------ tick & input

void ANykesPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	for (int32 i = FloatTexts.Num() - 1; i >= 0; --i)
	{
		FloatTexts[i].Life -= DeltaSeconds;
		FloatTexts[i].Location.Z += 70.f * DeltaSeconds;
		if (FloatTexts[i].Life <= 0.f) FloatTexts.RemoveAt(i);
	}
	for (int32 i = Messages.Num() - 1; i >= 0; --i)
	{
		Messages[i].Life -= DeltaSeconds;
		if (Messages[i].Life <= 0.f) Messages.RemoveAt(i);
	}
	BannerTime -= DeltaSeconds;

	if (bDead)
	{
		DeathTimer -= DeltaSeconds;
		if (DeathTimer <= 0.f) Respawn();
		return;
	}

	Invulnerable -= DeltaSeconds;
	AttackCooldown -= DeltaSeconds;
	DodgeTime -= DeltaSeconds;
	Inspired -= DeltaSeconds;
	Dizzy -= DeltaSeconds;
	TiredMessageCooldown -= DeltaSeconds;
	SinceStaminaUse += DeltaSeconds;
	for (int32 i = 0; i < 3; ++i) SkillCooldown[i] = FMath::Max(0.f, SkillCooldown[i] - DeltaSeconds);

	if (!bBlocking)
	{
		const float Regen = (24.f + (StatEndurance - 10) * 1.6f) * (SinceStaminaUse > 0.6f ? 1.f : 0.25f);
		Stamina = FMath::Min(MaxStamina, Stamina + Regen * DeltaSeconds);
	}
	Mana = FMath::Min(MaxMana, Mana + (2.5f + StatMana * 0.15f) * DeltaSeconds);

	// Shadow clone: draws enemies; a burning clone scorches what is next to it.
	if (Decoy.IsValid())
	{
		DecoyAttackTimer -= DeltaSeconds;
		if (bDecoyBurning && DecoyAttackTimer <= 0.f)
		{
			DecoyAttackTimer = 0.5f;
			for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
			{
				if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), Decoy->GetActorLocation()) < 220.f)
				{
					It->ReceiveHit(5.f * SpellMul, this, 0.f, FColor(255, 150, 60), false);
					It->ApplyStatus(TEXT("Burn"), 3.f);
				}
			}
			DrawDebugCircle(GetWorld(), Decoy->GetActorLocation(), 220.f, 24, FColor(255, 120, 40), false, 0.5f, 0, 3.f, FVector(1, 0, 0), FVector(0, 1, 0), false);
		}
	}

	// Lock-on keeps the camera and the character facing the target.
	if (LockTarget.IsValid())
	{
		const ANykesEnemy* Enemy = Cast<ANykesEnemy>(LockTarget.Get());
		if (!Enemy || Enemy->IsDead() || FVector::Dist(Enemy->GetActorLocation(), GetActorLocation()) > 3000.f)
		{
			LockTarget.Reset();
			GetCharacterMovement()->bOrientRotationToMovement = true;
		}
		else if (AController* C = GetController())
		{
			const FRotator Want = (Enemy->GetActorLocation() - GetActorLocation()).Rotation();
			const FRotator Now = C->GetControlRotation();
			C->SetControlRotation(FMath::RInterpTo(Now, FRotator(-12.f, Want.Yaw, 0.f), DeltaSeconds, 8.f));
			SetActorRotation(FRotator(0.f, Want.Yaw, 0.f));
			DrawDebugSphere(GetWorld(), Enemy->GetActorLocation() + FVector(0, 0, 160.f), 18.f, 8, FColor(255, 220, 90), false, -1.f, 0, 2.f);
		}
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		HandleInput(DeltaSeconds, PC);
	}
}

void ANykesPlayerCharacter::HandleInput(float DeltaSeconds, APlayerController* PC)
{
	auto Down = [PC](const FKey& K) { return PC->IsInputKeyDown(K); };
	auto Pressed = [PC](const FKey& K) { return PC->WasInputKeyJustPressed(K); };
	auto Released = [PC](const FKey& K) { return PC->WasInputKeyJustReleased(K); };

	if (Pressed(EKeys::Tab))
	{
		bInventoryOpen = !bInventoryOpen;
	}
	if (Pressed(EKeys::H)) bShowHelp = !bShowHelp;

	// Test keys: cycle the build, level up, call the boss.
	if (Pressed(EKeys::F1)) CycleBuild(1);
	if (Pressed(EKeys::F2)) CycleBuild(2);
	if (Pressed(EKeys::F3)) CycleBuild(3);
	if (Pressed(EKeys::F4)) CycleBuild(4);
	if (Pressed(EKeys::F5)) CycleBuild(5);
	if (Pressed(EKeys::F6)) AddXP(XPForNextLevel() - XP);
	if (Pressed(EKeys::F7))
	{
		if (ANykesTestGameMode* GM = Cast<ANykesTestGameMode>(UGameplayStatics::GetGameMode(this))) GM->SpawnBoss();
	}

	if (bInventoryOpen)
	{
		HandleInventoryInput(PC);
		return;
	}

	// Camera
	float MouseX = 0.f, MouseY = 0.f;
	PC->GetInputMouseDelta(MouseX, MouseY);
	if (!LockTarget.IsValid())
	{
		AddControllerYawInput(MouseX);
		AddControllerPitchInput(-MouseY);
	}

	// Movement (poison makes the controls drift, like the Rat Serpent's spit)
	FVector2D Move(0.f, 0.f);
	if (Down(EKeys::W)) Move.X += 1.f;
	if (Down(EKeys::S)) Move.X -= 1.f;
	if (Down(EKeys::D)) Move.Y += 1.f;
	if (Down(EKeys::A)) Move.Y -= 1.f;
	if (Dizzy > 0.f)
	{
		Move = Move.GetRotated(FMath::Sin(GetWorld()->GetTimeSeconds() * 2.3f) * 50.f);
	}
	const FRotator YawRot(0.f, GetControlRotation().Yaw, 0.f);
	const FVector Fwd = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	const FVector Rgt = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

	const FNykesWeaponRow* W = GetWeapon();
	const bool bShield = W && W->RightHand.ToString() == TEXT("Shield");
	bBlocking = bShield && Down(EKeys::RightMouseButton) && Stamina > 1.f && DodgeTime <= 0.f;

	const bool bSprint = Down(EKeys::LeftShift) && Stamina > 5.f && !bBlocking && !Move.IsNearlyZero();
	if (bSprint)
	{
		Stamina -= 12.f * DeltaSeconds;
		SinceStaminaUse = 0.f;
	}
	GetCharacterMovement()->MaxWalkSpeed = 500.f * MoveSpeedMul * (bBlocking ? 0.5f : 1.f) * (bSprint ? 1.5f : 1.f);
	if (!Move.IsNearlyZero())
	{
		AddMovementInput(Fwd, Move.X);
		AddMovementInput(Rgt, Move.Y);
	}

	if (Pressed(EKeys::SpaceBar)) Dodge();
	if (Pressed(EKeys::T) || Pressed(EKeys::MiddleMouseButton)) ToggleLockOn();
	if (Pressed(EKeys::Q)) CastSkill(0);
	if (Pressed(EKeys::E)) CastSkill(1);
	if (Pressed(EKeys::R)) CastSkill(2);

	const FKey BeltKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
	for (int32 i = 0; i < 9; ++i)
	{
		if (Pressed(BeltKeys[i])) UseBelt(i);
	}

	// Attacks
	if (Down(EKeys::LeftMouseButton) && AttackCooldown <= 0.f && DodgeTime <= 0.f && !bBlocking)
	{
		Attack(false);
	}
	if (WeaponId == TEXT("Crossbow"))
	{
		// Hold right mouse to charge the crossbow, release to fire.
		if (Down(EKeys::RightMouseButton))
		{
			bChargingCrossbow = true;
			CrossbowCharge = FMath::Min(1.2f, CrossbowCharge + DeltaSeconds);
		}
		else if (bChargingCrossbow && Released(EKeys::RightMouseButton))
		{
			bChargingCrossbow = false;
			Attack(true);
			CrossbowCharge = 0.f;
		}
	}
	else if (Pressed(EKeys::RightMouseButton) && !bShield)
	{
		if (WeaponId == TEXT("DualShortSwords"))
		{
			bReverseGrip = !bReverseGrip;
			AddMessage(bReverseGrip ? TEXT("Reverse grip - spinning slashes all around you") : TEXT("Forward grip - fast slashes in front"), FColor(200, 210, 220));
		}
		else if (AttackCooldown <= 0.f && DodgeTime <= 0.f)
		{
			Attack(true);
		}
	}
}

void ANykesPlayerCharacter::HandleInventoryInput(APlayerController* PC)
{
	auto Pressed = [PC](const FKey& K) { return PC->WasInputKeyJustPressed(K); };
	const int32 Cols = Inventory->Columns, Rows = Inventory->GetRows();
	if (Pressed(EKeys::Left))  InvCursor.X = (InvCursor.X + Cols - 1) % Cols;
	if (Pressed(EKeys::Right)) InvCursor.X = (InvCursor.X + 1) % Cols;
	if (Pressed(EKeys::Up))    InvCursor.Y = (InvCursor.Y + Rows - 1) % Rows;
	if (Pressed(EKeys::Down))  InvCursor.Y = (InvCursor.Y + 1) % Rows;
	if (Pressed(EKeys::Enter)) UseOrEquipAtCursor();
	if (Pressed(EKeys::X)) DropAtCursor();
	const int32 NumSlots = GetEquipSlots().Num();
	if (Pressed(EKeys::G) && NumSlots > 0) SelectedEquipSlot = (SelectedEquipSlot + 1) % NumSlots;
	if (Pressed(EKeys::U)) UnequipSelected();
}

// ------------------------------------------------------------------ helpers

FVector ANykesPlayerCharacter::AimPoint(float MaxDistance) const
{
	const FVector Start = FollowCamera->GetComponentLocation();
	const FVector End = Start + FollowCamera->GetForwardVector() * 6000.f;
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	FVector Point = End;
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Start, End, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		Point = Hit.ImpactPoint;
	}
	FVector Flat = Point - GetActorLocation();
	Flat.Z = 0.f;
	if (Flat.Size() > MaxDistance)
	{
		Flat = Flat.GetSafeNormal() * MaxDistance;
	}
	const float FeetZ = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	return FVector(GetActorLocation().X + Flat.X, GetActorLocation().Y + Flat.Y, FeetZ);
}

FVector ANykesPlayerCharacter::FacingForAttack()
{
	FVector Facing;
	if (LockTarget.IsValid())
	{
		Facing = (LockTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	}
	else
	{
		Facing = FRotationMatrix(FRotator(0.f, GetControlRotation().Yaw, 0.f)).GetUnitAxis(EAxis::X);
	}
	SetActorRotation(Facing.Rotation());
	return Facing;
}

void ANykesPlayerCharacter::MeleeSweep(const FVector& Facing, float Range, float ArcDegrees, float Damage, float Knockback)
{
	const FVector Origin = GetActorLocation();
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(FMath::Min(ArcDegrees, 360.f) * 0.5f));

	// Swing trail
	const int32 Steps = 8;
	for (int32 i = 0; i <= Steps; ++i)
	{
		const float A = -ArcDegrees * 0.5f + ArcDegrees * i / Steps;
		const FVector D = Facing.RotateAngleAxis(A, FVector::UpVector);
		DrawDebugLine(GetWorld(), Origin + D * 50.f, Origin + D * Range, FColor(235, 235, 255), false, 0.12f, 0, 3.f);
	}

	for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDead()) continue;
		const FVector To = It->GetActorLocation() - Origin;
		if (To.Size2D() > Range + It->GetBodyRadius()) continue;
		if (ArcDegrees < 359.f && FVector::DotProduct(To.GetSafeNormal2D(), Facing) < CosHalf && To.Size2D() > It->GetBodyRadius() + 30.f) continue;
		It->ReceiveHit(Damage, this, Knockback, FColor::White);
		if (WeaponId == TEXT("MaceAndShield") && FMath::FRand() < 0.25f) It->ApplyStatus(TEXT("Rooted"), 0.8f); // mace stun
	}
}

ANykesProjectile* ANykesPlayerCharacter::FireProjectile(const FVector& Direction, float Speed, float Damage, ENykesProjectileKind Kind, int32 Pierce, const FLinearColor& Color)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Start = GetActorLocation() + Direction * 60.f + FVector(0, 0, 30.f);
	ANykesProjectile* P = GetWorld()->SpawnActor<ANykesProjectile>(ANykesProjectile::StaticClass(), Start, FRotator::ZeroRotator, Params);
	if (P)
	{
		P->Launch(this, Direction, Speed, Damage, Kind, true, Pierce, Color);
	}
	return P;
}

ANykesZone* ANykesPlayerCharacter::SpawnZone(ENykesZoneKind Kind, const FVector& Location, float Radius, float Seconds, float Power, const FVector& Forward)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ANykesZone* Z = GetWorld()->SpawnActor<ANykesZone>(ANykesZone::StaticClass(), Location, FRotator::ZeroRotator, Params);
	if (Z)
	{
		Z->Start(Kind, Radius, Seconds, Power, Forward);
	}
	return Z;
}

void ANykesPlayerCharacter::SpawnDecoy(float Power, bool bBurning)
{
	if (Decoy.IsValid()) Decoy->Destroy();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ANykesShapeActor* D = GetWorld()->SpawnActor<ANykesShapeActor>(ANykesShapeActor::StaticClass(), GetActorLocation() - FVector(0, 0, 10.f), GetActorRotation(), Params);
	if (D)
	{
		D->Setup(NykesShapes::Cylinder(), FVector(0.7f, 0.7f, 1.6f), bBurning ? FLinearColor(0.8f, 0.3f, 0.1f) : FLinearColor(0.4f, 0.25f, 0.7f), false, 8.f);
		Decoy = D;
		DecoyHealth = 80.f * Power;
		bDecoyBurning = bBurning;
		DecoyAttackTimer = 0.f;
	}
}

AActor* ANykesPlayerCharacter::GetDecoy() const
{
	return Decoy.IsValid() ? Decoy.Get() : nullptr;
}

void ANykesPlayerCharacter::DamageDecoy(float Amount)
{
	if (!Decoy.IsValid()) return;
	DecoyHealth -= Amount;
	AddFloatText(Decoy->GetActorLocation() + FVector(0, 0, 120.f), FString::Printf(TEXT("%d"), FMath::RoundToInt(Amount)), FColor(200, 160, 255));
	if (DecoyHealth <= 0.f)
	{
		Decoy->Destroy();
		Decoy.Reset();
	}
}

// ------------------------------------------------------------------ combat

void ANykesPlayerCharacter::Attack(bool bAlt)
{
	const FNykesWeaponRow* W = GetWeapon();
	if (!W) return;

	const bool bRanged = W->WeaponClass == TEXT("Ranged");
	float Damage = W->BaseDamage * StrMul * (IsFavouriteWeapon() ? 1.15f : 1.f) * (!bRanged && Inspired > 0.f ? 1.3f : 1.f);
	float Cost = W->StaminaCost;
	float Cd = W->Cooldown;
	float Range = W->RangeCm + 60.f;
	float Arc = 90.f;
	float Knock = 250.f;

	if (WeaponId == TEXT("SpearAndShield")) Arc = 40.f;
	else if (WeaponId == TEXT("Halberd")) Arc = 60.f;
	else if (WeaponId == TEXT("BattleAxe")) Arc = 110.f;
	else if (WeaponId == TEXT("Longsword")) Arc = 100.f;
	else if (WeaponId == TEXT("FishingPole")) Arc = 50.f;
	if (WeaponId == TEXT("DualShortSwords") && bReverseGrip) { Arc = 360.f; Damage *= 0.85f; }

	if (bAlt)
	{
		if (WeaponId == TEXT("Longsword") || WeaponId == TEXT("BattleAxe")) { Damage *= 2.1f; Range += 20.f; Cost *= 2.4f; Cd *= 1.8f; Knock = 600.f; }
		else if (WeaponId == TEXT("Halberd")) { Damage *= 1.3f; Arc = 360.f; Cost *= 2.f; Cd *= 1.5f; }
		else if (WeaponId == TEXT("ShortBow")) { Cost *= 2.5f; }
		else if (WeaponId == TEXT("Longbow")) { Damage *= 1.5f; Cost *= 2.f; Cd *= 1.2f; }
		else if (WeaponId == TEXT("Crossbow")) { Damage *= 1.f + CrossbowCharge * 1.2f; Cost *= 1.5f; }
		else if (WeaponId == TEXT("FishingPole")) { Cost *= 1.2f; Cd = 0.6f; }
		else if (WeaponId == TEXT("Knife")) { Cost *= 1.5f; Cd = 0.45f; }
	}

	if (Stamina < Cost)
	{
		if (TiredMessageCooldown <= 0.f) { AddMessage(TEXT("Out of stamina!"), FColor(160, 230, 175)); TiredMessageCooldown = 1.5f; }
		return;
	}
	Stamina -= Cost;
	SinceStaminaUse = 0.f;
	AttackCooldown = Cd;

	const FVector Facing = FacingForAttack();

	if (bAlt && WeaponId == TEXT("FishingPole"))
	{
		FireProjectile(Facing, 2400.f, 4.f, ENykesProjectileKind::Hook, 0, FLinearColor(0.86f, 0.82f, 0.7f));
		return;
	}
	if (bAlt && WeaponId == TEXT("Knife"))
	{
		FireProjectile(Facing, 2600.f, Damage * 1.4f, ENykesProjectileKind::Arrow, 0, FLinearColor(0.8f, 0.82f, 0.86f));
		return;
	}
	if (!bRanged)
	{
		MeleeSweep(Facing, Range, Arc, Damage, Knock);
		return;
	}

	const float Speed = WeaponId == TEXT("Longbow") ? 3800.f : WeaponId == TEXT("Crossbow") ? 4200.f : 3000.f;
	if (bAlt && WeaponId == TEXT("ShortBow"))
	{
		for (float A : { -10.f, 0.f, 10.f }) FireProjectile(Facing.RotateAngleAxis(A, FVector::UpVector), Speed, Damage, ENykesProjectileKind::Arrow, 0, FLinearColor::White);
	}
	else
	{
		const int32 Pierce = bAlt && WeaponId == TEXT("Longbow") ? 99 : (bAlt && WeaponId == TEXT("Crossbow") ? 2 : 0);
		FireProjectile(Facing, Speed, Damage, ENykesProjectileKind::Arrow, Pierce, bAlt ? FLinearColor(1.f, 0.85f, 0.5f) : FLinearColor::White);
	}
}

void ANykesPlayerCharacter::Dodge()
{
	if (DodgeTime > 0.f) return;
	const float Cost = 22.f;
	if (Stamina < Cost)
	{
		AddMessage(TEXT("Too tired to dodge"), FColor(160, 230, 175));
		return;
	}
	Stamina -= Cost;
	SinceStaminaUse = 0.f;
	FVector Dir = GetLastMovementInputVector().GetSafeNormal2D();
	if (Dir.IsNearlyZero()) Dir = GetActorForwardVector();
	LaunchCharacter(Dir * 1500.f, true, false);
	Invulnerable = 0.35f;
	DodgeTime = 0.3f;
}

void ANykesPlayerCharacter::ToggleLockOn()
{
	if (LockTarget.IsValid())
	{
		LockTarget.Reset();
		GetCharacterMovement()->bOrientRotationToMovement = true;
		return;
	}
	ANykesEnemy* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	const FVector Look = FollowCamera->GetForwardVector().GetSafeNormal2D();
	for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDead()) continue;
		const FVector To = It->GetActorLocation() - GetActorLocation();
		const float D = To.Size();
		if (D > 2500.f) continue;
		const float Score = D * (1.5f - FVector::DotProduct(To.GetSafeNormal2D(), Look));
		if (Score < BestScore) { BestScore = Score; Best = *It; }
	}
	if (Best)
	{
		LockTarget = Best;
		GetCharacterMovement()->bOrientRotationToMovement = false;
		AddMessage(TEXT("Locked on: ") + Best->DisplayName, FColor(255, 220, 90));
	}
}

void ANykesPlayerCharacter::TakeHit(float Damage, AActor* Source, bool bPoison)
{
	if (bDead || Invulnerable > 0.f) return;

	if (bBlocking && Source)
	{
		const FVector ToSource = (Source->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		if (FVector::DotProduct(ToSource, GetActorForwardVector()) > 0.34f)
		{
			const float Cost = Damage * 1.1f;
			if (Stamina >= Cost)
			{
				Stamina -= Cost;
				SinceStaminaUse = 0.f;
				Damage *= 0.15f;
				AddFloatText(GetActorLocation() + FVector(0, 0, 140.f), TEXT("Blocked"), FColor(255, 233, 168));
			}
			else
			{
				Stamina = 0.f;
				AddMessage(TEXT("Guard broken!"), FColor(255, 140, 120));
			}
		}
	}

	Damage = FMath::Max(1.f, FMath::RoundToFloat(Damage * (1.f - DamageReduction)));
	Health -= Damage;
	Invulnerable = 0.4f;
	AddFloatText(GetActorLocation() + FVector(0, 0, 120.f), FString::Printf(TEXT("-%d"), FMath::RoundToInt(Damage)), FColor(255, 110, 110));
	if (bPoison)
	{
		Dizzy = 3.5f;
		AddMessage(TEXT("Poisoned - your controls are drifting!"), FColor(160, 225, 75));
	}
	if (Health <= 0.f)
	{
		Health = 0.f;
		Die();
	}
}

void ANykesPlayerCharacter::Heal(float Amount)
{
	if (bDead) return;
	Health = FMath::Min(MaxHealth, Health + Amount);
}

void ANykesPlayerCharacter::Die()
{
	bDead = true;
	DeathTimer = 3.f;
	LockTarget.Reset();
	GetCharacterMovement()->bOrientRotationToMovement = true;

	// The design doc's rule: everything on your person is lost.
	LastLost.Reset();
	for (const FNykesItemInstance& It : Inventory->DropEverything())
	{
		LastLost.Add(ItemDisplayName(It));
	}
	for (const TPair<FName, FNykesItemInstance>& Pair : Equipped)
	{
		LastLost.Add(ItemDisplayName(Pair.Value));
	}
	Equipped.Reset();
	if (Gold > 0) LastLost.Add(FString::Printf(TEXT("%d gold"), Gold));
	Gold = 0;
	bInventoryOpen = false;
	ShowBanner(TEXT("You died"), TEXT("Everything you carried is gone. Respawning at your house..."));
}

void ANykesPlayerCharacter::Respawn()
{
	bDead = false;
	SetActorLocation(HomeLocation, false, nullptr, ETeleportType::TeleportPhysics);
	RecomputeStats(true);
	RefreshVisuals();
	Invulnerable = 2.f;
	AddMessage(TEXT("You wake up at your house."), FColor(232, 195, 116));
}

// ------------------------------------------------------------------ skills

FString ANykesPlayerCharacter::GetPathSkillName(FName Path) const
{
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
	const FNykesSkillPathRow* Row = Data && Data->SkillPaths ? Data->SkillPaths->FindRow<FNykesSkillPathRow>(Path, TEXT("Path"), false) : nullptr;
	return Row ? Row->Attack.ToString() : Path.ToString();
}

static const FNykesComboRow* NykesFindComboRow(const UObject* Ctx, FName A, FName B)
{
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(Ctx);
	if (!Data || !Data->Combos) return nullptr;
	if (const FNykesComboRow* Row = Data->Combos->FindRow<FNykesComboRow>(FName(*FString::Printf(TEXT("%s_%s"), *A.ToString(), *B.ToString())), TEXT("Combo"), false)) return Row;
	return Data->Combos->FindRow<FNykesComboRow>(FName(*FString::Printf(TEXT("%s_%s"), *B.ToString(), *A.ToString())), TEXT("Combo"), false);
}

FString ANykesPlayerCharacter::GetComboName() const
{
	const FNykesComboRow* Row = NykesFindComboRow(this, PathAId, PathBId);
	if (Row && Row->bDesigned && !Row->ComboName.IsEmpty()) return Row->ComboName.ToString();
	return FString::Printf(TEXT("%s + %s"), *PathAId.ToString(), *PathBId.ToString());
}

int32 ANykesPlayerCharacter::GetComboLevel() const
{
	const FNykesComboRow* Row = NykesFindComboRow(this, PathAId, PathBId);
	return Row ? Row->RequiredLevel : 5;
}

void ANykesPlayerCharacter::CastSkill(int32 Slot)
{
	if (SkillCooldown[Slot] > 0.f) return;
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);

	float Cost = 35.f, Cd = 10.f;
	if (Slot < 2)
	{
		const FName Path = Slot == 0 ? PathAId : PathBId;
		const FNykesSkillPathRow* Row = Data && Data->SkillPaths ? Data->SkillPaths->FindRow<FNykesSkillPathRow>(Path, TEXT("Path"), false) : nullptr;
		if (Row) { Cost = Row->ManaCost; Cd = Row->Cooldown; }
	}
	if (Slot == 1 && Level < 5)
	{
		AddMessage(TEXT("Your second skill path unlocks at level 5 - press F6 to level up for testing"), FColor(232, 195, 116));
		return;
	}
	if (Slot == 2 && Level < GetComboLevel())
	{
		AddMessage(FString::Printf(TEXT("Combos unlock at level %d (you are level %d) - press F6 to level up for testing"), GetComboLevel(), Level), FColor(232, 195, 116));
		return;
	}
	if (Mana < Cost)
	{
		AddMessage(TEXT("Not enough mana"), FColor(140, 180, 255));
		return;
	}
	Mana -= Cost;
	SkillCooldownMax[Slot] = Cd;
	SkillCooldown[Slot] = Cd;

	if (Slot < 2) CastPath(Slot == 0 ? PathAId : PathBId, 1.f);
	else CastCombo(1.f);
}

void ANykesPlayerCharacter::CastPath(FName Path, float Power)
{
	const float Sm = SpellMul * Power;
	const FVector Facing = FacingForAttack();
	const FVector Feet = GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	const FString P = Path.ToString();

	if (P == TEXT("Fire"))
	{
		SpawnZone(ENykesZoneKind::Flame, GetActorLocation(), 650.f, 0.7f, Sm, Facing);
	}
	else if (P == TEXT("Air"))
	{
		for (int32 i = -3; i <= 3; ++i)
		{
			const FVector D = Facing.RotateAngleAxis(i * 12.f, FVector::UpVector);
			DrawDebugLine(GetWorld(), GetActorLocation() + D * 60.f, GetActorLocation() + D * 700.f, FColor(210, 235, 255), false, 0.25f, 0, 3.f);
		}
		for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
		{
			const FVector To = It->GetActorLocation() - GetActorLocation();
			if (It->IsDead() || To.Size2D() > 700.f || FVector::DotProduct(To.GetSafeNormal2D(), Facing) < 0.6f) continue;
			It->ReceiveHit(4.f * Sm, this, It->IsBoss() ? 0.f : 1300.f, FColor(210, 235, 255), false);
			It->ApplyStatus(TEXT("Winded"), 4.f);
		}
		for (TActorIterator<ANykesProjectile> It(GetWorld()); It; ++It)
		{
			const FVector To = It->GetActorLocation() - GetActorLocation();
			if (It->GetOwner() != this && To.Size2D() < 750.f && FVector::DotProduct(To.GetSafeNormal2D(), Facing) > 0.5f) It->Destroy();
		}
	}
	else if (P == TEXT("Water"))
	{
		if (ANykesProjectile* Proj = FireProjectile(Facing, 2200.f, 10.f * Sm, ENykesProjectileKind::Water, 99, FLinearColor(0.25f, 0.65f, 1.f)))
		{
			Proj->StatusOnHit = TEXT("Wet");
			Proj->StatusSeconds = 6.f;
		}
	}
	else if (P == TEXT("Earth"))
	{
		const FVector Point = AimPoint(900.f);
		const FVector Across = FVector::CrossProduct(FVector::UpVector, Facing);
		for (int32 i = -2; i <= 2; ++i)
		{
			const FVector Loc = Point + Across * (i * 105.f) + FVector(0, 0, 100.f);
			if (FVector::Dist2D(Loc, GetActorLocation()) < 120.f) continue;
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (ANykesShapeActor* Rock = GetWorld()->SpawnActor<ANykesShapeActor>(ANykesShapeActor::StaticClass(), Loc, Facing.Rotation(), Params))
			{
				Rock->Setup(NykesShapes::Cube(), FVector(1.f, 1.f, 2.f), FLinearColor(0.43f, 0.35f, 0.25f), true, 7.f);
			}
		}
		for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), Point) < 280.f)
			{
				It->ReceiveHit(10.f * Sm, this, 400.f, FColor(200, 160, 100));
				It->ApplyStatus(TEXT("Slowed"), 4.f);
			}
		}
	}
	else if (P == TEXT("Nature"))
	{
		const FVector Point = AimPoint(1100.f);
		SpawnZone(ENykesZoneKind::Roots, Point, 260.f, 2.5f, Power, Facing);
		for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), Point) < 260.f)
			{
				It->ReceiveHit(6.f * Sm, this, 0.f, FColor(140, 225, 120));
				It->ApplyStatus(TEXT("Rooted"), 2.5f);
			}
		}
	}
	else if (P == TEXT("Lightning"))
	{
		const FVector Start = GetActorLocation();
		const FVector End = Start + Facing * 1400.f;
		FVector Prev = Start;
		for (int32 i = 1; i <= 8; ++i)
		{
			FVector Pt = FMath::Lerp(Start, End, i / 8.f);
			if (i < 8) Pt += FVector(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-20.f, 20.f));
			DrawDebugLine(GetWorld(), Prev, Pt, FColor(255, 240, 80), false, 0.2f, 0, 6.f);
			Prev = Pt;
		}
		for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead()) continue;
			const FVector C = FMath::ClosestPointOnSegment(It->GetActorLocation(), Start, End);
			if (FVector::Dist2D(C, It->GetActorLocation()) < 90.f + It->GetBodyRadius())
			{
				const bool bWet = It->Wet > 0.f; // Wet + Shocked = double damage
				It->ReceiveHit(16.f * Sm * (bWet ? 2.f : 1.f), this, 0.f, FColor(255, 240, 80));
				It->ApplyStatus(TEXT("Shock"), 3.f);
			}
		}
	}
	else if (P == TEXT("Shadow"))
	{
		SpawnDecoy(Power, false);
	}
	else if (P == TEXT("Faith"))
	{
		for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 320.f)
			{
				It->ReceiveHit(14.f * Sm, this, 600.f, FColor(255, 235, 170));
			}
		}
		SpawnZone(ENykesZoneKind::HealCross, Feet, 350.f, 5.f, Power, Facing);
		Inspired = 6.f;
	}
}

void ANykesPlayerCharacter::CastCombo(float Power)
{
	const float Sm = SpellMul * Power;
	const FVector Facing = FacingForAttack();
	const FVector Feet = GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	const FString A = PathAId.ToString(), B = PathBId.ToString();
	auto Has = [&](const TCHAR* X, const TCHAR* Y) { return (A == X && B == Y) || (A == Y && B == X); };

	if (Has(TEXT("Fire"), TEXT("Air")))
	{
		SpawnZone(ENykesZoneKind::FireWall, AimPoint(500.f), 350.f, 4.f, Sm, Facing);
	}
	else if (Has(TEXT("Fire"), TEXT("Water")))
	{
		SpawnZone(ENykesZoneKind::Steam, AimPoint(900.f), 380.f, 4.f, Sm, Facing);
	}
	else if (Has(TEXT("Fire"), TEXT("Earth")))
	{
		SpawnZone(ENykesZoneKind::LavaWave, Feet, 700.f, 0.8f, Sm, Facing);
	}
	else if (Has(TEXT("Fire"), TEXT("Nature")))
	{
		const FVector Point = AimPoint(1100.f);
		SpawnZone(ENykesZoneKind::Roots, Point, 300.f, 2.5f, 1.5f, Facing);
		for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), Point) < 300.f)
			{
				It->ReceiveHit(8.f * Sm, this, 0.f, FColor(255, 150, 60));
				It->ApplyStatus(TEXT("Rooted"), 2.5f);
				It->ApplyStatus(TEXT("Burn"), 4.f);
			}
		}
	}
	else if (Has(TEXT("Fire"), TEXT("Lightning")))
	{
		CastPath(TEXT("Lightning"), Power * 1.2f);
		for (float D = 120.f; D < 1400.f; D += 140.f)
		{
			SpawnZone(ENykesZoneKind::FirePatch, Feet + Facing * D, 80.f, 4.f, Sm, Facing);
		}
	}
	else if (Has(TEXT("Fire"), TEXT("Shadow")))
	{
		SpawnDecoy(Power * 1.2f, true);
	}
	else if (Has(TEXT("Fire"), TEXT("Faith")))
	{
		CastPath(TEXT("Faith"), Power * 1.2f);
		for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 420.f)
			{
				It->ApplyStatus(TEXT("Burn"), 4.f);
			}
		}
		DrawDebugCircle(GetWorld(), Feet + FVector(0, 0, 5), 420.f, 40, FColor(255, 120, 40), false, 0.6f, 0, 8.f, FVector(1, 0, 0), FVector(0, 1, 0), false);
	}
	else if (Has(TEXT("Air"), TEXT("Water")))
	{
		if (ANykesProjectile* Proj = FireProjectile(Facing, 1900.f, 18.f * Sm, ENykesProjectileKind::Shuriken, 4, FLinearColor(0.5f, 0.85f, 1.f)))
		{
			Proj->StatusOnHit = TEXT("Wet");
			Proj->StatusSeconds = 5.f;
		}
	}
	else if (Has(TEXT("Air"), TEXT("Earth")))
	{
		const FVector Target = AimPoint(1300.f) + FVector(0, 0, 90.f);
		for (int32 i = 0; i < 12; ++i)
		{
			const FVector D = Facing.RotateAngleAxis(i * 30.f, FVector::UpVector);
			if (ANykesProjectile* Rock = FireProjectile(D, 1300.f, 7.f * Sm, ENykesProjectileKind::Rock, 0, FLinearColor(0.55f, 0.45f, 0.32f)))
			{
				Rock->bHoming = true;
				Rock->HomingTarget = Target;
				Rock->StatusOnHit = TEXT("Slowed");
				Rock->StatusSeconds = 2.f;
			}
		}
	}
	else if (Has(TEXT("Air"), TEXT("Nature")))
	{
		const FVector Point = AimPoint(1100.f);
		SpawnZone(ENykesZoneKind::Gale, Point, 300.f, 3.f, Sm, Facing);
		for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), Point) < 300.f)
			{
				It->ReceiveHit(8.f * Sm, this, 0.f, FColor(140, 225, 120));
				if (!It->IsBoss()) It->LaunchCharacter(FVector(0, 0, 900.f), false, true); // lifted by the wind
				It->ApplyStatus(TEXT("Rooted"), 3.f);
			}
		}
	}
	else if (Has(TEXT("Air"), TEXT("Lightning")))
	{
		SpawnZone(ENykesZoneKind::Storm, AimPoint(1000.f), 380.f, 4.f, Sm, Facing);
	}
	else if (Has(TEXT("Air"), TEXT("Shadow")))
	{
		if (Decoy.IsValid())
		{
			const FVector Mine = GetActorLocation();
			const FVector Theirs = Decoy->GetActorLocation() + FVector(0, 0, 10.f);
			SetActorLocation(Theirs, false, nullptr, ETeleportType::TeleportPhysics);
			Decoy->SetActorLocation(Mine - FVector(0, 0, 10.f));
		}
		else
		{
			SpawnDecoy(Power, false);
			const FVector Point = AimPoint(700.f) + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 5.f);
			SetActorLocation(Point, true, nullptr, ETeleportType::TeleportPhysics);
		}
		for (TActorIterator<ANykesEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) < 600.f)
			{
				It->ReceiveHit(6.f * Sm, this, It->IsBoss() ? 0.f : 1300.f, FColor(210, 235, 255), false);
				It->ApplyStatus(TEXT("Winded"), 4.f);
			}
		}
	}
	else if (Has(TEXT("Air"), TEXT("Faith")))
	{
		// From the doc: a small tornado of holy crosses that heals you and your team.
		SpawnZone(ENykesZoneKind::HolyTornado, Feet + Facing * 150.f, 220.f, 6.f, Sm, Facing);
	}
	else
	{
		// Not designed in the doc yet: cast both skills at once, 50% stronger.
		CastPath(PathAId, Power * 1.5f);
		CastPath(PathBId, Power * 1.5f);
	}
	AddMessage(TEXT("Combo: ") + GetComboName(), FColor(232, 195, 116));
}

// ------------------------------------------------------------------ items

FString ANykesPlayerCharacter::ItemDisplayName(const FNykesItemInstance& Item)
{
	const TArray<FString> Parts = SplitId(Item.ItemId);
	if (Parts.Num() == 0) return TEXT("?");
	if (Parts[0] == TEXT("Potion") && Parts.Num() > 1) return Parts[1] + TEXT(" potion");
	if (Parts[0] == TEXT("Material") && Parts.Num() > 1) return Parts[1];
	if (Parts[0] == TEXT("Weapon") && Parts.Num() > 1) return Parts[1];
	if (Parts[0] == TEXT("Gear") && Parts.Num() > 2) return Parts[2] + TEXT(" ") + Parts[1];
	return Item.ItemId.ToString();
}

FLinearColor ANykesPlayerCharacter::ItemColor(const FNykesItemInstance& Item) const
{
	const TArray<FString> Parts = SplitId(Item.ItemId);
	if (Parts.Num() < 2) return FLinearColor::Gray;
	if (Parts[0] == TEXT("Potion"))
	{
		if (Parts[1] == TEXT("Health")) return FLinearColor(0.85f, 0.2f, 0.25f);
		if (Parts[1] == TEXT("Stamina")) return FLinearColor(0.25f, 0.75f, 0.4f);
		return FLinearColor(0.25f, 0.5f, 1.f);
	}
	if (Parts[0] == TEXT("Weapon")) return FLinearColor(0.7f, 0.72f, 0.78f);
	const FString& MatName = Parts[0] == TEXT("Gear") && Parts.Num() > 2 ? Parts[2] : Parts[1];
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
	const FNykesMaterialRow* Mat = Data && Data->Materials ? Data->Materials->FindRow<FNykesMaterialRow>(FName(*MatName), TEXT("Mat"), false) : nullptr;
	const float T = Mat ? (Mat->Tier - 1) / 9.f : 0.f;
	return FLinearColor::LerpUsingHSV(FLinearColor(0.55f, 0.4f, 0.25f), FLinearColor(0.75f, 0.45f, 1.f), T);
}

void ANykesPlayerCharacter::UseBelt(int32 Index)
{
	FNykesItemInstance Used;
	if (!Inventory->ConsumeBeltItem(Index, Used))
	{
		FNykesItemInstance Other;
		if (Inventory->GetBeltItem(Index, Other)) AddMessage(ItemDisplayName(Other) + TEXT(" can't be used from the belt"), FColor(255, 180, 150));
		return;
	}
	const FString Type = SplitId(Used.ItemId).Num() > 1 ? SplitId(Used.ItemId)[1] : FString();
	if (Type == TEXT("Health")) Heal(MaxHealth * 0.4f);
	else if (Type == TEXT("Stamina")) Stamina = MaxStamina;
	else Mana = FMath::Min(MaxMana, Mana + MaxMana * 0.5f);
	AddFloatText(GetActorLocation() + FVector(0, 0, 130.f), ItemDisplayName(Used), FColor(200, 255, 200));
}

void ANykesPlayerCharacter::UseOrEquipAtCursor()
{
	FNykesItemInstance It;
	if (!Inventory->GetItemAtCell(InvCursor, It)) return;
	if (It.Kind == ENykesItemKind::Potion)
	{
		if (It.Cell.Y == 0) { UseBelt(It.Cell.X); return; }
		AddMessage(TEXT("Move potions to the top row (the belt) to drink them with 1-9"), FColor(232, 195, 116));
		return;
	}
	if (It.Kind == ENykesItemKind::Gear || It.Kind == ENykesItemKind::Weapon)
	{
		FNykesItemInstance Removed;
		if (Inventory->RemoveItem(It.InstanceId, Removed) && !EquipItem(Removed))
		{
			Inventory->TryAddItem(Removed);
		}
		return;
	}
	AddMessage(ItemDisplayName(It) + TEXT(" is a crafting material - take it to the forge (not in this test yet)"), FColor(232, 195, 116));
}

bool ANykesPlayerCharacter::EquipItem(const FNykesItemInstance& Item)
{
	const TArray<FString> Parts = SplitId(Item.ItemId);
	if (Parts.Num() < 2) return false;

	if (Parts[0] == TEXT("Weapon"))
	{
		const FName NewWeapon(*Parts[1]);
		const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
		const FNykesWeaponRow* Old = GetWeapon();
		if (Old)
		{
			FNykesItemInstance OldItem;
			OldItem.ItemId = FName(*(TEXT("Weapon:") + WeaponId.ToString()));
			OldItem.Kind = ENykesItemKind::Weapon;
			OldItem.Width = FMath::Max(1, Old->InvWidth);
			OldItem.Height = FMath::Max(1, Old->InvHeight);
			if (!Inventory->TryAddItem(OldItem)) DropItemOnGround(OldItem);
		}
		WeaponId = NewWeapon;
		bReverseGrip = false;
		RefreshVisuals();
		AddMessage(TEXT("Equipped ") + Parts[1], FColor(232, 195, 116));
		return Data != nullptr;
	}

	if (Parts[0] == TEXT("Gear") && Parts.Num() > 2)
	{
		const FString Base = Parts[1];
		const TArray<FName> Slots = GetEquipSlots();
		FName Target = NAME_None;
		for (const FName& S : Slots)
		{
			if (S.ToString().StartsWith(Base) && !Equipped.Contains(S)) { Target = S; break; }
		}
		if (Target == NAME_None)
		{
			for (const FName& S : Slots)
			{
				if (S.ToString().StartsWith(Base)) { Target = S; break; }
			}
		}
		if (Target == NAME_None) return false;
		if (const FNykesItemInstance* Old = Equipped.Find(Target))
		{
			const FNykesItemInstance OldCopy = *Old;
			Equipped.Remove(Target);
			if (!Inventory->TryAddItem(OldCopy)) DropItemOnGround(OldCopy);
		}
		Equipped.Add(Target, Item);
		RecomputeStats(false);
		RefreshVisuals();
		AddMessage(TEXT("Equipped ") + ItemDisplayName(Item), FColor(232, 195, 116));
		return true;
	}
	return false;
}

void ANykesPlayerCharacter::UnequipSelected()
{
	const TArray<FName> Slots = GetEquipSlots();
	if (!Slots.IsValidIndex(SelectedEquipSlot)) return;
	const FName Slot = Slots[SelectedEquipSlot];
	const FNykesItemInstance* It = Equipped.Find(Slot);
	if (!It) return;
	const FNykesItemInstance Copy = *It;
	Equipped.Remove(Slot);
	RecomputeStats(false);
	if (!Inventory->TryAddItem(Copy))
	{
		Equipped.Add(Slot, Copy); // no room: keep it on
		RecomputeStats(false);
		AddMessage(TEXT("No room in your backpack to take that off"), FColor(255, 140, 120));
		return;
	}
	RefreshVisuals();
}

void ANykesPlayerCharacter::DropAtCursor()
{
	FNykesItemInstance It;
	if (!Inventory->GetItemAtCell(InvCursor, It)) return;
	FNykesItemInstance Removed;
	if (Inventory->RemoveItem(It.InstanceId, Removed))
	{
		DropItemOnGround(Removed);
	}
}

void ANykesPlayerCharacter::DropItemOnGround(const FNykesItemInstance& Item)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Loc = GetActorLocation() + GetActorForwardVector() * 200.f - FVector(0, 0, 50.f);
	if (ANykesPickup* P = GetWorld()->SpawnActor<ANykesPickup>(ANykesPickup::StaticClass(), Loc, FRotator::ZeroRotator, Params))
	{
		P->Item = Item;
		P->Label = ItemDisplayName(Item);
		P->SetupVisual(ItemColor(Item), 0.3f);
	}
}

// ------------------------------------------------------------------ progress

void ANykesPlayerCharacter::AddGold(int32 Amount)
{
	Gold += Amount;
}

void ANykesPlayerCharacter::AddXP(int32 Amount)
{
	XP += Amount;
	bool bLevelled = false;
	while (XP >= XPForNextLevel())
	{
		XP -= XPForNextLevel();
		++Level;
		bLevelled = true;
	}
	if (bLevelled)
	{
		RecomputeStats(true);
		ShowBanner(FString::Printf(TEXT("Level %d"), Level), Level == GetComboLevel() ? TEXT("Combo unlocked - press R") : TEXT("Stronger and tougher"));
	}
}

void ANykesPlayerCharacter::AddLoreCard(FName CardId)
{
	LoreCards.Add(CardId);
	const UNykesDataSubsystem* Data = UNykesDataSubsystem::Get(this);
	const FNykesLoreCardRow* Row = Data && Data->LoreCards ? Data->LoreCards->FindRow<FNykesLoreCardRow>(CardId, TEXT("Card"), false) : nullptr;
	AddMessage(TEXT("Lore card found: ") + (Row ? Row->DisplayName.ToString() : CardId.ToString()), FColor(255, 209, 102));
}

void ANykesPlayerCharacter::AddMessage(const FString& Text, const FColor& Color)
{
	FNykesMessage M;
	M.Text = Text;
	M.Color = Color;
	M.Life = 4.5f;
	Messages.Add(M);
	if (Messages.Num() > 6) Messages.RemoveAt(0);
}

void ANykesPlayerCharacter::AddFloatText(const FVector& Location, const FString& Text, const FColor& Color)
{
	FNykesFloatText F;
	F.Location = Location;
	F.Text = Text;
	F.Color = Color;
	F.Life = 1.f;
	FloatTexts.Add(F);
	if (FloatTexts.Num() > 60) FloatTexts.RemoveAt(0);
}

void ANykesPlayerCharacter::ShowBanner(const FString& Title, const FString& Sub)
{
	BannerTitle = Title;
	BannerSub = Sub;
	BannerTime = 3.5f;
}
