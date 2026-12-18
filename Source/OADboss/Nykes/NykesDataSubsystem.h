// Nykes Invasion test slice - loads the design-doc CSVs at runtime.
// The CSVs live in Content/Nykes/Data/. Edit a CSV, press Play again, and the game uses the new values
// (no DataTable import needed for the test slice).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/DataTable.h"
#include "NykesDataSubsystem.generated.h"

UCLASS()
class OADBOSS_API UNykesDataSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	static UNykesDataSubsystem* Get(const UObject* WorldContextObject);

	UPROPERTY() TObjectPtr<UDataTable> Races;
	UPROPERTY() TObjectPtr<UDataTable> Classes;
	UPROPERTY() TObjectPtr<UDataTable> Weapons;
	UPROPERTY() TObjectPtr<UDataTable> SkillPaths;
	UPROPERTY() TObjectPtr<UDataTable> Combos;
	UPROPERTY() TObjectPtr<UDataTable> Mobs;
	UPROPERTY() TObjectPtr<UDataTable> LoreCards;
	UPROPERTY() TObjectPtr<UDataTable> Materials;
	UPROPERTY() TObjectPtr<UDataTable> GearSlots;
	UPROPERTY() TObjectPtr<UDataTable> Bosses;

	/** Files that could not be read (shown on the HUD so a missing CSV is obvious). */
	TArray<FString> MissingFiles;

	FString GetDataFolder() const;

private:
	UDataTable* LoadTable(const FString& FileName, UScriptStruct* RowStruct);
};
