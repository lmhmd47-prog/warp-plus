// Copyright (c) PHONK AI Collective.
// Technical Empathy — small utilities to inject time-aware tone guidance
// and micro-animation easing curves the widget can use for 60fps polish.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PhonkAIEmpathy.generated.h"

UENUM(BlueprintType)
enum class EPhonkDaypart : uint8
{
	EarlyMorning,	// 05:00 - 08:59
	Morning,		// 09:00 - 11:59
	Afternoon,		// 12:00 - 16:59
	Evening,		// 17:00 - 20:59
	LateNight,		// 21:00 - 01:59
	DeepNight,		// 02:00 - 04:59
};

UCLASS()
class PHONKAI_API UPhonkAIEmpathy : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "PHONK AI|Empathy")
	static EPhonkDaypart GetCurrentDaypart();

	/** Short system-level nudge the Oracle prepends to the prompt. */
	UFUNCTION(BlueprintPure, Category = "PHONK AI|Empathy")
	static FString GetTimeAwareTone();

	/** Smoothstep / cubic ease — use for 60fps glass-morph transitions. */
	UFUNCTION(BlueprintPure, Category = "PHONK AI|Empathy")
	static float EaseInOutCubic(float T);

	UFUNCTION(BlueprintPure, Category = "PHONK AI|Empathy")
	static float EaseOutQuint(float T);
};
