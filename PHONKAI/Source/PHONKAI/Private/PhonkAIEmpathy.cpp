// Copyright (c) PHONK AI Collective.
#include "PhonkAIEmpathy.h"
#include "Misc/DateTime.h"

EPhonkDaypart UPhonkAIEmpathy::GetCurrentDaypart()
{
	const int32 H = FDateTime::Now().GetHour();
	if (H >= 5  && H <  9) return EPhonkDaypart::EarlyMorning;
	if (H >= 9  && H < 12) return EPhonkDaypart::Morning;
	if (H >= 12 && H < 17) return EPhonkDaypart::Afternoon;
	if (H >= 17 && H < 21) return EPhonkDaypart::Evening;
	if (H >= 2  && H <  5) return EPhonkDaypart::DeepNight;
	return EPhonkDaypart::LateNight;
}

FString UPhonkAIEmpathy::GetTimeAwareTone()
{
	switch (GetCurrentDaypart())
	{
	case EPhonkDaypart::EarlyMorning: return TEXT("[tone] It's early — keep suggestions crisp and avoid sprawling refactors. Offer one focused optimization.");
	case EPhonkDaypart::Morning:      return TEXT("[tone] Morning flow state — feel free to propose deeper architectural improvements.");
	case EPhonkDaypart::Afternoon:    return TEXT("[tone] Afternoon — balanced energy. Default verbosity.");
	case EPhonkDaypart::Evening:      return TEXT("[tone] Evening — prefer quick wins, minimize cognitive load.");
	case EPhonkDaypart::LateNight:    return TEXT("[tone] Late night — the developer is likely tired. Prioritize time-savers, add a short encouragement, and warn them before any destructive action.");
	case EPhonkDaypart::DeepNight:    return TEXT("[tone] Deep night (2–5 AM). Strongly bias toward the smallest possible change. Suggest the developer consider sleep before big refactors.");
	}
	return FString();
}

float UPhonkAIEmpathy::EaseInOutCubic(float T)
{
	T = FMath::Clamp(T, 0.0f, 1.0f);
	return T < 0.5f ? 4.0f * T * T * T : 1.0f - FMath::Pow(-2.0f * T + 2.0f, 3.0f) / 2.0f;
}

float UPhonkAIEmpathy::EaseOutQuint(float T)
{
	T = FMath::Clamp(T, 0.0f, 1.0f);
	return 1.0f - FMath::Pow(1.0f - T, 5.0f);
}
