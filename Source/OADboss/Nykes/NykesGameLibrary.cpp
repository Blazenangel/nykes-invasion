#include "NykesGameLibrary.h"

namespace NykesMoon
{
	// Mean length of a lunar month, and a known new moon (6 Jan 2000, 18:14 UTC) - same as the browser prototype.
	constexpr double SynodicMonthDays = 29.530588853;
	const FDateTime ReferenceNewMoon(2000, 1, 6, 18, 14, 0);
}

double UNykesGameLibrary::GetMoonAgeDays(FDateTime UtcNow)
{
	const double Days = (UtcNow - NykesMoon::ReferenceNewMoon).GetTotalDays();
	double Age = FMath::Fmod(Days, NykesMoon::SynodicMonthDays);
	if (Age < 0.0)
	{
		Age += NykesMoon::SynodicMonthDays;
	}
	return Age;
}

double UNykesGameLibrary::GetMoonIllumination(FDateTime UtcNow)
{
	const double Age = GetMoonAgeDays(UtcNow);
	return (1.0 - FMath::Cos(2.0 * UE_DOUBLE_PI * Age / NykesMoon::SynodicMonthDays)) / 2.0;
}

ENykesMoonPhase UNykesGameLibrary::GetMoonPhase(FDateTime UtcNow)
{
	const double Age = GetMoonAgeDays(UtcNow);
	if (Age < 1.84) return ENykesMoonPhase::NewMoon;
	if (Age < 5.53) return ENykesMoonPhase::WaxingCrescent;
	if (Age < 9.22) return ENykesMoonPhase::FirstQuarter;
	if (Age < 12.91) return ENykesMoonPhase::WaxingGibbous;
	if (Age < 16.61) return ENykesMoonPhase::FullMoon;
	if (Age < 20.30) return ENykesMoonPhase::WaningGibbous;
	if (Age < 23.99) return ENykesMoonPhase::LastQuarter;
	if (Age < 27.68) return ENykesMoonPhase::WaningCrescent;
	return ENykesMoonPhase::NewMoon;
}

bool UNykesGameLibrary::IsFullMoon(FDateTime UtcNow)
{
	return GetMoonPhase(UtcNow) == ENykesMoonPhase::FullMoon;
}

bool UNykesGameLibrary::IsNewMoon(FDateTime UtcNow)
{
	return GetMoonPhase(UtcNow) == ENykesMoonPhase::NewMoon;
}

bool UNykesGameLibrary::FindCombo(const UDataTable* ComboTable, FName PathA, FName PathB, FNykesComboRow& OutCombo)
{
	if (!ComboTable)
	{
		return false;
	}
	static const FString Context(TEXT("FindCombo"));
	const FName KeyAB(*FString::Printf(TEXT("%s_%s"), *PathA.ToString(), *PathB.ToString()));
	const FName KeyBA(*FString::Printf(TEXT("%s_%s"), *PathB.ToString(), *PathA.ToString()));

	if (const FNykesComboRow* Row = ComboTable->FindRow<FNykesComboRow>(KeyAB, Context, false))
	{
		OutCombo = *Row;
		return true;
	}
	if (const FNykesComboRow* Row = ComboTable->FindRow<FNykesComboRow>(KeyBA, Context, false))
	{
		OutCombo = *Row;
		return true;
	}
	return false;
}
