// Nykes Invasion - helper functions callable from Blueprints.
// Real-world moon phase (Dukehookem: full moon only; the Moon Centaur: nights with no moon)
// and combo lookup by two skill paths.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NykesTypes.h"
#include "NykesGameLibrary.generated.h"

UENUM(BlueprintType)
enum class ENykesMoonPhase : uint8
{
	NewMoon,
	WaxingCrescent,
	FirstQuarter,
	WaxingGibbous,
	FullMoon,
	WaningGibbous,
	LastQuarter,
	WaningCrescent
};

UCLASS()
class OADBOSS_API UNykesGameLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Days since the last new moon (0-29.53), from a UTC time. In multiplayer, pass the server's time so everyone sees the same moon. */
	UFUNCTION(BlueprintPure, Category = "Nykes|Moon")
	static double GetMoonAgeDays(FDateTime UtcNow);

	/** Fraction of the moon that is lit, 0 (new) to 1 (full). */
	UFUNCTION(BlueprintPure, Category = "Nykes|Moon")
	static double GetMoonIllumination(FDateTime UtcNow);

	UFUNCTION(BlueprintPure, Category = "Nykes|Moon")
	static ENykesMoonPhase GetMoonPhase(FDateTime UtcNow);

	/** True on a real-world full moon - Dukehookem's encounter switch. */
	UFUNCTION(BlueprintPure, Category = "Nykes|Moon")
	static bool IsFullMoon(FDateTime UtcNow);

	/** True on a real-world night with no moon - the Moon Centaur's tavern brew works. */
	UFUNCTION(BlueprintPure, Category = "Nykes|Moon")
	static bool IsNewMoon(FDateTime UtcNow);

	/** Finds the combo row for two skill paths in either order (row names look like "Fire_Air"). */
	UFUNCTION(BlueprintCallable, Category = "Nykes|Skills")
	static bool FindCombo(const UDataTable* ComboTable, FName PathA, FName PathB, FNykesComboRow& OutCombo);
};
