#include "NykesDataSubsystem.h"
#include "NykesTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

void UNykesDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Races      = LoadTable(TEXT("Races.csv"),      FNykesRaceRow::StaticStruct());
	Classes    = LoadTable(TEXT("Classes.csv"),    FNykesClassRow::StaticStruct());
	Weapons    = LoadTable(TEXT("Weapons.csv"),    FNykesWeaponRow::StaticStruct());
	SkillPaths = LoadTable(TEXT("SkillPaths.csv"), FNykesSkillPathRow::StaticStruct());
	Combos     = LoadTable(TEXT("Combos.csv"),     FNykesComboRow::StaticStruct());
	Mobs       = LoadTable(TEXT("Mobs.csv"),       FNykesMobRow::StaticStruct());
	LoreCards  = LoadTable(TEXT("LoreCards.csv"),  FNykesLoreCardRow::StaticStruct());
	Materials  = LoadTable(TEXT("Materials.csv"),  FNykesMaterialRow::StaticStruct());
	GearSlots  = LoadTable(TEXT("GearSlots.csv"),  FNykesGearSlotRow::StaticStruct());
	Bosses     = LoadTable(TEXT("Bosses.csv"),     FNykesBossRow::StaticStruct());
}

UNykesDataSubsystem* UNykesDataSubsystem::Get(const UObject* WorldContextObject)
{
	if (const UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldContextObject))
	{
		return GI->GetSubsystem<UNykesDataSubsystem>();
	}
	return nullptr;
}

FString UNykesDataSubsystem::GetDataFolder() const
{
	return FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Nykes"), TEXT("Data"));
}

UDataTable* UNykesDataSubsystem::LoadTable(const FString& FileName, UScriptStruct* RowStruct)
{
	UDataTable* Table = NewObject<UDataTable>(this);
	Table->RowStruct = RowStruct;

	const FString Path = FPaths::Combine(GetDataFolder(), FileName);
	FString Csv;
	if (FFileHelper::LoadFileToString(Csv, *Path))
	{
		const TArray<FString> Problems = Table->CreateTableFromCSVString(Csv);
		for (const FString& Problem : Problems)
		{
			// Missing editor-only columns (ability/effect class pointers) are expected; log the rest.
			UE_LOG(LogTemp, Verbose, TEXT("Nykes %s: %s"), *FileName, *Problem);
		}
	}
	else
	{
		MissingFiles.Add(FileName);
		UE_LOG(LogTemp, Warning, TEXT("Nykes: could not read %s"), *Path);
	}
	return Table;
}
